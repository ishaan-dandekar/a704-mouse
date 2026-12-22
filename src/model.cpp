#include "swapitech/model.h"

#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSaveFile>
#include <QSet>
#include <cmath>

namespace swapitech {
namespace {
constexpr qsizetype maxFileBytes = 1024 * 1024;
const QStringList profileIds{"office", "game1", "game2", "media"};
const QStringList lightingModes{"slow", "fast", "static", "off"};
const QStringList eventTypes{"delay", "key_press", "key_release", "mouse_press", "mouse_release", "move_x", "move_y"};

bool fail(QString *error, const QString &message) {
    if (error) *error = message;
    return false;
}

bool validName(const QString &name) {
    if (name.isEmpty() || name.size() > 64 || name.trimmed() != name) return false;
    for (QChar ch : name)
        if (ch.isNull() || ch.category() == QChar::Other_Control) return false;
    return true;
}

bool exactKeys(const QJsonObject &object, const QStringList &keys, const QString &path, QString *error) {
    for (auto it = object.begin(); it != object.end(); ++it)
        if (!keys.contains(it.key())) return fail(error, path + ": unknown field " + it.key());
    for (const auto &key : keys)
        if (!object.contains(key)) return fail(error, path + ": missing field " + key);
    return true;
}

bool integer(const QJsonValue &value, int minimum, int maximum, int *out, const QString &path, QString *error) {
    const double n = value.toDouble();
    if (!value.isDouble() || !std::isfinite(n) || std::floor(n) != n || n < minimum || n > maximum)
        return fail(error, path + QString(": expected integer %1..%2").arg(minimum).arg(maximum));
    *out = static_cast<int>(n);
    return true;
}

bool string(const QJsonValue &value, QString *out, const QString &path, QString *error) {
    if (!value.isString()) return fail(error, path + ": expected string");
    *out = value.toString();
    return true;
}

bool array(const QJsonValue &value, QJsonArray *out, int minimum, int maximum, const QString &path, QString *error) {
    if (!value.isArray()) return fail(error, path + ": expected array");
    *out = value.toArray();
    if (out->size() < minimum || out->size() > maximum)
        return fail(error, path + QString(": expected %1..%2 entries").arg(minimum).arg(maximum));
    return true;
}

// Qt's JSON object parser keeps the last duplicate key. Reject ambiguous imports,
// including keys whose escaped spellings decode to the same member name.
bool uniqueJsonKeys(const QByteArray &data, qsizetype &pos, QString *error) {
    const auto space = [&]() { while (pos < data.size() && QByteArray(" \t\r\n").contains(data[pos])) ++pos; };
    const auto skipString = [&]() {
        ++pos;
        while (pos < data.size()) {
            if (data[pos] == '\\') pos += 2;
            else if (data[pos++] == '"') break;
        }
    };
    space();
    const char token = data[pos];
    if (token == '{') {
        ++pos; space(); QSet<QString> seen;
        if (data[pos] == '}') { ++pos; return true; }
        for (;;) {
            const qsizetype start = pos; skipString();
            const auto key = QJsonDocument::fromJson(QByteArray("[") + data.mid(start, pos - start) + "]").array()[0].toString();
            if (seen.contains(key)) return fail(error, "Duplicate JSON field: " + key);
            seen.insert(key); space(); ++pos;
            if (!uniqueJsonKeys(data, pos, error)) return false;
            space(); if (data[pos++] == '}') return true; space();
        }
    }
    if (token == '[') {
        ++pos; space();
        if (data[pos] == ']') { ++pos; return true; }
        for (;;) {
            if (!uniqueJsonKeys(data, pos, error)) return false;
            space(); if (data[pos++] == ']') return true; space();
        }
    }
    if (token == '"') skipString();
    else while (pos < data.size() && !QByteArray(",]} \t\r\n").contains(data[pos])) ++pos;
    return true;
}

bool readMacro(const QJsonValue &value, Macro *macro, const QString &path, QString *error) {
    if (!value.isObject()) return fail(error, path + ": expected object");
    const auto o = value.toObject();
    if (!exactKeys(o, {"name", "repeats", "events"}, path, error)
        || !string(o["name"], &macro->name, path + ".name", error)
        || !integer(o["repeats"], 1, 100, &macro->repeats, path + ".repeats", error)) return false;
    QJsonArray events;
    if (!array(o["events"], &events, 1, 512, path + ".events", error)) return false;
    for (qsizetype i = 0; i < events.size(); ++i) {
        const auto ep = path + QString(".events[%1]").arg(i);
        if (!events[i].isObject()) return fail(error, ep + ": expected object");
        const auto e = events[i].toObject(); MacroEvent event;
        if (!exactKeys(e, {"type", "value", "delay_ms"}, ep, error)
            || !string(e["type"], &event.type, ep + ".type", error)
            || !integer(e["value"], -32767, 32767, &event.value, ep + ".value", error)
            || !integer(e["delay_ms"], 0, 60000, &event.delayMs, ep + ".delay_ms", error)) return false;
        macro->events.append(event);
    }
    return true;
}

bool readProfile(const QJsonValue &value, Profile *profile, const QString &path, QString *error) {
    if (!value.isObject()) return fail(error, path + ": expected object");
    const auto o = value.toObject();
    if (!exactKeys(o, {"id", "name", "dpi", "enabled", "active_stage", "lighting", "fire_interval_ms", "pointer_speed", "scroll_speed", "buttons", "macros"}, path, error)
        || !string(o["id"], &profile->id, path + ".id", error)
        || !string(o["name"], &profile->name, path + ".name", error)
        || !string(o["lighting"], &profile->lighting, path + ".lighting", error)
        || !integer(o["active_stage"], 0, 3, &profile->activeStage, path + ".active_stage", error)
        || !integer(o["fire_interval_ms"], 8, 300, &profile->fireIntervalMs, path + ".fire_interval_ms", error)
        || !integer(o["pointer_speed"], 1, 10, &profile->pointerSpeed, path + ".pointer_speed", error)
        || !integer(o["scroll_speed"], 1, 10, &profile->scrollSpeed, path + ".scroll_speed", error)) return false;
    QJsonArray dpi, enabled, buttons, macros;
    if (!array(o["dpi"], &dpi, 4, 4, path + ".dpi", error)
        || !array(o["enabled"], &enabled, 4, 4, path + ".enabled", error)
        || !array(o["buttons"], &buttons, 7, 7, path + ".buttons", error)
        || !array(o["macros"], &macros, 0, 32, path + ".macros", error)) return false;
    for (int i = 0; i < 4; ++i) {
        if (!integer(dpi[i], 200, 8800, &profile->dpi[i], path + QString(".dpi[%1]").arg(i), error)) return false;
        if (!enabled[i].isBool()) return fail(error, path + ".enabled: expected booleans");
        profile->enabled[i] = enabled[i].toBool();
    }
    for (int i = 0; i < 7; ++i)
        if (!string(buttons[i], &profile->buttons[i], path + QString(".buttons[%1]").arg(i), error)) return false;
    profile->macros.clear();
    for (qsizetype i = 0; i < macros.size(); ++i) {
        Macro macro;
        if (!readMacro(macros[i], &macro, path + QString(".macros[%1]").arg(i), error)) return false;
        profile->macros.append(macro);
    }
    return true;
}
} // namespace

QVector<int> dpiChoices() {
    return {200, 400, 600, 800, 1000, 1200, 1400, 1600, 1800, 2000, 2400, 3200, 4000, 4800, 5600, 6400, 7200, 8000, 8800};
}

QStringList buttonActions() {
    return {"left_click", "right_click", "middle_click", "forward", "back", "dpi_up", "dpi_down", "dpi_cycle", "fire", "desktop", "double_click", "report_rate", "macro"};
}

QString actionLabel(const QString &action) {
    const QStringList labels{"Left Click", "Right Click", "Middle Click", "Forward", "Back", "DPI Up", "DPI Down", "DPI Cycle", "Fire (draft only)", "Show Desktop (draft only)", "Double Click (draft only)", "Report Rate (draft only)", "Macro (linking deferred)"};
    const auto index = buttonActions().indexOf(action);
    return index < 0 ? "Unknown action" : labels[index];
}

Workspace defaultWorkspace() {
    Workspace workspace;
    const QStringList names{"Office", "Game 1", "Game 2", "Media"};
    for (int i = 0; i < 4; ++i) {
        Profile profile; profile.id = profileIds[i]; profile.name = names[i];
        workspace.profiles.append(profile);
    }
    return workspace;
}

QString validateProfile(const Profile &p) {
    if (!profileIds.contains(p.id)) return "Profile id must be office, game1, game2, or media";
    if (!validName(p.name)) return "Profile name must contain 1..64 characters without control characters or outer whitespace";
    if (p.buttons[0] != "left_click") return "Physical Left Click must remain assigned to left_click";
    for (const auto &button : p.buttons)
        if (!buttonActions().contains(button)) return "Unknown button action: " + button;
    for (int dpi : p.dpi)
        if (!dpiChoices().contains(dpi)) return "DPI must be one of the target's 19 documented choices";
    if (p.activeStage < 0 || p.activeStage > 3 || !p.enabled[p.activeStage]) return "Active DPI stage must be an enabled stage from 0..3";
    if (!lightingModes.contains(p.lighting)) return "Unknown lighting mode";
    if (p.fireIntervalMs < 8 || p.fireIntervalMs > 300) return "Fire interval must be 8..300 ms";
    if (p.pointerSpeed < 1 || p.pointerSpeed > 10 || p.scrollSpeed < 1 || p.scrollSpeed > 10) return "Pointer and scroll speeds must be 1..10";
    if (p.macros.size() > 32) return "At most 32 local macros per profile";
    QSet<QString> names;
    for (const auto &macro : p.macros) {
        if (!validName(macro.name)) return "Macro names must contain 1..64 characters without control characters or outer whitespace";
        const auto name = macro.name.toCaseFolded();
        if (names.contains(name)) return "Macro names must be unique within a profile";
        names.insert(name);
        if (macro.repeats < 1 || macro.repeats > 100) return "Macro repeat count must be 1..100";
        if (macro.events.isEmpty() || macro.events.size() > 512) return "A macro must contain 1..512 events";
        QSet<int> keys, buttons; qint64 duration = 0;
        for (const auto &event : macro.events) {
            if (!eventTypes.contains(event.type)) return "Unknown macro event type: " + event.type;
            if (event.delayMs < 0 || event.delayMs > 60000) return "Event delay must be 0..60000 ms";
            duration += event.delayMs;
            if (event.type == "delay") {
                if (event.value != 0) return "Delay events must have value 0";
            } else if (event.type.startsWith("key_")) {
                if (event.value < 4 || event.value > 231) return "Key values must be numeric HID-usage drafts from 4..231";
                if (event.type == "key_press") {
                    if (keys.contains(event.value)) return "A key cannot be pressed twice without release";
                    keys.insert(event.value);
                } else {
                    if (!keys.remove(event.value)) return "A key release must follow its matching press";
                }
            } else if (event.type.startsWith("mouse_")) {
                if (event.value < 1 || event.value > 5) return "Mouse button values must be 1..5";
                if (event.type == "mouse_press") {
                    if (buttons.contains(event.value)) return "A mouse button cannot be pressed twice without release";
                    buttons.insert(event.value);
                } else if (!buttons.remove(event.value)) return "A mouse release must follow its matching press";
            } else if (!event.value || event.value < -32767 || event.value > 32767) return "Movement must be a nonzero integer from -32767..32767";
        }
        if (!keys.isEmpty() || !buttons.isEmpty()) return "Every macro key and mouse press must have a matching release";
        if (duration > 300000 || duration * macro.repeats > 3600000) return "Macro delay totals are limited to 5 minutes per iteration and 1 hour with repeats";
    }
    return {};
}

QString validateWorkspace(const Workspace &w) {
    if (w.schemaVersion != 1) return "Unsupported workspace schema version";
    if (w.profiles.size() != 4) return "Workspace must contain exactly four local profiles";
    if (w.currentProfile < 0 || w.currentProfile > 3) return "Current profile must be 0..3";
    for (int i = 0; i < 4; ++i) {
        if (w.profiles[i].id != profileIds[i]) return "Profiles must appear in office, game1, game2, media order";
        const auto error = validateProfile(w.profiles[i]);
        if (!error.isEmpty()) return QString("Profile %1: ").arg(i + 1) + error;
    }
    return {};
}

QByteArray workspaceToJson(const Workspace &w) {
    if (!validateWorkspace(w).isEmpty()) return {};
    QJsonArray profiles;
    for (const auto &p : w.profiles) {
        QJsonArray dpi, enabled, buttons, macros;
        for (int d : p.dpi) dpi.append(d);
        for (bool e : p.enabled) enabled.append(e);
        for (const auto &b : p.buttons) buttons.append(b);
        for (const auto &macro : p.macros) {
            QJsonArray events;
            for (const auto &e : macro.events) events.append(QJsonObject{{"type", e.type}, {"value", e.value}, {"delay_ms", e.delayMs}});
            macros.append(QJsonObject{{"name", macro.name}, {"repeats", macro.repeats}, {"events", events}});
        }
        profiles.append(QJsonObject{{"id", p.id}, {"name", p.name}, {"dpi", dpi}, {"enabled", enabled}, {"active_stage", p.activeStage}, {"lighting", p.lighting}, {"fire_interval_ms", p.fireIntervalMs}, {"pointer_speed", p.pointerSpeed}, {"scroll_speed", p.scrollSpeed}, {"buttons", buttons}, {"macros", macros}});
    }
    return QJsonDocument(QJsonObject{{"schema_version", w.schemaVersion}, {"current_profile", w.currentProfile}, {"profiles", profiles}}).toJson(QJsonDocument::Indented);
}

bool workspaceFromJson(const QByteArray &data, Workspace *out, QString *error) {
    if (error) error->clear();
    if (!out) return fail(error, "Missing destination workspace");
    if (data.size() > maxFileBytes) return fail(error, "Workspace file exceeds 1 MiB limit");
    QJsonParseError parse;
    const auto document = QJsonDocument::fromJson(data, &parse);
    if (parse.error != QJsonParseError::NoError) return fail(error, "Invalid JSON: " + parse.errorString());
    if (!document.isObject()) return fail(error, "Workspace must be a JSON object");
    qsizetype pos = data.startsWith(QByteArray("\xef\xbb\xbf", 3)) ? 3 : 0;
    if (!uniqueJsonKeys(data, pos, error)) return false;
    const auto o = document.object(); Workspace candidate;
    if (!exactKeys(o, {"schema_version", "current_profile", "profiles"}, "workspace", error)
        || !integer(o["schema_version"], 1, 1, &candidate.schemaVersion, "schema_version", error)
        || !integer(o["current_profile"], 0, 3, &candidate.currentProfile, "current_profile", error)) return false;
    QJsonArray profiles;
    if (!array(o["profiles"], &profiles, 4, 4, "profiles", error)) return false;
    for (int i = 0; i < 4; ++i) {
        Profile profile;
        if (!readProfile(profiles[i], &profile, QString("profiles[%1]").arg(i), error)) return false;
        candidate.profiles.append(profile);
    }
    const auto invalid = validateWorkspace(candidate);
    if (!invalid.isEmpty()) return fail(error, invalid);
    *out = candidate;
    return true;
}

bool loadWorkspace(const QString &path, Workspace *out, QString *error) {
    if (error) error->clear();
    // Check before opening: an accidental /dev path or FIFO must never become
    // an input stream merely because it was supplied as an import filename.
    if (!QFileInfo(path).isFile()) return fail(error, "Workspace source must be a regular file");
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return fail(error, file.errorString());
    if (file.size() > maxFileBytes) return fail(error, "Workspace file exceeds 1 MiB limit");
    const auto data = file.read(maxFileBytes + 1);
    if (file.error() != QFileDevice::NoError) return fail(error, file.errorString());
    return workspaceFromJson(data, out, error);
}

bool saveWorkspace(const QString &path, const Workspace &w, QString *error) {
    if (error) error->clear();
    const auto invalid = validateWorkspace(w);
    if (!invalid.isEmpty()) return fail(error, invalid);
    const auto data = workspaceToJson(w);
    if (data.size() > maxFileBytes) return fail(error, "Workspace file exceeds 1 MiB limit");
    const QFileInfo destination(path);
    if (destination.isSymLink() || (destination.exists() && !destination.isFile()))
        return fail(error, "Workspace destination must be a regular file, never a symlink or special file");
    QSaveFile file(path); file.setDirectWriteFallback(false);
    if (!file.open(QIODevice::WriteOnly)) return fail(error, file.errorString());
    if (file.write(data) != data.size()) { file.cancelWriting(); return fail(error, file.errorString()); }
    if (!file.commit()) return fail(error, file.errorString());
    return true;
}
} // namespace swapitech
