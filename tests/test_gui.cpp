#include "swapitech/mainwindow.h"
#include "swapitech/model.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

using swapitech::MainWindow;

class GuiTests final : public QObject {
    Q_OBJECT
private slots:
    void startsOfflineWithoutSaving();
    void profileDraftsSurviveSwitchAndRoundTrip();
    void protectsLeftClickAndLastDpiStage();
    void previewDoesNotSaveOrApply();
    void macroAuthoringValidatesBeforeSave();
    void dirtyCloseCanBeCancelled();
    void corruptOriginalRemainsProtected();
    void profileSelectionNeedsExplicitSave();
    void minimumLayoutKeepsActionsReachable();
    void firstSaveCreatesOnlyOnExplicitSave();
};

void GuiTests::startsOfflineWithoutSaving() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath("workspace.json");
    MainWindow window(path);
    QVERIFY(!QFile::exists(path));
    QVERIFY(!window.isDirty());
    QVERIFY(window.findChild<QPushButton *>("saveButton")->isEnabled());
    QVERIFY(!window.findChild<QPushButton *>("applyButton")->isEnabled());
    QVERIFY(!window.findChild<QPushButton *>("playMacroButton")->isEnabled());
    QVERIFY(window.findChild<QLabel *>("workspaceStatus")->text().contains("unknown"));
}

void GuiTests::profileDraftsSurviveSwitchAndRoundTrip() {
    QTemporaryDir directory;
    const QString path = directory.filePath("workspace.json");
    MainWindow window(path);
    auto *profiles = window.findChild<QComboBox *>("profileSelector");
    auto *dpi = window.findChild<QComboBox *>("dpi0");
    QCOMPARE(profiles->count(), 4);
    dpi->setCurrentIndex(dpi->findData(2400));
    QVERIFY(window.isDirty());
    profiles->setCurrentIndex(1);
    dpi->setCurrentIndex(dpi->findData(3200));
    profiles->setCurrentIndex(0);
    QCOMPARE(dpi->currentData().toInt(), 2400);
    QVERIFY(!QFile::exists(path));
    QString error;
    QVERIFY2(window.saveLocally(&error), qPrintable(error));
    QVERIFY(!window.isDirty());
    MainWindow reloaded(path);
    QCOMPARE(reloaded.workspace().profiles[0].dpi[0], 2400);
    QCOMPARE(reloaded.workspace().profiles[1].dpi[0], 3200);
    QVERIFY(!reloaded.isDirty());
    dpi->setCurrentIndex(dpi->findData(4000));
    window.findChild<QPushButton *>("revertButton")->click();
    QCOMPARE(dpi->currentData().toInt(), 2400);
    QVERIFY(!window.isDirty());
}

void GuiTests::protectsLeftClickAndLastDpiStage() {
    QTemporaryDir directory;
    MainWindow window(directory.filePath("workspace.json"));
    auto *left = window.findChild<QComboBox *>("button0");
    QVERIFY(!left->isEnabled());
    QCOMPARE(left->currentData().toString(), QString("left_click"));
    for (int i = 1; i < 4; ++i) window.findChild<QCheckBox *>(QString("enabled%1").arg(i))->setChecked(false);
    window.findChild<QCheckBox *>("enabled0")->setChecked(false);
    QVERIFY(window.findChild<QCheckBox *>("enabled0")->isChecked());
    QVERIFY(window.workspace().profiles[0].enabled[0]);
    QCOMPARE(window.workspace().profiles[0].activeStage, 0);
    window.findChild<QCheckBox *>("enabled1")->setChecked(true);
    window.findChild<QRadioButton *>("active1")->setChecked(true);
    window.findChild<QCheckBox *>("enabled1")->setChecked(false);
    QCOMPARE(window.workspace().profiles[0].activeStage, 0);
}

void GuiTests::previewDoesNotSaveOrApply() {
    QTemporaryDir directory;
    const QString path = directory.filePath("workspace.json");
    MainWindow window(path);
    auto *dpi = window.findChild<QComboBox *>("dpi0");
    dpi->setCurrentIndex(dpi->findData(2400));
    window.findChild<QPushButton *>("previewButton")->click();
    const QString preview = window.findChild<QPlainTextEdit *>("protocolPreview")->toPlainText();
    QVERIFY(!preview.isEmpty());
    QVERIFY(preview.contains("07 09", Qt::CaseInsensitive));
    QVERIFY(!QFile::exists(path));
    QVERIFY(window.isDirty());
    QVERIFY(!window.findChild<QPushButton *>("applyButton")->isEnabled());
    dpi->setCurrentIndex(dpi->findData(3200));
    QVERIFY(window.findChild<QPlainTextEdit *>("protocolPreview")->toPlainText().contains("fresh offline preview"));
}

void GuiTests::macroAuthoringValidatesBeforeSave() {
    QTemporaryDir directory;
    const QString path = directory.filePath("workspace.json");
    MainWindow window(path);
    window.findChild<QPushButton *>("addMacroButton")->click();
    QCOMPARE(window.workspace().profiles[0].macros.size(), 1);
    auto *type = window.findChild<QComboBox *>("eventType0");
    type->setCurrentIndex(type->findData("key_press"));
    QString error;
    QVERIFY(!window.saveLocally(&error));
    QVERIFY(!error.isEmpty());
    QVERIFY(!QFile::exists(path));
    window.findChild<QPushButton *>("addEventButton")->click();
    type = window.findChild<QComboBox *>("eventType1");
    type->setCurrentIndex(type->findData("key_release"));
    QVERIFY2(window.saveLocally(&error), qPrintable(error));
    QVERIFY(QFile::exists(path));
    QVERIFY(!window.findChild<QPushButton *>("playMacroButton")->isEnabled());
}

