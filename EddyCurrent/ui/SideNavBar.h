// SideNavBar.h
#ifndef SIDENAVBAR_H
#define SIDENAVBAR_H

#include <QSize>
#include <QWidget>

class QToolButton;

// Fixed-width vertical navigation bar shown on the left of the workspace.
// Emits signals for each button press; all visual state is managed internally.
class SideNavBar : public QWidget
{
    Q_OBJECT
public:
    explicit SideNavBar(QWidget *parent = nullptr);

    // Update the acquire button appearance to reflect acquisition state.
    void setRunningState(bool running);

    // Sync the checked state of panel nav buttons without emitting signals.
    void setActivePanel(int panelIndex); // 0=connection, 1=parameter, 2=feature-list, 3=dataload, -1=none
    void refreshTheme();

signals:
    void menuToggleClicked();
    void acquireClicked();
    void connectionClicked();
    void parameterClicked();
    void featureListClicked();
    void dataLoadClicked();
    void settingsClicked();

private:
    void buildUi();

    QToolButton *m_menuButton       = nullptr;
    QToolButton *m_acquireButton    = nullptr;
    QToolButton *m_connectionButton = nullptr;
    QToolButton *m_parameterButton  = nullptr;
    QToolButton *m_featureListButton = nullptr;
    QToolButton *m_dataLoadButton   = nullptr;
    QToolButton *m_settingsButton   = nullptr;
    bool m_running = false;
};

#endif // SIDENAVBAR_H
