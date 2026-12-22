#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QVector>
#include <array>

namespace swapitech {

struct MacroEvent {
    QString type = "delay";
    int value = 0;
    int delayMs = 15;
};

struct Macro {
    QString name;
    int repeats = 1;
    QVector<MacroEvent> events;
};

struct Profile {
    QString id;
    QString name;
    std::array<int, 4> dpi{{2000, 2400, 3200, 2400}};
    std::array<bool, 4> enabled{{true, true, true, true}};
    int activeStage = 0;
    QString lighting = "static";
    int fireIntervalMs = 8;
    int pointerSpeed = 5;
    int scrollSpeed = 2;
    std::array<QString, 7> buttons{{"left_click", "right_click", "middle_click", "forward", "back", "dpi_up", "dpi_down"}};
    QVector<Macro> macros;
};

struct Workspace {
    int schemaVersion = 1;
    int currentProfile = 0;
    QVector<Profile> profiles;
};

QVector<int> dpiChoices();
QStringList buttonActions();
QString actionLabel(const QString &action);
Workspace defaultWorkspace();
QString validateProfile(const Profile &profile);
QString validateWorkspace(const Workspace &workspace);
QByteArray workspaceToJson(const Workspace &workspace);
bool workspaceFromJson(const QByteArray &data, Workspace *out, QString *error);
bool loadWorkspace(const QString &path, Workspace *out, QString *error);
bool saveWorkspace(const QString &path, const Workspace &workspace, QString *error);

} // namespace swapitech
