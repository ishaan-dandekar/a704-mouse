#pragma once

#include "swapitech/model.h"
#include <QMainWindow>
#include <array>

class QButtonGroup;
class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QRadioButton;
class QSlider;
class QSpinBox;
class QStackedWidget;
class QTableWidget;

namespace swapitech {

class MainWindow final : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(const QString &profilePath, QWidget *parent = nullptr);
    bool isDirty() const;
    const Workspace &workspace() const { return m_workspace; }
    QString profilePath() const { return m_profilePath; }
    bool saveLocally(QString *error = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    Profile &profile();
    void buildUi();
    void loadProfile();
    void updateStatus();
    void changed();
    void setNotice(const QString &text, bool error = false);
    void previewDraft();
    void revertDraft();
    void resetDraft();
    void importWorkspace();
    void exportWorkspace();
    bool confirmUnsaved(const QString &action);
    void refreshDiagnostics();
    void loadMacros(int selected = -1);
    void loadMacroEditor();
    void addMacro();
    void removeMacro();
    void addMacroEvent();
    void removeMacroEvent();
    void updateMacroEvent(int row);
    void selectPage(int index);

    QString m_profilePath;
    QString m_saveBlockedReason;
    Workspace m_workspace;
    Workspace m_savedWorkspace;
    bool m_hasSavedFile = false;
    bool m_loading = false;
    QComboBox *m_profileSelector = nullptr;
    QListWidget *m_navigation = nullptr;
    QStackedWidget *m_pages = nullptr;
    QLabel *m_status = nullptr;
    QLabel *m_notice = nullptr;
    QPushButton *m_save = nullptr;
    QPushButton *m_revert = nullptr;
    std::array<QComboBox *, 4> m_dpi{};
    std::array<QCheckBox *, 4> m_enabled{};
    std::array<QRadioButton *, 4> m_active{};
    QComboBox *m_lighting = nullptr;
    std::array<QComboBox *, 7> m_buttons{};
    QSpinBox *m_fire = nullptr;
    QSlider *m_pointer = nullptr;
    QSlider *m_scroll = nullptr;
    QLabel *m_pointerValue = nullptr;
    QLabel *m_scrollValue = nullptr;
    QListWidget *m_macroList = nullptr;
    QLineEdit *m_macroName = nullptr;
    QSpinBox *m_macroRepeats = nullptr;
    QTableWidget *m_events = nullptr;
    QPushButton *m_addEvent = nullptr;
    QPushButton *m_removeEvent = nullptr;
    QPlainTextEdit *m_diagnostics = nullptr;
    QPlainTextEdit *m_preview = nullptr;
};

} // namespace swapitech
