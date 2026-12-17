#include "MainWindow.h"
#include "ui_MainWindow.h"

#include <QCoreApplication>
#include <QSettings>
#include <QMessageBox>
#include <QFileInfo>
#include <QAction>
#include <QMenu>
#include <QFileDialog>
#include <QFile>
#include <QPlainTextEdit>
#include <QTextDocument>
#include <QTreeView>
#include <QSaveFile>
#include <QPushButton>
#include <QTabWidget>
#include <QDebug>

#include "Language/LanguagePluginManager.h"

#include "Configuration/ConfigurationManager.h"
#include "Configuration/C64Configuration.h"
#include "Configuration/C64KeyboardDefaults.h"
#include "Configuration/HostPlatform.h"

#include "Gui/Project/ProjectExplorer.h"
#include "Gui/Project/ProjectEditorController.h"
#include "Gui/Project/ProjectBuildController.h"
#include "Gui/Project/ProjectRunController.h"

#include "Emulator/EmulatorController.h"
#include "Input/Keyboard/KeyboardController.h"
#include "Output/Video/VideoController.h"

#include "Storage/PRG/C64PRGFile.h"

#include "C64/IO/C64IODeviceSystemRequest.h"
#include "C64/IO/C64IODeviceSystemResponse.h"

#include "C64/IEC/IECSystemRequest.h"
#include "C64/IEC/IECSystemResponse.h"





MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    m_ptrLanguagePluginManager = new LanguagePluginManager(this);

    m_ptrProjectEditorController = new ProjectEditorController(
        ui->treeView_ProjectExplorer,
        ui->tabWidget_Sources,
        &m_project,
        ui->actionFile_Save,
        ui->actionFile_SaveAs,
        ui->actionFile_SaveAll,
        this,
        m_ptrLanguagePluginManager,
        this);

    m_ptrProjectBuildController = new ProjectBuildController(
        &m_project,
        m_ptrLanguagePluginManager,
        m_ptrProjectEditorController,
        ui->treeView_ProjectExplorer,
        ui->actionBuild_Build,
        ui->actionBuild_Rebuild,
        ui->actionBuild_CancelBuild,
        ui->tabWidget_ProjectOutput,
        this,
        this);
}
MainWindow::~MainWindow()
{
    delete m_ptrVideoController;
    m_ptrVideoController = nullptr;

    delete ui;
}


bool MainWindow::initialize()
{
    m_ptrConfigurationManager = new ConfigurationManager(this);

    if (!m_ptrConfigurationManager->initialize())
    {
        QMessageBox::critical(this, tr("Configuration error"), tr("The configuration could not be initialized."));
        return false;
    }

    connect(m_ptrConfigurationManager, &ConfigurationManager::saveErrorChanged,
            this, &MainWindow::onConfigurationSaveErrorChanged);

    QStringList pluginErrors;

    m_ptrLanguagePluginManager->loadPlugins(
        QCoreApplication::applicationDirPath() + QStringLiteral("/Plugins"),
        &pluginErrors);

    for (int i = 0; i < pluginErrors.size(); ++i)
        qWarning() << "Language plugin:" << pluginErrors.at(i);

    if (!validateConfiguration())
        return false;

    m_ptrKeyboardController = new KeyboardController(m_ptrConfigurationManager, this);
    qApp->installEventFilter(m_ptrKeyboardController);

    m_ptrEmulatorController = new EmulatorController(this);

    m_ptrProjectRunController = new ProjectRunController(
        &m_project,
        m_ptrEmulatorController,
        m_ptrConfigurationManager,
        ui->treeView_ProjectExplorer,
        ui->tabWidget_ProjectOutput,
        this,
        this);

    connect(m_ptrKeyboardController, &KeyboardController::input,
            m_ptrEmulatorController, &EmulatorController::input);

    connect(m_ptrEmulatorController, &EmulatorController::stateChanged,
            this, &MainWindow::onEmulatorStateChanged);

    connect(m_ptrEmulatorController, &EmulatorController::ioDeviceRequestDone,
            this, &MainWindow::onIODeviceConfigurationsRestored);

    connect(m_ptrEmulatorController, &EmulatorController::iecRequestDone,
            this, &MainWindow::onIECConfigurationsRestored);

    onEmulatorStateChanged(Emulator::State::PoweredOff);

    ui->dockWidgetContents_EmulatorControl->setController(m_ptrEmulatorController);
    ui->dockWidgetContents_IOControl->setController(m_ptrEmulatorController);
    ui->dockWidgetContents_IECControl->setController(m_ptrEmulatorController);
    ui->dockWidgetContents_PrinterOutput->setController(m_ptrEmulatorController);

    connect(m_ptrEmulatorController, &EmulatorController::videoFrameSourceReady,
            this, &MainWindow::onVideoFrameSourceReady, Qt::QueuedConnection);

    ui->dockWidgetContents_VirtualKeyboard->setMode(C64KeyboardWidget::Mode::Input);

    connect(ui->dockWidgetContents_VirtualKeyboard, &C64KeyboardWidget::keyPressed,
            m_ptrKeyboardController, &KeyboardController::virtualKeyPressed);

    connect(ui->dockWidgetContents_VirtualKeyboard, &C64KeyboardWidget::keyReleased,
            m_ptrKeyboardController, &KeyboardController::virtualKeyReleased);

    connect(m_ptrKeyboardController, &KeyboardController::keyStateChanged,
            ui->dockWidgetContents_VirtualKeyboard, &C64KeyboardWidget::setKeyboardKeyPressed);

    connect(m_ptrKeyboardController, &KeyboardController::keyboardStateReset,
            ui->dockWidgetContents_VirtualKeyboard, &C64KeyboardWidget::resetKeyboardState);

    setupRecentProjectsMenu();
    setupDockWidgetsMenu();
    restoreWindowLayout();

    m_ptrEmulatorController->start();

    m_restoreIODeviceRequestId =
        m_ptrEmulatorController->request(
            new C64IODeviceRestoreConfigurationsRequest(
                m_ptrConfigurationManager->activeConfiguration()->ioDevices));

    if (m_restoreIODeviceRequestId == 0)
    {
        QMessageBox::critical(this, tr("I/O configuration error"),
                              tr("Could not submit the I/O device configuration restore request."));
        return false;
    }

    return true;
}

