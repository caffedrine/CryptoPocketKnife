#include <QCloseEvent>
#include <QJsonObject>

#include <QWidgets/QWidgetsUtils.h>
#include <QWidgetsThemes/ThemesManager.h>
#include <QWidgetAppElements/QBaseAppSettings.h>
#include <QWorkspace/QWorkspacesManager.h>
#include <QLicense/QLicenseManager.h>
#include <QLicenseWidget/QLicenseDialog.h>

#include "MainWindow.h"
#include "ui_MainWindow.h"
#include "MainWidget.h"
#include "UserSettings.h"

MainWindow::MainWindow(QWidget *parent): QMainWindow(parent), QAppMainWindowExtension(this), ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // Initialize user settings
    UserSettings::Init();

    // Init needed modules - needed before the UI as the theme is loaded before
    this->InitUiLogger();
    Base::ThemesManager::Init(this);
    this->StartBgUpdateChecker();

    // Workspaces are on by default: the tabs come back with the tools and what the user entered in them
    Base::QBaseAppSettingsDefault defaultBaseSettings;
    defaultBaseSettings.EnableWorkspaces = true;
    defaultBaseSettings.IsWorkspaceSaveEnabled = true;
    defaultBaseSettings.IsWorkspaceRestoreEnabled = true;

    // Load the default base application settings (logs settings, settings location, etc)
    Base::QBaseAppSettings::InitBaseSettings(defaultBaseSettings);

    // The workspace of the last run is open in another window, and the user quit instead of picking another one
    if( Base::QBaseAppSettings::WorkspacesEnabled->GetVal().toBool() && !Base::QWorkspacesManager::Inst()->HasCurrentWorkspace() )
    {
        this->StartupCancelled = true;
        return;
    }

    // Initialize tab widget
    this->InitTabWidget();

    // Initialize workspaces
    this->InitWorkspace();

    // The user cancelled the startup batch, or the workspace cannot be read: the window is not shown, and not saved
    if( this->LoadingInterrupted || this->StartupFailed )
    {
        this->StartupCancelled = true;
        return;
    }

    // Add a debugging test button
#ifdef QT_DEBUG
    QMenu *debugMenu = GetDefaultDebugMenuTools(this);
    this->ui->menubar->addMenu( debugMenu );
    debugMenu->addSeparator();

    // App specific action 1
    QAction *newAction = new QAction("Dummy button", debugMenu);
    QObject::connect(newAction, &QAction::triggered, [](){
        qDebug() << "Nothing happened...";
    });
    debugMenu->addAction(newAction);
#endif
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::InitTabWidget()
{
    // Init tab widget options
    this->ui->tabWidget->RemoveAllTabs();
    this->ui->tabWidget->SetEnableAddNewButton(true);
    this->ui->tabWidget->setTabsClosable(true);
    this->ui->tabWidget->SetPreventLastTabClosure(true);
    this->ui->tabWidget->setMovable(true);
    this->ui->tabWidget->SetEnableTabsRename(true);
    this->ui->tabWidget->SetEnableDetachableTabs(true);
    // add one extra border for the top widget to
    this->ui->tabWidget->SetTabBarCustomCss(QStringLiteral("QTabBar::tab { margin-top: 1px; }"));

    // Right-click menu of the tabs: the default options for closing the tabs (right, left, this, etc)
    QTabCtxMenuCustom *contextMenu = this->ui->tabWidget->GetDefaultTabsManagementContextMenu();
    this->ui->tabWidget->RegisterCustomContextMenuFunc([=](QContextMenuEvent *event, QTabWidgetExtended *, int tabIndex) -> void
    {
        // Notify custom menu about current tab
        contextMenu->tabIdx = tabIndex;
        // Execute the custom context menu
        (void) contextMenu->exec(event->globalPos());
    });

    // The one place that knows how to construct a page of a given type
    this->ui->tabWidget->RegisterTabFactory([=](const QString &) -> QPair<QWidget*, QVariant>
    {
        // The tools of one tab. The tab widget owns it
        MainWidget *mainWidget = new MainWidget(this->ui->statusBar, this);
        mainWidget->setWindowFlags(Qt::Widget);

        return {mainWidget, QVariantMap()};
    });
}

