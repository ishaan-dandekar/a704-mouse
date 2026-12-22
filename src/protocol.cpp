#include "swapitech/protocol.h"

namespace swapitech {
namespace {
quint8 enabledMask(const Profile &profile) {
    quint8 mask = 0;
    for (int i = 0; i < 4; ++i) if (profile.enabled[i]) mask |= quint8(1u << i);
    return mask;
}
QByteArray report(std::initializer_list<int> values) {
    QByteArray bytes;
    for (int value : values) bytes.append(static_cast<char>(value));
    return bytes;
}
bool capturedConfiguration(const Profile &p) {
    return p.activeStage == 0 && enabledMask(p) == 15
        && (p.dpi == std::array<int, 4>{{2000, 2400, 3200, 2400}}
            || p.dpi == std::array<int, 4>{{2400, 2400, 3200, 2400}});
}
} // namespace

QVector<PlannedReport> dpiReports(const Profile &profile, QString *error) {
    if (error) error->clear();
    const auto invalid = validateProfile(profile);
    if (!invalid.isEmpty()) { if (error) *error = invalid; return {}; }
    const QVector<int> codes{0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0c,0x0d,0x0e,0x0f,0x10,0x11,0x12,0x13,0x14};
    const auto choices = dpiChoices();
    const int mask = enabledMask(profile);
    const auto evidence = capturedConfiguration(profile)
        ? QString("Exact bytes match a captured 2000/2400 stage-1 configuration; USB completion only, no settings readback or persistence proof.")
        : QString("Static formula only for this configuration; current stage, mask, or DPI combination has not been captured or tested.");
    QVector<PlannedReport> result;
    for (int stage = 0; stage < 4; ++stage) {
        const int code = codes[choices.indexOf(profile.dpi[stage])];
        result.append({QString("DPI stage %1: value %2 (first report)").arg(stage + 1).arg(profile.dpi[stage]),
            report({7, 9, 0x10 + profile.activeStage + 0x40 * (code >> 4), (0x10 * code + stage + 8) & 255, mask, 0, 0, 0}), evidence});
        result.append({QString("DPI stage %1: second report (firmware meaning unresolved)").arg(stage + 1),
            report({7, 9, 0x10 + profile.activeStage, stage, mask, 0, 0, 0}), evidence});
    }
    return result;
}

PlannedReport lightingReport(const Profile &profile, quint8 priorEnabledMask, QString *error) {
    if (error) error->clear();
    const auto invalid = validateProfile(profile);
    if (!invalid.isEmpty()) { if (error) *error = invalid; return {}; }
    if (priorEnabledMask < 1 || priorEnabledMask > 15) {
        if (error) *error = "Lighting context must explicitly carry the preceding DPI enabled mask (1..15)";
        return {};
    }
    const QStringList modes{"slow", "fast", "static", "off"};
    const int values[]{0x10, 0x13, 0x16, 0x17};
    const bool captured = profile.lighting == "static" && priorEnabledMask == 15;
    return {"Lighting: " + profile.lighting + " (tail from preceding DPI context)",
        report({7, 0x13, 0x7f, values[modes.indexOf(profile.lighting)], priorEnabledMask, 0, 0, 0}),
        captured ? "Exact static-lighting bytes appeared in both captures; no mode change or physical lighting verification was performed."
                 : "Static reconstruction only; this lighting mode or tail context has not been tested. Tail bytes are retained context, not proven padding."};
}

Preview previewProfile(const Profile &profile) {
    Preview preview;
    QString error;
    preview.reports = dpiReports(profile, &error);
    if (!error.isEmpty()) { preview.notices.append("Invalid local draft: " + error); return preview; }
    const auto lighting = lightingReport(profile, enabledMask(profile), &error);
    if (!error.isEmpty()) { preview.reports.clear(); preview.notices.append(error); return preview; }
    preview.reports.append(lighting);
    preview.notices = {
        "OFFLINE PREVIEW ONLY: no transport exists; hardware writes are disabled.",
        "These eight DPI reports and one contextual lighting report are a partial reconstruction, not the vendor's full 18-report Apply batch.",
        "Button assignments, fire interval, report rate, host pointer/scroll settings, and macros are local drafts; no command or OS action is generated for them.",
        "The second DPI report is not identified as a commit. Memory type, persistence, readback, safe pacing, recovery and firmware acknowledgement remain unresolved.",
        "Changing, importing or exporting profiles does not apply settings to the mouse. Local values do not describe its current settings."
    };
    return preview;
}

QString previewText(const Preview &preview) {
    QStringList lines = preview.notices;
    lines.append(QString{});
    for (qsizetype i = 0; i < preview.reports.size(); ++i) {
        const auto &r = preview.reports[i];
        lines.append(QString("%1. %2\n   %3\n   %4").arg(i + 1).arg(r.purpose, QString::fromLatin1(r.bytes.toHex(' ').toUpper()), r.evidence));
    }
    return lines.join('\n');
}
} // namespace swapitech