void MainWindow::setupDockWidgetsMenu()
{
    QAction* ptrSeparator = ui->menuView->actions().first();

    ui->menuView->insertAction(ptrSeparator, ui->dockWidget_EmulatorControl->toggleViewAction());
    ui->menuView->insertAction(ptrSeparator, ui->dockWidget_IOControl->toggleViewAction());
    ui->menuView->insertAction(ptrSeparator, ui->dockWidget_IECControl->toggleViewAction());
    ui->menuView->insertAction(ptrSeparator, ui->dockWidget_Video->toggleViewAction());
    ui->menuView->insertAction(ptrSeparator, ui->dockWidget_VirtualKeyboard->toggleViewAction());
    ui->menuView->insertAction(ptrSeparator, ui->dockWidget_PrinterOutput->toggleViewAction());

    connect(ui->actionResetWindowLayout, &QAction::triggered, this, &MainWindow::resetWindowLayout);
}

void MainWindow::saveWindowLayout()
{
    QSettings settings;

    settings.beginGroup(QStringLiteral("MainWindow"));
    settings.setValue(QStringLiteral("Geometry"), saveGeometry());
    settings.setValue(QStringLiteral("State"), saveState(1));
    settings.endGroup();
}

void MainWindow::restoreWindowLayout()
{
    QSettings settings;

    settings.beginGroup(QStringLiteral("MainWindow"));

    if (settings.contains(QStringLiteral("Geometry")))
        restoreGeometry(settings.value(QStringLiteral("Geometry")).toByteArray());

    bool bStateRestored = false;

    if (settings.contains(QStringLiteral("State")))
        bStateRestored = restoreState(settings.value(QStringLiteral("State")).toByteArray(), 1);

    settings.endGroup();

    if (!bStateRestored)
        resetWindowLayout();
}