void MainWindow::InitWorkspace()
{
    this->ShowCurrentWorkspace(true);

    // Add workspaces toolbar item and handling for workspace changes
    this->InitWorkspacesMenu(this->ui->menubar, 2, [this](QString)-> bool
    // Workspace about to change callback
    {
        bool confirmSave;
        if ( !Base::Utils::Widgets::ShowConfirmationDialog("Save current workspace?", "Do you want to save the current workspace before switching?", QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel, QMessageBox::Yes, &confirmSave, this) )
        {
            // action aborted/window closed
            return false;
        }
        // Accepted workspace change. Check if current ws shall be saved
        // Not saved: switching anyway is the user's call, what the window shows would be lost
        if (confirmSave)
            return this->SaveMainWindow("Switch the workspace anyway?");
        return true;
    },
    // Workspace changed callback
    [this](QString)
    {
        this->ShowCurrentWorkspace(false);
    },
    // Workspace save triggered callback
    [this](void) -> void
    {
        (void) this->SaveMainWindow(QString());
    });
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (!this->WorkspaceSaved && !this->ExitWithoutWsSave)
    {
        // Not saved: the window stays open unless the user lets its tabs go
        if (!this->SaveMainWindow("Close anyway? What the window shows will be lost."))
        {
            event->ignore();
            return;
        }
        this->WorkspaceSaved = true;
    }
    QMainWindow::closeEvent(event);
}

bool MainWindow::SaveMainWindow(const QString &goOnQuestion)
{
    if( !Base::QBaseAppSettings::WorkspacesEnabled->GetVal().toBool() )
        return true;

    QString error;
    if( this->SaveMainWindowState(this, QJsonObject(), &error) )
        return true;

    const QString problem = "The workspace could not be saved: " + error + ".";
    if( goOnQuestion.isEmpty() )
    {
        Base::Utils::Widgets::AlertPopup("Workspace not saved", problem, this);
        return false;
    }

    bool goOn = false;
    return Base::Utils::Widgets::ShowConfirmationDialog(problem, goOnQuestion, QMessageBox::Yes | QMessageBox::No, QMessageBox::No, &goOn, this) && goOn;
}

bool MainWindow::RestoreMainWindow(bool starting)
{
    QJsonObject mainWindowSetts;
    Base::QJobProcessor::BatchResult batch;
    const bool restored = this->RestoreMainWindowState(this, &mainWindowSetts, AddJobsFunc(), &batch);

    // The workspace cannot be read: the application does not start without it (the user was told why)
    if( starting && batch.CriticalFailure )
        this->StartupFailed = true;
    return restored;
}

void MainWindow::ShowCurrentWorkspace(bool starting)
{
    // The window shows one workspace at a time. The tabs of the one before go first: a workspace with nothing saved yet,
    // a new one, restores nothing and would otherwise show them
    this->ui->tabWidget->RemoveAllTabs();
    if( Base::QBaseAppSettings::WorkspacesEnabled->GetVal().toBool() && Base::QBaseAppSettings::IsWorkspaceRestoreEnabled->GetVal().toBool() )
        (void) this->RestoreMainWindow(starting);   // A tab that cannot be restored is left out, the others stay

    // The last tab is kept: a workspace with no tabs gets one
    if( this->ui->tabWidget->count() == 0 )
    {
        this->ui->tabWidget->CreateNewTab();
        this->ui->tabWidget->setCurrentIndex(0);
    }
}

void MainWindow::on_action_NewTab_triggered()
{
    (void) this->ui->tabWidget->CreateNewTab("", "", -1, true);
}

void MainWindow::on_action_Exit_triggered()
{
    this->close();
}

void MainWindow::on_actionExit_NoSaveWs_triggered()
{
    this->ExitWithoutWsSave = true;
    this->close();
}

void MainWindow::on_action_StickToTheTop_triggered()
{
    Base::Utils::Widgets::window::SetStickToTop(this, this->ui->action_StickToTheTop->isChecked());
}

void MainWindow::on_action_Preferences_triggered()
{
    this->TriggerPreferencesPopup();
}

void MainWindow::on_action_Logs_triggered()
{
    this->TriggerLogsPopup();
}

void MainWindow::on_action_OnlineHelp_triggered()
{
    this->TriggerOnlineHelp();
}

void MainWindow::on_action_OfflineHelp_triggered()
{
    this->TriggerOfflineHelp();
}

void MainWindow::on_action_CheckForUpdates_triggered()
{
    this->TriggerUpdaterPopup();
}

void MainWindow::on_action_BugReport_triggered()
{
    this->TriggerBugReport();
}

void MainWindow::on_action_FeatureRequest_triggered()
{
    this->TriggerFeatureRequest();
}

void MainWindow::on_action_License_triggered()
{
    Base::QLicenseDialog dialog(Base::QLicenseManager::Inst(), this);
    dialog.exec();
}

void MainWindow::on_action_About_triggered()
{
    this->TriggerAboutPopup();
}