void GuiTests::dirtyCloseCanBeCancelled() {
    QTemporaryDir directory;
    const QString path = directory.filePath("workspace.json");
    MainWindow window(path);
    window.show();
    auto *dpi = window.findChild<QComboBox *>("dpi0");
    dpi->setCurrentIndex(dpi->findData(2400));
    QTimer::singleShot(0, &window, [] {
        auto *dialog = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        QVERIFY(dialog);
        dialog->button(QMessageBox::Cancel)->click();
    });
    QVERIFY(!window.close());
    QVERIFY(window.isVisible());
    QVERIFY(window.isDirty());
    QVERIFY(!QFile::exists(path));
    QString error;
    QVERIFY2(window.saveLocally(&error), qPrintable(error));
    QVERIFY(window.close());
}

void GuiTests::corruptOriginalRemainsProtected() {
    QTemporaryDir directory;
    const QString path = directory.filePath("workspace.json");
    const QByteArray original("{ corrupt local data that must survive }");
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(original), original.size());
    file.close();
    MainWindow window(path);
    QVERIFY(!window.findChild<QPushButton *>("saveButton")->isEnabled());
    QVERIFY(window.findChild<QLabel *>("workspaceStatus")->text().contains("Recovery required"));
    auto *dpi = window.findChild<QComboBox *>("dpi0");
    dpi->setCurrentIndex(dpi->findData(2400));
    QString error;
    QVERIFY(!window.saveLocally(&error));
    QVERIFY(error.contains("protected"));
    QVERIFY(!window.findChild<QPushButton *>("saveButton")->isEnabled());
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(file.readAll(), original);
}

void GuiTests::profileSelectionNeedsExplicitSave() {
    QTemporaryDir directory;
    const QString path = directory.filePath("workspace.json");
    MainWindow window(path);
    QString error;
    QVERIFY2(window.saveLocally(&error), qPrintable(error));
    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const auto savedBytes = file.readAll(); file.close();
    window.findChild<QComboBox *>("profileSelector")->setCurrentIndex(2);
    QVERIFY(window.isDirty());
    QVERIFY(window.findChild<QPushButton *>("saveButton")->isEnabled());
    QVERIFY(window.findChild<QLabel *>("workspaceStatus")->text().contains("Modified"));
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(file.readAll(), savedBytes); file.close();
    window.findChild<QPushButton *>("revertButton")->click();
    QVERIFY(!window.isDirty());
    QCOMPARE(window.workspace().currentProfile, 0);
    QCOMPARE(window.findChild<QComboBox *>("profileSelector")->currentIndex(), 0);
    window.findChild<QComboBox *>("profileSelector")->setCurrentIndex(2);
    QVERIFY2(window.saveLocally(&error), qPrintable(error));
    QVERIFY(!window.isDirty());
    MainWindow restored(path);
    QCOMPARE(restored.workspace().currentProfile, 2);
    QCOMPARE(restored.findChild<QComboBox *>("profileSelector")->currentIndex(), 2);
}

void GuiTests::minimumLayoutKeepsActionsReachable() {
    QTemporaryDir directory;
    MainWindow window(directory.filePath("workspace.json"));
    window.show();
    auto *navigation = window.findChild<QListWidget *>("navigation");
    const QString captures = qEnvironmentVariable("SWAPITECH_TEST_SCREENSHOT_DIR");
    if (!captures.isEmpty()) QVERIFY(QDir().mkpath(captures));
    for (const QSize size : {QSize(960, 680), QSize(1366, 900)}) {
        window.resize(size);
        for (int page = 0; page < navigation->count(); ++page) {
            navigation->setCurrentRow(page);
            QApplication::processEvents();
            QCOMPARE(window.size(), size);
            for (const char *name : {"profileSelector", "saveButton", "revertButton", "resetButton", "previewButton", "applyButton"}) {
                const auto *control = window.findChild<QWidget *>(name);
                QVERIFY(control);
                const QRect bounds(control->mapTo(&window, QPoint(0, 0)), control->size());
                QVERIFY2(window.rect().contains(bounds), name);
            }
            if (!captures.isEmpty()) QVERIFY(window.grab().save(QDir(captures).filePath(QString("gui-%1x%2-page%3.png").arg(size.width()).arg(size.height()).arg(page))));
        }
    }
    QVERIFY(!QFile::exists(directory.filePath("workspace.json")));
}

void GuiTests::firstSaveCreatesOnlyOnExplicitSave() {
    QTemporaryDir directory;
    const QString path = directory.filePath("nested/config/profiles.json");
    MainWindow window(path);
    QVERIFY(!QFileInfo::exists(directory.filePath("nested")));
    QVERIFY(!window.isDirty());
    QString error;
    QVERIFY2(window.saveLocally(&error), qPrintable(error));
    QVERIFY(QFileInfo::exists(path));
    QVERIFY(!window.isDirty());
}

QTEST_MAIN(GuiTests)
#include "test_gui.moc"