void MainWindow::resetWindowLayout()
{
    setUpdatesEnabled(false);

    // Remove all docks from their current layout.
    removeDockWidget(ui->dockWidget_ProjectExplorer);
    removeDockWidget(ui->dockWidget_ProjectOutput);

    removeDockWidget(ui->dockWidget_EmulatorControl);
    removeDockWidget(ui->dockWidget_IECControl);
    removeDockWidget(ui->dockWidget_IOControl);
    removeDockWidget(ui->dockWidget_Video);

    removeDockWidget(ui->dockWidget_VirtualKeyboard);
    removeDockWidget(ui->dockWidget_PrinterOutput);

    // Ensure that no dock is floating.
    ui->dockWidget_ProjectExplorer->setFloating(false);
    ui->dockWidget_ProjectOutput->setFloating(false);

    ui->dockWidget_EmulatorControl->setFloating(false);
    ui->dockWidget_IECControl->setFloating(false);
    ui->dockWidget_IOControl->setFloating(false);
    ui->dockWidget_Video->setFloating(false);

    ui->dockWidget_VirtualKeyboard->setFloating(false);
    ui->dockWidget_PrinterOutput->setFloating(false);

    // Reserve the bottom-right corner for the right dock area.
    setCorner(Qt::BottomRightCorner, Qt::RightDockWidgetArea);

    // Project Explorer on the left.
    addDockWidget(Qt::LeftDockWidgetArea,
                  ui->dockWidget_ProjectExplorer);

    // ---------------------------------------------------------
    // Build the right column without tab groups.
    // ---------------------------------------------------------

    // 1. Controls at the top.
    addDockWidget(Qt::RightDockWidgetArea,
                  ui->dockWidget_EmulatorControl);

    // 2. Video below Controls.
    addDockWidget(Qt::RightDockWidgetArea,
                  ui->dockWidget_Video);

    splitDockWidget(ui->dockWidget_EmulatorControl,
                    ui->dockWidget_Video,
                    Qt::Vertical);

    // 3. Keyboard below Video.
    addDockWidget(Qt::RightDockWidgetArea,
                  ui->dockWidget_VirtualKeyboard);

    splitDockWidget(ui->dockWidget_Video,
                    ui->dockWidget_VirtualKeyboard,
                    Qt::Vertical);

    // ---------------------------------------------------------
    // Project Output occupies the bottom area.
    // The bottom-right corner belongs to the right dock column.
    // ---------------------------------------------------------

    addDockWidget(Qt::BottomDockWidgetArea,
                  ui->dockWidget_ProjectOutput);

    // ---------------------------------------------------------
    // Create the two independent tab groups.
    // ---------------------------------------------------------

    // Controls: Emulator Control, IEC Control, IO Control.
    addDockWidget(Qt::RightDockWidgetArea,
                  ui->dockWidget_IECControl);

    tabifyDockWidget(ui->dockWidget_EmulatorControl,
                     ui->dockWidget_IECControl);

    addDockWidget(Qt::RightDockWidgetArea,
                  ui->dockWidget_IOControl);

    tabifyDockWidget(ui->dockWidget_EmulatorControl,
                     ui->dockWidget_IOControl);

    // Input / Output: Virtual Keyboard, Printer Output.
    addDockWidget(Qt::RightDockWidgetArea,
                  ui->dockWidget_PrinterOutput);

    tabifyDockWidget(ui->dockWidget_VirtualKeyboard,
                     ui->dockWidget_PrinterOutput);

    // ---------------------------------------------------------
    // Show all dock widgets.
    // ---------------------------------------------------------

    ui->dockWidget_ProjectExplorer->show();
    ui->dockWidget_ProjectOutput->show();

    ui->dockWidget_EmulatorControl->show();
    ui->dockWidget_IECControl->show();
    ui->dockWidget_IOControl->show();

    ui->dockWidget_Video->show();

    ui->dockWidget_VirtualKeyboard->show();
    ui->dockWidget_PrinterOutput->show();

    // Select the initial tabs.
    ui->dockWidget_EmulatorControl->raise();
    ui->dockWidget_VirtualKeyboard->raise();

    // Initial vertical proportions of the right column.
    QList<QDockWidget*> rightDocks;
    rightDocks.append(ui->dockWidget_EmulatorControl);
    rightDocks.append(ui->dockWidget_Video);
    rightDocks.append(ui->dockWidget_VirtualKeyboard);

    QList<int> rightSizes;
    rightSizes.append(250);
    rightSizes.append(350);
    rightSizes.append(200);

    resizeDocks(rightDocks, rightSizes, Qt::Vertical);

    setUpdatesEnabled(true);
    update();
}

