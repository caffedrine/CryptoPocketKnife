#ifndef _CRYPTOPOCKETKNIFE_MAINWINDOW_H_
#define _CRYPTOPOCKETKNIFE_MAINWINDOW_H_

#include <QMainWindow>
#include <QWidgetAppElements/QAppMainWindowExtension.h>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow, protected QAppMainWindowExtension
{
Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    // The user quit while it started (no workspace could be opened, or loading the workspace was interrupted): it is
    // not set up and must not be shown
    bool IsStartupCancelled() const { return this->StartupCancelled; }

private:
    Ui::MainWindow *ui;
    bool StartupCancelled = false;
    bool StartupFailed = false;      // The startup batch failed critically: the window cannot be used

    void InitTabWidget();
    void InitWorkspace();

    // Saves the workspace. Not saved: goOnQuestion is asked (empty: the user is only told); true when saved or the user
    // goes on without it
    bool SaveMainWindow(const QString &goOnQuestion);
    // starting: restored by the startup batch, the user waits on it
    bool RestoreMainWindow(bool starting);
    void ShowCurrentWorkspace(bool starting);    // The tabs of the current workspace; one empty tab when it has none

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void on_action_NewTab_triggered();
    void on_action_Exit_triggered();
    void on_actionExit_NoSaveWs_triggered();
    void on_action_StickToTheTop_triggered();
    void on_action_Preferences_triggered();
    void on_action_Logs_triggered();
    void on_action_OnlineHelp_triggered();
    void on_action_OfflineHelp_triggered();
    void on_action_CheckForUpdates_triggered();
    void on_action_BugReport_triggered();
    void on_action_FeatureRequest_triggered();
    void on_action_License_triggered();
    void on_action_About_triggered();
};

#endif // _CRYPTOPOCKETKNIFE_MAINWINDOW_H_
