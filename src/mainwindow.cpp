#include "swapitech/mainwindow.h"
#include "swapitech/device.h"
#include "swapitech/protocol.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QDir>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSlider>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTableWidget>
#include <QVBoxLayout>

namespace swapitech {
namespace {
QLabel *label(const QString &text, const char *kind = "body") {
    auto *widget = new QLabel(text);
    widget->setTextFormat(Qt::PlainText);
    widget->setProperty("kind", kind);
    widget->setWordWrap(true);
    return widget;
}
QVBoxLayout *pageLayout(QStackedWidget *pages, const QString &title, const QString &description) {
    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 8, 12);
    layout->setSpacing(18);
    layout->addWidget(label(title, "title"));
    layout->addWidget(label(description, "muted"));
    scroll->setWidget(page);
    pages->addWidget(scroll);
    return layout;
}
QVBoxLayout *card(QVBoxLayout *parent, const QString &title) {
    auto *frame = new QFrame;
    frame->setObjectName("card");
    auto *layout = new QVBoxLayout(frame);
    layout->setContentsMargins(20, 18, 20, 18);
    layout->setSpacing(14);
    if (!title.isEmpty()) layout->addWidget(label(title, "section"));
    parent->addWidget(frame);
    return layout;
}
QPushButton *button(const QString &text, const char *name, QBoxLayout *layout) {
    auto *result = new QPushButton(text);
    result->setObjectName(name);
    result->setMinimumHeight(36);
    layout->addWidget(result);
    return result;
}
const QStringList eventTypes = {"delay", "key_press", "key_release", "mouse_press", "mouse_release", "move_x", "move_y"};
const QStringList eventLabels = {"Delay", "Key press", "Key release", "Mouse press", "Mouse release", "Move X", "Move Y"};
bool sameProfile(const Profile &a, const Profile &b) {
    if (a.id != b.id || a.name != b.name || a.dpi != b.dpi || a.enabled != b.enabled
        || a.activeStage != b.activeStage || a.lighting != b.lighting
        || a.fireIntervalMs != b.fireIntervalMs || a.pointerSpeed != b.pointerSpeed
        || a.scrollSpeed != b.scrollSpeed || a.buttons != b.buttons
        || a.macros.size() != b.macros.size()) return false;
    for (qsizetype i = 0; i < a.macros.size(); ++i) {
        const auto &x = a.macros[i]; const auto &y = b.macros[i];
        if (x.name != y.name || x.repeats != y.repeats || x.events.size() != y.events.size()) return false;
        for (qsizetype j = 0; j < x.events.size(); ++j) {
            const auto &left = x.events[j]; const auto &right = y.events[j];
            if (left.type != right.type || left.value != right.value || left.delayMs != right.delayMs) return false;
        }
    }
    return true;
}
void setEventRange(QSpinBox *value, const QString &type) {
    if (type == "delay") value->setRange(0, 0);
    else if (type.startsWith("key_")) value->setRange(4, 231);
    else if (type.startsWith("mouse_")) value->setRange(1, 5);
    else value->setRange(-32767, 32767);
}
}

MainWindow::MainWindow(const QString &profilePath, QWidget *parent)
    : QMainWindow(parent), m_profilePath(profilePath), m_workspace(defaultWorkspace()) {
    QString loadError;
    if (QFileInfo::exists(profilePath)) {
        Workspace loaded;
        if (loadWorkspace(profilePath, &loaded, &loadError)) {
            m_workspace = loaded;
            m_hasSavedFile = true;
        }
        else {
            m_saveBlockedReason = "The existing workspace could not be loaded and is protected from replacement. Export a recovery workspace to a different file, then recover the original file and restart the app.";
        }
    }
    m_savedWorkspace = m_workspace;
    buildUi();
    loadProfile();
    refreshDiagnostics();
    if (!loadError.isEmpty()) setNotice("Could not load the local workspace: " + loadError + ". Save is locked; export recovery drafts elsewhere. The original file is unchanged.", true);
    else setNotice("Edits stay in a local draft until you choose Save locally.");
}

Profile &MainWindow::profile() { return m_workspace.profiles[m_workspace.currentProfile]; }

bool MainWindow::isDirty() const {
    if (m_workspace.schemaVersion != m_savedWorkspace.schemaVersion
        || m_workspace.currentProfile != m_savedWorkspace.currentProfile
        || m_workspace.profiles.size() != m_savedWorkspace.profiles.size()) return true;
    for (qsizetype i = 0; i < m_workspace.profiles.size(); ++i)
        if (!sameProfile(m_workspace.profiles[i], m_savedWorkspace.profiles[i])) return true;
    return false;
}