bool MainWindow::validateConfiguration()
{
    const C64Configuration* ptrConfiguration = m_ptrConfigurationManager->activeConfiguration();
    if (ptrConfiguration == nullptr)
    {
        QMessageBox::critical(this, tr("Configuration error"), tr("No active configuration is available."));
        return false;
    }

    const HostPlatform hostPlatform;

    if (ptrConfiguration->platform.type() != hostPlatform.type())
    {
        QMessageBox::critical(this, tr("Configuration platform mismatch"), tr("The active configuration was created for %1, but C64Foundry is currently running on %2.").arg(ptrConfiguration->platform.name(), hostPlatform.name()));
        return false;
    }

    if (!C64KeyboardDefaults::isSupported(hostPlatform.type()))
    {
        QMessageBox::critical(this, tr("Unsupported platform"), tr("Keyboard support for %1 is not available.").arg(hostPlatform.name()));
        return false;
    }

    return true;
}

void MainWindow::romSetLoaded(const bool bLoaded)
{
    if (!bLoaded)
        qWarning() << "MainWindow: ROM set could not be loaded";
}

void MainWindow::closeEvent(QCloseEvent *ptrEvent)
{
    if (!m_ptrProjectEditorController->maybeSaveAllSourceFiles())
    {
        ptrEvent->ignore();
        return;
    }

    saveWindowLayout();

    ptrEvent->accept();
}
void MainWindow::onIECConfigurationsRestored(QSharedPointer<IECResponse> response)
{
    if (response.isNull())
        return;

    if (m_restoreIECRequestId == 0 ||
        response->requestId() != m_restoreIECRequestId)
    {
        return;
    }

    m_restoreIECRequestId = 0;

    const IECSystemRestoreConfigurationsResponse* ptrRestoreResponse =
        dynamic_cast<const IECSystemRestoreConfigurationsResponse*>(response.data());

    if (!response->success() || ptrRestoreResponse == nullptr)
    {
        QMessageBox::critical(this, tr("IEC configuration error"),
                              tr("The saved IEC device configurations could not be restored."));

        QApplication::quit();
        return;
    }

    qDebug() << "MainWindow: IEC configurations restored successfully";

    m_ptrConfigurationManager->startIODeviceSynchronization(m_ptrEmulatorController);
    m_ptrConfigurationManager->startIECSynchronization(m_ptrEmulatorController);

    m_ptrEmulatorController->loadROMSet(
        m_ptrConfigurationManager->activeConfiguration()->romSet);
}

void MainWindow::onConfigurationSaveErrorChanged(bool bError)
{
    if (!bError)
        return;

    QMessageBox::warning(this, tr("Configuration save error"), tr("The configuration could not be saved. Your changes are still active, but they may be lost when the application is restarted."));
}

void MainWindow::onVideoFrameSourceReady(VideoFrameSource* ptrSource)
{
    if (ptrSource == nullptr)
        return;

    if (m_ptrVideoController != nullptr)
        return;

    m_ptrVideoController = new VideoController(ptrSource, this);
    m_ptrVideoController->setVideoWidget(ui->dockWidgetContents_VideoWindow);
}

void MainWindow::onIODeviceConfigurationsRestored(QSharedPointer<C64IODeviceResponse> response)
{
    if (response.isNull())
        return;

    if (m_restoreIODeviceRequestId == 0 ||
        response->requestId() != m_restoreIODeviceRequestId)
    {
        return;
    }

    m_restoreIODeviceRequestId = 0;

    const C64IODeviceRestoreConfigurationsResponse* ptrRestoreResponse =
        dynamic_cast<const C64IODeviceRestoreConfigurationsResponse*>(response.data());

    if (!response->success() || ptrRestoreResponse == nullptr)
    {
        QMessageBox::critical(this, tr("I/O configuration error"),
                              tr("The saved I/O device configurations could not be restored."));

        QApplication::quit();
        return;
    }

    qDebug() << "MainWindow: I/O device configurations restored successfully";

    m_restoreIECRequestId =
        m_ptrEmulatorController->request(
            new IECSystemRestoreConfigurationsRequest(
                m_ptrConfigurationManager->activeConfiguration()->iecDevices));

    if (m_restoreIECRequestId == 0)
    {
        QMessageBox::critical(this, tr("IEC configuration error"),
                              tr("Could not submit the IEC configuration restore request."));

        QApplication::quit();
    }
}

