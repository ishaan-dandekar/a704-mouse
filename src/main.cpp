#include "swapitech/device.h"
#include "swapitech/mainwindow.h"
#include "swapitech/model.h"
#include "swapitech/protocol.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QTextStream>
#include <QTimer>
#include <memory>

int main(int argc, char **argv)
{
    QStringList arguments;
    for (int i = 0; i < argc; ++i)
        arguments << QString::fromLocal8Bit(argv[i]);
    QCommandLineParser parser;
    parser.setApplicationDescription("Native ST-MWG-01 local profile editor and offline protocol preview. Hardware writes are disabled.");
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addOptions({
        {"inspect", "Print exact-mouse sysfs metadata as JSON. No device nodes are opened."},
        {"preview", "Print offline report preview for a native profile file.", "file"},
        {"validate", "Validate a native profile file without changing it.", "file"},
        {"export-defaults", "Write illustrative local profiles to a new JSON file.", "file"},
        {"profile", "Select profile 1-4 for --preview (default: saved selection).", "number"},
        {"config", "Use this GUI profile file instead of the user config location.", "file"},
        {"screenshot", "Save a GUI screenshot then exit (no settings are saved).", "png"}
    });
    // Parse before constructing a graphical application: headless commands,
    // equals-form options and invalid arguments must never require a display.
    if (!parser.parse(arguments)) {
        QTextStream(stderr) << parser.errorText() << '\n';
        return 2;
    }
    const bool cli = parser.isSet("inspect") || parser.isSet("preview")
        || parser.isSet("validate") || parser.isSet("export-defaults")
        || parser.isSet("help") || parser.isSet("version")
        || arguments.contains("--help-all");
    std::unique_ptr<QCoreApplication> app;
    if (cli)
        app = std::make_unique<QCoreApplication>(argc, argv);
    else
        app = std::make_unique<QApplication>(argc, argv);
    QCoreApplication::setOrganizationName("SwapitechTools");
    QCoreApplication::setApplicationName("swapitech-fighter");
    QCoreApplication::setApplicationVersion("0.1.0");
    parser.process(*app);
    QTextStream out(stdout);
    QTextStream err(stderr);
    const int commands = int(parser.isSet("inspect")) + int(parser.isSet("preview"))
        + int(parser.isSet("validate")) + int(parser.isSet("export-defaults"));
    if (commands > 1 || !parser.positionalArguments().isEmpty()
        || (parser.isSet("profile") && !parser.isSet("preview"))
        || (commands && (parser.isSet("screenshot") || parser.isSet("config")))) {
        err << "Choose one CLI command, or launch the GUI. --profile is only valid with --preview.\n";
        return 2;
    }
    if (parser.isSet("inspect")) {
        QJsonArray devices;
        for (const auto &device : swapitech::discoverMouse())
            devices.append(QJsonObject{{"hid_path", device.hidPath}, {"usb_parent", device.usbParent},
                {"interface", device.interfaceNumber}, {"revision", device.revision}, {"product", device.product},
                {"descriptor_sha256", device.descriptorSha256}, {"examined_layout", device.compatible},
                {"settings_known", false}, {"reason", device.reason}});
        out << QJsonDocument(QJsonObject{{"target", "30fa:1701"}, {"hardware_writes", false},
            {"memory_type", "unknown"}, {"devices", devices}}).toJson();
        return 0;
    }
    if (parser.isSet("export-defaults")) {
        const QString path = parser.value("export-defaults");
        QFile destination(path);
        // Exclusive creation prevents replacement if another process creates
        // this destination after argument parsing.
        if (!destination.open(QIODevice::WriteOnly | QIODevice::NewOnly)) {
            err << "Cannot create a new file: " << destination.errorString() << '\n';
            return 1;
        }
        const QByteArray data = swapitech::workspaceToJson(swapitech::defaultWorkspace());
        if (destination.write(data) != data.size() || !destination.flush()) {
            err << "Cannot write profiles: " << destination.errorString() << '\n';
            destination.close();
            destination.remove();
            return 1;
        }
        destination.close();
        out << "Local draft profiles written to " << path << ". No device settings changed.\n";
        return 0;
    }
    if (parser.isSet("preview") || parser.isSet("validate")) {
        swapitech::Workspace workspace;
        QString error;
        if (!swapitech::loadWorkspace(parser.value(parser.isSet("preview") ? "preview" : "validate"), &workspace, &error)) {
            err << error << '\n';
            return 1;
        }
        if (parser.isSet("validate")) {
            out << "Valid version-1 workspace: four local profiles. No device settings changed.\n";
            return 0;
        }
        int index = workspace.currentProfile;
        if (parser.isSet("profile")) {
            bool ok = false;
            const int value = parser.value("profile").toInt(&ok);
            if (!ok || value < 1 || value > 4) {
                err << "--profile must be 1 through 4.\n";
                return 2;
            }
            index = value - 1;
        }
        out << "Profile: " << workspace.profiles[index].name << '\n'
            << swapitech::previewText(swapitech::previewProfile(workspace.profiles[index])) << '\n';
        return 0;
    }
    const QString path = parser.isSet("config") ? parser.value("config")
        : QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation) + "/profiles.json";
    swapitech::MainWindow window(path);
    window.show();
    if (parser.isSet("screenshot")) {
        const QString destination = parser.value("screenshot");
        QTimer::singleShot(350, &window, [&window, destination, &app] {
            const QFileInfo info(destination);
            const bool saved = !info.exists() && !info.isSymLink()
                && QFileInfo(info.absolutePath()).isDir() && window.grab().save(destination);
            app->exit(saved ? 0 : 1);
        });
    }
    return app->exec();
}