void MainWindow::buildUi() {
    setWindowTitle("Swapitech Fighter[*] — Local configuration workspace");
    resize(1140, 820);
    setMinimumSize(960, 680);
    auto *central = new QWidget;
    setCentralWidget(central);
    auto *shell = new QHBoxLayout(central);
    shell->setContentsMargins(0, 0, 0, 0);
    shell->setSpacing(0);
    auto *sidebar = new QFrame;
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(210);
    auto *side = new QVBoxLayout(sidebar);
    side->setContentsMargins(20, 28, 16, 24);
    side->setSpacing(12);
    side->addWidget(label("SWAPITECH", "brand"));
    side->addWidget(label("Fighter  /  ST-MWG-01", "muted"));
    side->addSpacing(18);
    m_navigation = new QListWidget;
    m_navigation->setObjectName("navigation");
    m_navigation->addItems({"DPI & performance", "Lighting", "Buttons", "Macros", "Host preferences", "Diagnostics"});
    m_navigation->setSpacing(5);
    side->addWidget(m_navigation);
    side->addWidget(label("LOCAL WORKSPACE", "eyebrow"));
    side->addWidget(label("Hardware writes are unavailable in this version", "muted"));
    shell->addWidget(sidebar);
    auto *body = new QVBoxLayout;
    body->setContentsMargins(28, 24, 28, 20);
    body->setSpacing(18);
    auto *top = new QHBoxLayout;
    auto *profileBox = new QVBoxLayout;
    profileBox->setSpacing(6);
    profileBox->addWidget(label("LOCAL PROFILE", "eyebrow"));
    m_profileSelector = new QComboBox;
    m_profileSelector->setObjectName("profileSelector");
    m_profileSelector->setMinimumWidth(230);
    profileBox->addWidget(m_profileSelector);
    top->addLayout(profileBox);
    top->addStretch();
    auto *import = button("Import…", "importButton", top);
    auto *exportButton = button("Export…", "exportButton", top);
    body->addLayout(top);
    m_status = label({}, "muted");
    m_status->setObjectName("workspaceStatus");
    body->addWidget(m_status);
    m_pages = new QStackedWidget;
    body->addWidget(m_pages, 1);
    shell->addLayout(body, 1);

    auto *dpiPage = pageLayout(m_pages, "DPI & performance", "Plan four discrete DPI stages. These values are local profile drafts, not a reading of the mouse's current settings.");
    auto *stages = card(dpiPage, "DPI stages");
    auto *group = new QButtonGroup(this);
    for (int i = 0; i < 4; ++i) {
        auto *row = new QHBoxLayout;
        m_enabled[i] = new QCheckBox(QString("Stage %1").arg(i + 1));
        m_enabled[i]->setObjectName(QString("enabled%1").arg(i));
        m_enabled[i]->setMinimumWidth(100);
        row->addWidget(m_enabled[i]);
        m_dpi[i] = new QComboBox;
        m_dpi[i]->setObjectName(QString("dpi%1").arg(i));
        for (int value : dpiChoices()) m_dpi[i]->addItem(QString::number(value) + " DPI", value);
        row->addWidget(m_dpi[i], 1);
        row->addSpacing(22);
        m_active[i] = new QRadioButton("Current stage");
        m_active[i]->setObjectName(QString("active%1").arg(i));
        group->addButton(m_active[i], i);
        row->addWidget(m_active[i]);
        stages->addLayout(row);
        connect(m_dpi[i], &QComboBox::currentIndexChanged, this, [this, i] {
            if (m_loading) return;
            profile().dpi[i] = m_dpi[i]->currentData().toInt(); changed();
        });
        connect(m_enabled[i], &QCheckBox::toggled, this, [this, i](bool checked) {
            if (m_loading) return;
            int count = 0;
            for (bool enabled : profile().enabled) count += enabled;
            if (!checked && count == 1) {
                QSignalBlocker block(m_enabled[i]); m_enabled[i]->setChecked(true);
                setNotice("Keep at least one DPI stage enabled.", true); return;
            }
            profile().enabled[i] = checked;
            if (!checked && profile().activeStage == i) {
                for (int next = 0; next < 4; ++next) if (profile().enabled[next]) { profile().activeStage = next; break; }
            }
            changed(); loadProfile();
        });
        connect(m_active[i], &QRadioButton::toggled, this, [this, i](bool checked) {
            if (!m_loading && checked) { profile().activeStage = i; changed(); }
        });
    }
    stages->addWidget(label("200–8800 DPI · 19 choices · at least one stage enabled", "muted"));
    auto *fire = card(dpiPage, "Fire interval draft");
    auto *fireRow = new QHBoxLayout;
    fireRow->addWidget(label("Requested interval"));
    fireRow->addStretch();
    m_fire = new QSpinBox;
    m_fire->setObjectName("fireInterval"); m_fire->setRange(8, 300); m_fire->setSuffix(" ms");
    fireRow->addWidget(m_fire); fire->addLayout(fireRow);
    fire->addWidget(label("The vendor encoding is known; actual firmware timing is unverified. Fire is not executed here.", "muted"));
    connect(m_fire, &QSpinBox::valueChanged, this, [this](int value) { if (!m_loading) { profile().fireIntervalMs = value; changed(); } });
    dpiPage->addStretch();

    auto *lightPage = pageLayout(m_pages, "Lighting", "Choose a documented mode for your local profile. No light changes are sent to the mouse.");
    auto *lightCard = card(lightPage, "Backlight mode");
    m_lighting = new QComboBox;
    m_lighting->setObjectName("lightingMode");
    const QStringList lightIds = {"slow", "fast", "static", "off"};
    const QStringList lightNames = {"Slow breathing", "Fast breathing", "Static", "Off"};
    for (int i = 0; i < lightIds.size(); ++i) m_lighting->addItem(lightNames[i], lightIds[i]);
    lightCard->addWidget(m_lighting);
    lightCard->addWidget(label("These four modes are documented. Custom RGB colors and brightness controls have not been established for this mouse.", "muted"));
    connect(m_lighting, &QComboBox::currentIndexChanged, this, [this] { if (!m_loading) { profile().lighting = m_lighting->currentData().toString(); changed(); } });
    lightPage->addStretch();

    auto *buttonsPage = pageLayout(m_pages, "Buttons", "Draft semantic assignments for seven controls. Physical button IDs and a safe recovery path still require validation before any mapping can be written.");
    auto *buttonsCard = card(buttonsPage, "Button assignments");
    const QStringList names = {"Left button", "Right button", "Wheel click", "Side forward", "Side back", "DPI + button", "DPI − button"};
    auto *buttonForm = new QFormLayout;
    buttonForm->setSpacing(14);
    for (int i = 0; i < 7; ++i) {
        m_buttons[i] = new QComboBox;
        m_buttons[i]->setObjectName(QString("button%1").arg(i));
        for (const auto &action : buttonActions()) m_buttons[i]->addItem(actionLabel(action), action);
        buttonForm->addRow(names[i], m_buttons[i]);
        connect(m_buttons[i], &QComboBox::currentIndexChanged, this, [this, i] { if (!m_loading && i != 0) { profile().buttons[i] = m_buttons[i]->currentData().toString(); changed(); } });
    }
    m_buttons[0]->setEnabled(false);
    m_buttons[0]->setToolTip("Physical Left Click is protected in every local profile and import.");
    buttonsCard->addLayout(buttonForm);
    buttonsCard->addWidget(label("Left Click is protected. Macro assignment links and playback are unavailable; macro entries are local authoring drafts only.", "muted"));
    buttonsPage->addStretch();

    auto *macroPage = pageLayout(m_pages, "Macros", "Author bounded event sequences manually and save them locally. Global keyboard recording and macro playback are unavailable in this version.");
    auto *macroCard = card(macroPage, {});
    auto *macroColumns = new QHBoxLayout;
    auto *macroLeft = new QVBoxLayout;
    m_macroList = new QListWidget;
    m_macroList->setObjectName("macroList"); m_macroList->setFixedWidth(170); m_macroList->setMinimumHeight(180);
    auto *macroButtons = new QHBoxLayout;
    auto *newMacro = button("New", "addMacroButton", macroButtons);
    auto *deleteMacro = button("Delete", "removeMacroButton", macroButtons);
    macroLeft->addLayout(macroButtons);
    macroLeft->addWidget(m_macroList);
    macroColumns->addLayout(macroLeft);
    auto *macroRight = new QVBoxLayout;
    auto *macroForm = new QFormLayout;
    m_macroName = new QLineEdit; m_macroName->setObjectName("macroName"); m_macroName->setMaxLength(64);
    m_macroRepeats = new QSpinBox; m_macroRepeats->setObjectName("macroRepeats"); m_macroRepeats->setRange(1, 100);
    macroForm->addRow("Name", m_macroName); macroForm->addRow("Repeats", m_macroRepeats);
    macroRight->addLayout(macroForm);
    m_events = new QTableWidget(0, 3);
    m_events->setObjectName("macroEvents"); m_events->setHorizontalHeaderLabels({"Event", "Value", "Delay after (ms)"});
    m_events->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_events->verticalHeader()->setVisible(false); m_events->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_events->setMinimumHeight(215); macroRight->addWidget(m_events);
    auto *eventsButtons = new QHBoxLayout;
    m_addEvent = button("Add event", "addEventButton", eventsButtons);
    m_removeEvent = button("Remove event", "removeEventButton", eventsButtons);
    auto *play = button("Playback unavailable", "playMacroButton", eventsButtons); play->setEnabled(false);
    macroRight->addLayout(eventsButtons); macroColumns->addLayout(macroRight, 1); macroCard->addLayout(macroColumns);
    macroCard->addWidget(label("Up to 32 macros, 512 events each, 100 repeats. Keys use numeric HID usages 4–231; mouse buttons use 1–5. Every press needs a matching release. Save and preview validate the complete draft.", "muted"));
    connect(newMacro, &QPushButton::clicked, this, &MainWindow::addMacro);
    connect(deleteMacro, &QPushButton::clicked, this, &MainWindow::removeMacro);
    connect(m_addEvent, &QPushButton::clicked, this, &MainWindow::addMacroEvent);
    connect(m_removeEvent, &QPushButton::clicked, this, &MainWindow::removeMacroEvent);
    connect(m_macroList, &QListWidget::currentRowChanged, this, [this] { if (!m_loading) loadMacroEditor(); });
    connect(m_macroName, &QLineEdit::textEdited, this, [this](const QString &name) {
        const int index = m_macroList->currentRow();
        if (m_loading || index < 0) return;
        profile().macros[index].name = name;
        m_macroList->item(index)->setText(name.isEmpty() ? "Unnamed macro" : name); changed();
    });
    connect(m_macroRepeats, &QSpinBox::valueChanged, this, [this](int repeats) { const int index = m_macroList->currentRow(); if (!m_loading && index >= 0) { profile().macros[index].repeats = repeats; changed(); } });
    macroPage->addStretch();

    auto *hostPage = pageLayout(m_pages, "Host preferences", "Store pointer and scrolling intentions with a profile. No desktop settings are changed, and these values are not automatically equivalent to Linux input settings.");
    auto *hostCard = card(hostPage, "Local preference drafts");
    auto addSlider = [hostCard](const QString &title, const char *name, QSlider **slider, QLabel **value) {
        auto *row = new QHBoxLayout;
        auto *titleLabel = label(title); titleLabel->setMinimumWidth(140); row->addWidget(titleLabel);
        *slider = new QSlider(Qt::Horizontal); (*slider)->setRange(1, 10); (*slider)->setObjectName(name); row->addWidget(*slider, 1);
        *value = label({}); (*value)->setFixedWidth(30); row->addWidget(*value); hostCard->addLayout(row);
    };
    addSlider("Pointer speed", "pointerSpeed", &m_pointer, &m_pointerValue);
    addSlider("Scroll speed", "scrollSpeed", &m_scroll, &m_scrollValue);
    hostCard->addWidget(label("Ubuntu session integration is pending. Saving these draft values only updates your local workspace.", "muted"));
    connect(m_pointer, &QSlider::valueChanged, this, [this](int value) { m_pointerValue->setText(QString::number(value)); if (!m_loading) { profile().pointerSpeed = value; changed(); } });
    connect(m_scroll, &QSlider::valueChanged, this, [this](int value) { m_scrollValue->setText(QString::number(value)); if (!m_loading) { profile().scrollSpeed = value; changed(); } });
    hostPage->addStretch();

    auto *diagnosticPage = pageLayout(m_pages, "Diagnostics & preview", "Device discovery reads cached metadata for the exact 30fa:1701 mouse only. Protocol previews are offline constructions and never send packets.");
    auto *diagnosticCard = card(diagnosticPage, "Mouse metadata");
    m_diagnostics = new QPlainTextEdit; m_diagnostics->setObjectName("deviceDiagnostics"); m_diagnostics->setReadOnly(true); m_diagnostics->setMaximumHeight(155);
    diagnosticCard->addWidget(m_diagnostics);
    auto *refreshRow = new QHBoxLayout; refreshRow->addStretch();
    auto *refresh = button("Refresh metadata", "refreshDeviceButton", refreshRow); diagnosticCard->addLayout(refreshRow);
    connect(refresh, &QPushButton::clicked, this, &MainWindow::refreshDiagnostics);
    auto *previewCard = card(diagnosticPage, "Offline packet preview");
    m_preview = new QPlainTextEdit; m_preview->setObjectName("protocolPreview"); m_preview->setReadOnly(true); m_preview->setMinimumHeight(200);
    m_preview->setPlainText("Choose Preview draft to inspect the current profile.\nNo packets have been sent. Current device settings are unknown."); previewCard->addWidget(m_preview);

    m_notice = label({}); m_notice->setObjectName("notice"); m_notice->setMinimumHeight(38); body->addWidget(m_notice);
    auto *footer = new QHBoxLayout;
    m_save = button("Save locally", "saveButton", footer); m_save->setProperty("primary", true);
    m_revert = button("Revert draft", "revertButton", footer); m_revert->setToolTip("Restore this profile to its last locally saved state.");
    auto *reset = button("Reset local profile", "resetButton", footer);
    footer->addStretch();
    auto *preview = button("Preview draft", "previewButton", footer);
    auto *apply = button("Apply to mouse", "applyButton", footer); apply->setEnabled(false); apply->setToolTip("Hardware writes are unavailable in this version");
    body->addLayout(footer);
    body->addWidget(label("Hardware writes are unavailable in this version. Local saves do not change the mouse.", "muted"));
    connect(m_navigation, &QListWidget::currentRowChanged, this, &MainWindow::selectPage);
    connect(m_profileSelector, &QComboBox::currentIndexChanged, this, [this](int index) {
        if (!m_loading && index >= 0 && index < m_workspace.profiles.size()) {
            m_workspace.currentProfile = index; loadProfile();
            setNotice(index != m_savedWorkspace.currentProfile
                ? "Profile selection is an unsaved local change. Each profile keeps its draft; choose Save locally to keep this selection."
                : "Profile switched. Each profile keeps its unsaved draft.");
        }
    });
    connect(m_save, &QPushButton::clicked, this, [this] { QString error; if (!saveLocally(&error)) { setNotice(error, true); QMessageBox::warning(this, "Could not save locally", error); } });
    connect(m_revert, &QPushButton::clicked, this, &MainWindow::revertDraft);
    connect(reset, &QPushButton::clicked, this, &MainWindow::resetDraft);
    connect(preview, &QPushButton::clicked, this, &MainWindow::previewDraft);
    connect(import, &QPushButton::clicked, this, &MainWindow::importWorkspace);
    connect(exportButton, &QPushButton::clicked, this, &MainWindow::exportWorkspace);
    m_navigation->setCurrentRow(0);
    setStyleSheet(R"(
        QWidget { background: #171b20; color: #e6ebef; font-family: 'Noto Sans', 'DejaVu Sans', sans-serif; font-size: 13px; }
        #sidebar { background: #111519; border-right: 1px solid #2b343d; }
        #sidebar QLabel, #sidebar QListWidget { background: transparent; }
        QLabel[kind="brand"] { color: #5ad5c5; font-size: 20px; font-weight: 700; letter-spacing: 2px; }
        QLabel[kind="title"] { font-size: 27px; font-weight: 600; }
        QLabel[kind="section"] { font-size: 15px; font-weight: 600; }
        QLabel[kind="muted"] { color: #a8b4be; }
        QLabel[kind="eyebrow"] { color: #8d9ba6; font-size: 11px; font-weight: 600; letter-spacing: 1px; }
        #card { background: #20272e; border: 1px solid #323d47; border-radius: 10px; }
        #card QLabel { background: transparent; }
        QScrollArea, QScrollArea > QWidget > QWidget { background: #171b20; }
        QListWidget { border: 0; outline: 0; background: #20272e; border-radius: 6px; }
        QListWidget::item { padding: 12px 8px; border-radius: 6px; }
        QListWidget::item:selected { background: #21453f; color: #86efdf; }
        QPushButton { background: #2b343d; border: 1px solid #44515c; border-radius: 6px; padding: 7px 12px; }
        QPushButton:hover { background: #35434c; border-color: #638177; }
        QPushButton:pressed { background: #1b4941; }
        QPushButton[primary="true"] { color: #09251f; background: #5ad5c5; border-color: #5ad5c5; font-weight: 600; }
        QPushButton:disabled { color: #78848d; background: #242b31; border-color: #343e47; }
        QComboBox, QSpinBox, QLineEdit { background: #151b20; border: 1px solid #46535e; border-radius: 5px; padding: 8px; min-height: 18px; }
        QComboBox:focus, QSpinBox:focus, QLineEdit:focus { border-color: #5ad5c5; }
        QComboBox:disabled { color: #b3c1c9; background: #293238; }
        QComboBox QAbstractItemView { background: #20272e; selection-background-color: #28564d; }
        QPlainTextEdit { background: #141a1f; border: 1px solid #37434d; border-radius: 5px; padding: 8px; font-family: 'DejaVu Sans Mono', monospace; font-size: 12px; }
        QTableWidget { background: #171e24; border: 1px solid #37434d; gridline-color: #37434d; }
        QHeaderView::section { background: #29333b; color: #becbd3; border: 0; padding: 8px; }
        QCheckBox, QRadioButton { spacing: 9px; background: transparent; }
        QCheckBox::indicator, QRadioButton::indicator { width: 17px; height: 17px; }
        QCheckBox::indicator:checked, QRadioButton::indicator:checked { background: #5ad5c5; border: 2px solid #417e72; border-radius: 4px; }
        QCheckBox::indicator:unchecked, QRadioButton::indicator:unchecked { background: #151b20; border: 1px solid #71828c; border-radius: 4px; }
        QRadioButton::indicator:unchecked { border-radius: 9px; }
        QRadioButton::indicator:checked { border-radius: 9px; border: 4px solid #245b50; background: #7be7d6; }
        QSlider::groove:horizontal { height: 5px; background: #44525d; border-radius: 2px; }
        QSlider::handle:horizontal { width: 17px; background: #5ad5c5; margin: -6px 0; border-radius: 8px; }
        QScrollBar:vertical { background: #171b20; width: 10px; }
        QScrollBar::handle:vertical { background: #41515b; border-radius: 5px; min-height: 24px; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
        QToolTip { background: #2c383f; color: #e6ebef; border: 1px solid #5b716f; padding: 5px; }
    )");
}

void MainWindow::loadProfile() {
    m_loading = true;
    m_profileSelector->clear();
    for (const auto &item : m_workspace.profiles) m_profileSelector->addItem(item.name);
    m_profileSelector->setCurrentIndex(m_workspace.currentProfile);
    const auto &p = profile();
    for (int i = 0; i < 4; ++i) {
        m_dpi[i]->setCurrentIndex(m_dpi[i]->findData(p.dpi[i]));
        m_enabled[i]->setChecked(p.enabled[i]); m_active[i]->setEnabled(p.enabled[i]);
        m_active[i]->setChecked(p.activeStage == i);
    }
    m_lighting->setCurrentIndex(m_lighting->findData(p.lighting));
    for (int i = 0; i < 7; ++i) m_buttons[i]->setCurrentIndex(m_buttons[i]->findData(p.buttons[i]));
    m_fire->setValue(p.fireIntervalMs); m_pointer->setValue(p.pointerSpeed); m_scroll->setValue(p.scrollSpeed);
    m_pointerValue->setText(QString::number(p.pointerSpeed)); m_scrollValue->setText(QString::number(p.scrollSpeed));
    m_loading = false;
    loadMacros(); updateStatus();
    m_preview->setPlainText("No preview for this draft. Choose Preview draft to generate one.\nNo packets have been sent. Current device settings are unknown.");
}

void MainWindow::changed() {
    updateStatus();
    m_preview->setPlainText("The draft changed. Choose Preview draft to generate a fresh offline preview.\nNo packets have been sent. Current device settings are unknown.");
    setNotice("Unsaved local draft. The mouse has not been changed.");
}
void MainWindow::setNotice(const QString &text, bool error) {
    m_notice->setText(text);
    m_notice->setStyleSheet(error ? "color: #ffb5a9;" : "color: #abc4bf;");
}
void MainWindow::updateStatus() {
    const QString local = !m_saveBlockedReason.isEmpty() ? "Recovery required · original file protected"
        : isDirty() ? "Modified local draft" : (m_hasSavedFile ? "Saved locally" : "Local draft · not saved yet");
    m_status->setText(local + "   •   Current device settings: unknown");
    m_save->setEnabled(m_saveBlockedReason.isEmpty() && (isDirty() || !m_hasSavedFile));
    m_save->setToolTip(m_saveBlockedReason);
    m_revert->setEnabled(m_workspace.currentProfile != m_savedWorkspace.currentProfile
        || !sameProfile(profile(), m_savedWorkspace.profiles[m_workspace.currentProfile]));
    setWindowModified(isDirty());
}

bool MainWindow::saveLocally(QString *error) {
    if (!m_saveBlockedReason.isEmpty()) {
        if (error) *error = m_saveBlockedReason;
        setNotice(m_saveBlockedReason, true);
        return false;
    }
    QString issue = validateWorkspace(m_workspace);
    if (issue.isEmpty()) {
        const QFileInfo target(m_profilePath);
        if (!QDir().mkpath(target.absolutePath()))
            issue = "Could not create the local workspace directory: " + target.absolutePath();
    }
    if (issue.isEmpty() && !saveWorkspace(m_profilePath, m_workspace, &issue)) {
        if (issue.isEmpty()) issue = "The workspace could not be written.";
    }
    if (!issue.isEmpty()) { if (error) *error = issue; return false; }
    m_savedWorkspace = m_workspace; m_hasSavedFile = true; updateStatus();
    setNotice("Workspace saved locally. The mouse has not been changed.");
    if (error) error->clear();
    return true;
}
void MainWindow::selectPage(int index) { if (index >= 0) m_pages->setCurrentIndex(index); }
void MainWindow::previewDraft() {
    const QString issue = validateProfile(profile());
    m_navigation->setCurrentRow(5);
    if (!issue.isEmpty()) { m_preview->setPlainText("Preview unavailable: " + issue + "\nNo packets were sent."); setNotice(issue, true); return; }
    m_preview->setPlainText(previewText(previewProfile(profile())));
    setNotice("Offline preview generated from this draft. No packets were sent.");
}
void MainWindow::refreshDiagnostics() {
    m_diagnostics->setPlainText(deviceSummary(discoverMouse()) + "\n\nCurrent device settings: unknown. Metadata discovery does not read settings or grant write capability.\nLocal workspace: " + m_profilePath);
}
void MainWindow::revertDraft() {
    m_workspace = m_savedWorkspace;
    loadProfile(); setNotice("This profile's draft was reverted to its last local baseline. The mouse has not been changed.");
}
void MainWindow::resetDraft() {
    auto result = QMessageBox::question(this, "Reset local profile", "Replace this profile's draft with illustrative local defaults? Other profiles and the mouse are unchanged. Choose Save locally to keep the reset.");
    if (result != QMessageBox::Yes) return;
    const int current = m_workspace.currentProfile;
    const auto defaults = defaultWorkspace();
    m_workspace.profiles[current] = defaults.profiles[current];
    loadProfile(); changed();
}
bool MainWindow::confirmUnsaved(const QString &action) {
    if (!isDirty()) return true;
    QMessageBox dialog(QMessageBox::Warning, "Unsaved local drafts",
        m_saveBlockedReason.isEmpty() ? "Save your local drafts before " + action + "?"
            : "Local saving is locked to protect the unreadable original file. Cancel and export recovery drafts elsewhere, or discard these drafts before " + action + ".",
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, this);
    dialog.setDefaultButton(QMessageBox::Cancel);
    if (!m_saveBlockedReason.isEmpty()) dialog.button(QMessageBox::Save)->setEnabled(false);
    const auto response = dialog.exec();
    if (response == QMessageBox::Cancel) return false;
    if (response == QMessageBox::Discard) return true;
    QString error;
    if (saveLocally(&error)) return true;
    setNotice(error, true); QMessageBox::warning(this, "Could not save locally", error); return false;
}
void MainWindow::importWorkspace() {
    const QString path = QFileDialog::getOpenFileName(this, "Import native workspace", {}, "Swapitech workspace (*.json)");
    if (path.isEmpty()) return;
    Workspace imported; QString error;
    if (!loadWorkspace(path, &imported, &error)) { setNotice(error, true); QMessageBox::warning(this, "Import rejected", error); return; }
    if (!confirmUnsaved("replacing them with an imported workspace")) return;
    m_workspace = imported; loadProfile();
    setNotice("Validated workspace imported as a local draft. Choose Save locally to keep it. The mouse has not been changed.");
}
void MainWindow::exportWorkspace() {
    const QString issue = validateWorkspace(m_workspace);
    if (!issue.isEmpty()) { setNotice(issue, true); QMessageBox::warning(this, "Export rejected", issue); return; }
    const QString path = QFileDialog::getSaveFileName(this, "Export native workspace", "swapitech-workspace.json", "Swapitech workspace (*.json)");
    if (path.isEmpty()) return;
    const QFileInfo destination(path), mainFile(m_profilePath);
    if (QDir::cleanPath(destination.absoluteFilePath()) == QDir::cleanPath(mainFile.absoluteFilePath())
        || (!destination.canonicalFilePath().isEmpty() && destination.canonicalFilePath() == mainFile.canonicalFilePath())) {
        setNotice("Choose a different export destination, or use Save locally for the main workspace.", true);
        return;
    }
    QString error;
    if (!saveWorkspace(path, m_workspace, &error)) { setNotice(error, true); QMessageBox::warning(this, "Could not export", error); return; }
    setNotice("Native workspace exported. This does not save drafts to your main workspace or change the mouse.");
}
void MainWindow::closeEvent(QCloseEvent *event) { if (confirmUnsaved("closing")) event->accept(); else event->ignore(); }

void MainWindow::loadMacros(int selected) {
    m_loading = true; m_macroList->clear();
    for (const auto &macro : profile().macros) m_macroList->addItem(macro.name);
    if (!profile().macros.isEmpty()) m_macroList->setCurrentRow(selected >= 0 ? qMin(selected, int(profile().macros.size()) - 1) : 0);
    m_loading = false; loadMacroEditor();
}
void MainWindow::loadMacroEditor() {
    m_loading = true;
    const int index = m_macroList->currentRow();
    const bool available = index >= 0 && index < profile().macros.size();
    m_macroName->setEnabled(available); m_macroRepeats->setEnabled(available); m_events->setEnabled(available); m_addEvent->setEnabled(available); m_removeEvent->setEnabled(available);
    m_events->setRowCount(0);
    if (!available) { m_macroName->clear(); m_macroRepeats->setValue(1); m_loading = false; return; }
    const auto &macro = profile().macros[index];
    m_macroName->setText(macro.name); m_macroRepeats->setValue(macro.repeats);
    m_events->setRowCount(macro.events.size());
    for (int row = 0; row < macro.events.size(); ++row) {
        const auto &event = macro.events[row];
        auto *type = new QComboBox;
        type->setObjectName(QString("eventType%1").arg(row));
        for (int i = 0; i < eventTypes.size(); ++i) type->addItem(eventLabels[i], eventTypes[i]);
        type->setCurrentIndex(type->findData(event.type));
        auto *value = new QSpinBox; value->setObjectName(QString("eventValue%1").arg(row)); setEventRange(value, event.type); value->setValue(event.value);
        auto *delay = new QSpinBox; delay->setObjectName(QString("eventDelay%1").arg(row)); delay->setRange(0, 60000); delay->setValue(event.delayMs);
        m_events->setCellWidget(row, 0, type); m_events->setCellWidget(row, 1, value); m_events->setCellWidget(row, 2, delay); m_events->setRowHeight(row, 45);
        connect(type, &QComboBox::currentIndexChanged, this, [this, row, value, type] { if (m_loading) return; { QSignalBlocker block(value); setEventRange(value, type->currentData().toString()); if (type->currentData().toString().startsWith("move_") && value->value() == 0) value->setValue(1); } updateMacroEvent(row); });
        connect(value, &QSpinBox::valueChanged, this, [this, row] { updateMacroEvent(row); });
        connect(delay, &QSpinBox::valueChanged, this, [this, row] { updateMacroEvent(row); });
    }
    m_loading = false;
}
void MainWindow::updateMacroEvent(int row) {
    const int index = m_macroList->currentRow();
    if (m_loading || index < 0 || row < 0 || row >= profile().macros[index].events.size()) return;
    auto *type = qobject_cast<QComboBox *>(m_events->cellWidget(row, 0));
    auto *value = qobject_cast<QSpinBox *>(m_events->cellWidget(row, 1));
    auto *delay = qobject_cast<QSpinBox *>(m_events->cellWidget(row, 2));
    profile().macros[index].events[row] = {type->currentData().toString(), value->value(), delay->value()}; changed();
}
void MainWindow::addMacro() {
    if (profile().macros.size() >= 32) { setNotice("This profile already has the maximum 32 macros.", true); return; }
    QString name; int suffix = 1;
    do { name = QString("Macro %1").arg(suffix++); } while ([&] { for (const auto &macro : profile().macros) if (macro.name.compare(name, Qt::CaseInsensitive) == 0) return true; return false; }());
    profile().macros.push_back(Macro{name, 1, {{"delay", 0, 15}}});
    loadMacros(profile().macros.size() - 1); changed();
}
void MainWindow::removeMacro() {
    const int index = m_macroList->currentRow(); if (index < 0) return;
    profile().macros.removeAt(index); loadMacros(index); changed();
}
void MainWindow::addMacroEvent() {
    const int index = m_macroList->currentRow(); if (index < 0) return;
    if (profile().macros[index].events.size() >= 512) { setNotice("A macro can contain at most 512 events.", true); return; }
    profile().macros[index].events.push_back({"delay", 0, 15}); loadMacroEditor(); changed();
}
void MainWindow::removeMacroEvent() {
    const int index = m_macroList->currentRow(); const int row = m_events->currentRow();
    if (index < 0 || row < 0) return;
    profile().macros[index].events.removeAt(row); loadMacroEditor(); changed();
}
} // namespace swapitech
