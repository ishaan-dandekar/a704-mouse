#include "swapitech/model.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>
#include <functional>
#ifdef Q_OS_UNIX
#include <sys/stat.h>
#endif

using namespace swapitech;

namespace {
QByteArray changedProfile(const std::function<void(QJsonObject &)> &change) {
    auto root = QJsonDocument::fromJson(workspaceToJson(defaultWorkspace())).object();
    auto profiles = root["profiles"].toArray(); auto profile = profiles[0].toObject();
    change(profile); profiles[0] = profile; root["profiles"] = profiles;
    return QJsonDocument(root).toJson();
}
Macro balancedMacro() {
    return {"Example", 2, {{"key_press", 4, 15}, {"mouse_press", 1, 15}, {"move_x", -12, 15}, {"move_y", 7, 15}, {"mouse_release", 1, 15}, {"key_release", 4, 15}, {"delay", 0, 20}}};
}
}

class ModelTest : public QObject {
    Q_OBJECT
private slots:
    void defaultsAndRoundtrip() {
        auto workspace = defaultWorkspace();
        QCOMPARE(workspace.profiles.size(), 4);
        QCOMPARE(workspace.profiles[0].id, QString("office"));
        QCOMPARE(workspace.profiles[1].id, QString("game1"));
        QCOMPARE(workspace.profiles[2].id, QString("game2"));
        QCOMPARE(workspace.profiles[3].id, QString("media"));
        QVERIFY(validateWorkspace(workspace).isEmpty());
        workspace.profiles[2].name = QString::fromUtf8("Practice – local draft");
        workspace.profiles[2].macros.append(balancedMacro());
        workspace.currentProfile = 2;
        Workspace decoded; QString error;
        const auto json = workspaceToJson(workspace);
        QVERIFY2(workspaceFromJson(json, &decoded, &error), qPrintable(error));
        QVERIFY(error.isEmpty());
        QCOMPARE(workspaceToJson(decoded), json);
        QVERIFY2(workspaceFromJson(QByteArray("\xef\xbb\xbf",3)+json,&decoded,&error),qPrintable(error));
        QCOMPARE(workspaceToJson(decoded), json);
    }

    void malformedImports_data() {
        QTest::addColumn<QByteArray>("input");
        QTest::newRow("syntax") << QByteArray("{");
        QTest::newRow("array-root") << QByteArray("[]");
        QTest::newRow("missing-required") << QByteArray("{}");
        auto root = QJsonDocument::fromJson(workspaceToJson(defaultWorkspace())).object();
        auto changed = root; changed["schema_version"] = 2;
        QTest::newRow("unsupported-schema") << QJsonDocument(changed).toJson();
        changed = root; changed["current_profile"] = true;
        QTest::newRow("boolean-is-not-integer") << QJsonDocument(changed).toJson();
        changed = root; changed["future_field"] = 1;
        QTest::newRow("unknown-root-field") << QJsonDocument(changed).toJson();
        changed = root; changed["profiles"] = QJsonArray();
        QTest::newRow("profile-count") << QJsonDocument(changed).toJson();
        QTest::newRow("unknown-profile-field") << changedProfile([](auto &p) { p["future"] = 1; });
        QTest::newRow("missing-profile-field") << changedProfile([](auto &p) { p.remove("dpi"); });
        QTest::newRow("fractional-number") << changedProfile([](auto &p) { p["fire_interval_ms"] = 8.5; });
        QTest::newRow("string-is-not-number") << changedProfile([](auto &p) { p["pointer_speed"] = "5"; });
        QTest::newRow("huge-number") << changedProfile([](auto &p) { p["active_stage"] = 1e80; });
        QTest::newRow("nonarray-dpi") << changedProfile([](auto &p) { p["dpi"] = "2000"; });
        QTest::newRow("dpi-count") << changedProfile([](auto &p) { p["dpi"] = QJsonArray{2000,2400,3200}; });
        QTest::newRow("noncatalog-dpi") << changedProfile([](auto &p) { p["dpi"] = QJsonArray{2200,2400,3200,2400}; });
        QTest::newRow("nonnumeric-dpi") << changedProfile([](auto &p) { p["dpi"] = QJsonArray{"2000",2400,3200,2400}; });
        QTest::newRow("numeric-enable") << changedProfile([](auto &p) { p["enabled"] = QJsonArray{1,true,true,true}; });
        QTest::newRow("none-enabled") << changedProfile([](auto &p) { p["enabled"] = QJsonArray{false,false,false,false}; });
        QTest::newRow("disabled-current") << changedProfile([](auto &p) { p["enabled"] = QJsonArray{false,true,true,true}; });
        QTest::newRow("unsafe-left-binding") << changedProfile([](auto &p) { auto b = p["buttons"].toArray(); b[0] = "right_click"; p["buttons"] = b; });
        QTest::newRow("unknown-binding") << changedProfile([](auto &p) { auto b = p["buttons"].toArray(); b[2] = "firmware_reset"; p["buttons"] = b; });
        QTest::newRow("nonstring-name") << changedProfile([](auto &p) { p["name"] = 12; });
        QTest::newRow("unknown-lighting") << changedProfile([](auto &p) { p["lighting"] = "rainbow"; });
        QTest::newRow("wrong-id") << changedProfile([](auto &p) { p["id"] = "game1"; });
        QTest::newRow("nonarray-macros") << changedProfile([](auto &p) { p["macros"] = QJsonObject(); });
        QTest::newRow("unknown-macro-field") << changedProfile([](auto &p) { p["macros"] = QJsonArray{QJsonObject{{"name","M"},{"repeats",1},{"events",QJsonArray{}},{"execute",true}}}; });
        QTest::newRow("unknown-event-field") << changedProfile([](auto &p) { p["macros"] = QJsonArray{QJsonObject{{"name","M"},{"repeats",1},{"events",QJsonArray{QJsonObject{{"type","delay"},{"value",0},{"delay_ms",15},{"run",true}}}}}}; });
        QTest::newRow("duplicate-field") << QByteArray("{\"schema_version\":2,\"schema_version\":1,\"current_profile\":0,\"profiles\":[]}");
        auto duplicate = workspaceToJson(defaultWorkspace());
        duplicate.replace("\"schema_version\": 1", "\"schema_version\": 1, \"schema_\\u0076ersion\": 1");
        QTest::newRow("escaped-duplicate-field") << duplicate;
        QTest::newRow("bom-escaped-duplicate-field") << QByteArray("\xef\xbb\xbf",3) + duplicate;
        QTest::newRow("over-file-cap") << QByteArray(1024 * 1024 + 1, ' ');
    }