void MainWindow::on_actionFile_NewProject_triggered()
{
}
void MainWindow::on_actionFile_OpenProject_triggered()
{
    const QString projectPath = QFileDialog::getOpenFileName(
        this,
        tr("Open Project"),
        QString(),
        tr("C64Foundry Project (*.c64prj);;All Files (*)"));

    if (projectPath.isEmpty())
        return;

    loadProject(projectPath);
}
void MainWindow::on_actionFile_Exit_triggered()
{
    close();
}
void MainWindow::setupRecentProjectsMenu()
{
    QSettings settings;

    QStringList recentProjects = settings.value(QStringLiteral("RecentProjects/Files")).toStringList();
    QStringList validProjects;

    ui->menuFile_RecentProjects->clear();

    for (const QString& projectPath : recentProjects)
    {
        const QFileInfo fileInfo(projectPath);

        if (!fileInfo.exists() || !fileInfo.isFile())
            continue;

        if (validProjects.contains(fileInfo.absoluteFilePath()))
            continue;

        validProjects.append(fileInfo.absoluteFilePath());

        QAction* ptrAction = ui->menuFile_RecentProjects->addAction(fileInfo.fileName());
        ptrAction->setData(fileInfo.absoluteFilePath());
        ptrAction->setToolTip(fileInfo.absoluteFilePath());

        connect(ptrAction, &QAction::triggered,
                this, &MainWindow::onRecentProjectTriggered);
    }

    if (validProjects.isEmpty())
    {
        QAction* ptrAction = ui->menuFile_RecentProjects->addAction(tr("No Recent Projects"));
        ptrAction->setEnabled(false);
    }

    if (validProjects != recentProjects)
        settings.setValue(QStringLiteral("RecentProjects/Files"), validProjects);
}
void MainWindow::onRecentProjectTriggered()
{
    QAction* ptrAction = qobject_cast<QAction*>(sender());

    if (ptrAction == nullptr)
        return;

    const QString projectPath = ptrAction->data().toString();

    if (projectPath.isEmpty())
        return;

    const QFileInfo fileInfo(projectPath);

    if (!fileInfo.exists() || !fileInfo.isFile())
    {
        setupRecentProjectsMenu();

        QMessageBox::warning(
            this,
            tr("Project Not Found"),
            tr("The project file could not be found:\n%1").arg(projectPath));

        return;
    }

    loadProject(projectPath);
}



bool MainWindow::loadProject(const QString &projectPath)
{
    Project loadedProject;

    if (!m_projectParser.parseFile(projectPath, &loadedProject))
    {
        const QString errorText = tr("%1\n\nLine: %2\nColumn: %3")
        .arg(m_projectParser.errorMessage())
            .arg(m_projectParser.errorLine())
            .arg(m_projectParser.errorColumn());

        QMessageBox messageBox(
            QMessageBox::Critical,
            tr("Project Load Error"),
            errorText,
            QMessageBox::NoButton,
            this);

        QPushButton *editButton = messageBox.addButton(tr("Edit Project"), QMessageBox::AcceptRole);
        messageBox.addButton(QMessageBox::Close);

        messageBox.exec();

        if (messageBox.clickedButton() == editButton)
            m_ptrProjectEditorController->openProjectFileForEditing(projectPath);

        return false;
    }

    if (!m_ptrProjectEditorController->closeAllSourceFiles())
        return false;

    m_project = loadedProject;

    m_ptrProjectEditorController->refreshProjectExplorer();

    m_ptrProjectBuildController->setProjectAvailable(true);

    setWindowTitle(QString("%1 - C64Foundry").arg(m_project.name()));

    addRecentProject(m_project.projectFilePath());

    qDebug() << "MainWindow: Project loaded:" << m_project.projectFilePath();

    return true;
}

void MainWindow::addRecentProject(const QString &projectPath)
{
    QSettings settings;

    QStringList recentProjects = settings.value(
                                             QStringLiteral("RecentProjects/Files")).toStringList();

    recentProjects.removeAll(projectPath);
    recentProjects.prepend(projectPath);

    while (recentProjects.size() > 10)
        recentProjects.removeLast();

    settings.setValue(QStringLiteral("RecentProjects/Files"), recentProjects);

    setupRecentProjectsMenu();
}

void MainWindow::onEmulatorStateChanged(Emulator::State state)
{
    const bool bRunning = state == Emulator::State::Running;

    m_ptrKeyboardController->setEnabled(bRunning);
    ui->dockWidgetContents_VirtualKeyboard->setEnabled(bRunning);

    if (state == Emulator::State::Paused && ui->tabWidget_Sources->currentWidget() != nullptr)
        ui->tabWidget_Sources->currentWidget()->setFocus();
}