    void malformedImports() {
        QFETCH(QByteArray, input);
        auto destination = defaultWorkspace(); destination.profiles[0].name = "Keep this draft";
        const auto before = workspaceToJson(destination); QString error;
        QVERIFY(!workspaceFromJson(input, &destination, &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(workspaceToJson(destination), before);
    }

    void numericAndSafetyLimits() {
        auto p = defaultWorkspace().profiles[0];
        QCOMPARE(dpiChoices().size(), 19);
        for (int dpi : dpiChoices()) { p.dpi[0] = dpi; QVERIFY(validateProfile(p).isEmpty()); }
        for (int value : {7,301}) { auto bad=p; bad.fireIntervalMs=value; QVERIFY(!validateProfile(bad).isEmpty()); }
        for (int value : {0,11}) {
            auto bad=p; bad.pointerSpeed=value; QVERIFY(!validateProfile(bad).isEmpty());
            bad=p; bad.scrollSpeed=value; QVERIFY(!validateProfile(bad).isEmpty());
        }
        p.fireIntervalMs=300; p.pointerSpeed=10; p.scrollSpeed=1;
        p.activeStage=3; p.enabled={{false,false,false,true}};
        QVERIFY(validateProfile(p).isEmpty());
        p.buttons[0]="right_click";
        QVERIFY(!validateProfile(p).isEmpty());
        auto w=defaultWorkspace(); w.profiles[0]=p;
        QVERIFY(workspaceToJson(w).isEmpty());
    }

    void macroSafety() {
        auto p=defaultWorkspace().profiles[0];p.macros={balancedMacro()};
        QVERIFY(validateProfile(p).isEmpty());
        const QVector<MacroEvent> invalidEvents{{"key_press",4,0},{"key_release",4,0},{"mouse_press",1,0},{"mouse_release",1,0},{"key_press",3,0},{"key_press",232,0},{"mouse_press",6,0},{"move_x",0,0},{"move_y",32768,0},{"delay",1,0},{"delay",0,60001},{"shell",0,0}};
        for (const auto &event : invalidEvents) {
            auto bad=p;bad.macros[0].events={event};
            QVERIFY2(!validateProfile(bad).isEmpty(),qPrintable(event.type));
        }
        auto bad=p;bad.macros[0].events={{"key_press",4,0},{"key_press",4,0},{"key_release",4,0}};
        QVERIFY(!validateProfile(bad).isEmpty());
        bad=p;bad.macros[0].events={{"mouse_press",1,0},{"mouse_press",1,0},{"mouse_release",1,0}};
        QVERIFY(!validateProfile(bad).isEmpty());
        bad=p;bad.macros.append(balancedMacro());bad.macros[1].name="eXAMPLE";
        QVERIFY(!validateProfile(bad).isEmpty());
        for(int repeats:{0,101}) {bad=p;bad.macros[0].repeats=repeats;QVERIFY(!validateProfile(bad).isEmpty());}
        bad=p;bad.macros[0].events=QVector<MacroEvent>(513,MacroEvent{});
        QVERIFY(!validateProfile(bad).isEmpty());
        bad=p;bad.macros[0].events=QVector<MacroEvent>(6,MacroEvent{"delay",0,60000});
        QVERIFY(!validateProfile(bad).isEmpty());
        bad=p;bad.macros[0].events={{"delay",0,60000}};bad.macros[0].repeats=100;
        QVERIFY(!validateProfile(bad).isEmpty());
        bad=p;bad.macros[0].name=" ";QVERIFY(!validateProfile(bad).isEmpty());
    }

    void explicitAtomicFilesAndRecovery() {
        QTemporaryDir directory;QVERIFY(directory.isValid());
        const auto path=directory.filePath("profiles.json");auto baseline=defaultWorkspace();QString error;
        QVERIFY2(saveWorkspace(path,baseline,&error),qPrintable(error));
        Workspace loaded;QVERIFY2(loadWorkspace(path,&loaded,&error),qPrintable(error));
        QCOMPARE(workspaceToJson(loaded),workspaceToJson(baseline));
        QFile file(path);QVERIFY(file.open(QIODevice::ReadOnly));const auto original=file.readAll();file.close();
        auto unsafe=baseline;unsafe.profiles[0].buttons[0]="fire";
        QVERIFY(!saveWorkspace(path,unsafe,&error));
        QVERIFY(file.open(QIODevice::ReadOnly));QCOMPARE(file.readAll(),original);file.close();
        QVERIFY(file.open(QIODevice::WriteOnly|QIODevice::Truncate));file.write("{broken");file.close();
        QVERIFY(!loadWorkspace(path,&loaded,&error));
        QCOMPARE(workspaceToJson(loaded),workspaceToJson(baseline));
        QVERIFY(!loadWorkspace(directory.filePath("absent.json"),&loaded,&error));
        QVERIFY(!saveWorkspace(directory.filePath("missing-parent/profiles.json"),baseline,&error));
        QVERIFY(!workspaceFromJson(original,nullptr,&error));
    }

    void specialFilesAndSymlinkDestinationsAreRejected() {
        QTemporaryDir directory;QVERIFY(directory.isValid());
        const auto path=directory.filePath("profiles.json");const auto baseline=defaultWorkspace();QString error;
        QVERIFY(saveWorkspace(path,baseline,&error));
        QFile file(path);QVERIFY(file.open(QIODevice::ReadOnly));const auto original=file.readAll();file.close();
        const auto link=directory.filePath("link.json");
        QVERIFY(QFile::link(path,link));
        QVERIFY(!saveWorkspace(link,baseline,&error));QVERIFY(!error.isEmpty());
        QVERIFY(file.open(QIODevice::ReadOnly));QCOMPARE(file.readAll(),original);file.close();
        const auto absent=directory.filePath("absent.json");const auto dangling=directory.filePath("dangling.json");
        QVERIFY(QFile::link(absent,dangling));
        QVERIFY(!saveWorkspace(dangling,baseline,&error));QVERIFY(!QFileInfo::exists(absent));
        Workspace loaded=baseline;
        QVERIFY(!loadWorkspace(directory.path(),&loaded,&error));
        QVERIFY(!saveWorkspace(directory.path(),baseline,&error));
#ifdef Q_OS_UNIX
        const auto fifo=directory.filePath("input.fifo");
        QCOMPARE(::mkfifo(QFile::encodeName(fifo).constData(),0600),0);
        // Both operations must return without opening/blocking on the FIFO.
        QVERIFY(!loadWorkspace(fifo,&loaded,&error));
        QVERIFY(!saveWorkspace(fifo,baseline,&error));
#endif
        QCOMPARE(workspaceToJson(loaded),original);
    }
};
QTEST_GUILESS_MAIN(ModelTest)
#include "test_model.moc"
