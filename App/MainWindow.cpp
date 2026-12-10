#include "MainWindow.h"
#include "ui_MainWindow.h"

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
#include <QDir>
#include <QInputDialog>
#include <QLineEdit>
#include <QDebug>

#include "Configuration/ConfigurationManager.h"
#include "Configuration/C64Configuration.h"
#include "Configuration/C64KeyboardDefaults.h"
#include "Configuration/HostPlatform.h"

#include "Gui/Project/ProjectExplorer.h"
#include "Gui/Project/ProjectExplorerModel.h"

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

    ui->tabWidget_Sources->clear();
    ui->tabWidget_Sources->setTabsClosable(true);

    m_ptrProjectExplorerModel = new ProjectExplorerModel(this);
    ui->treeView_ProjectExplorer->setModel(m_ptrProjectExplorerModel);

    connect(ui->treeView_ProjectExplorer, &QTreeView::doubleClicked,
            this, &MainWindow::onProjectExplorerDoubleClicked);

    connect(ui->treeView_ProjectExplorer, &ProjectExplorer::addExistingFileRequested,
            this, &MainWindow::onProjectExplorerAddExistingFile);

    connect(ui->treeView_ProjectExplorer, &ProjectExplorer::renameSourceRequested,
            this, &MainWindow::onProjectExplorerRenameSource);

    connect(ui->treeView_ProjectExplorer, &ProjectExplorer::removeSourceRequested,
            this, &MainWindow::onProjectExplorerRemoveSource);

    connect(ui->tabWidget_Sources, &QTabWidget::currentChanged,
            this, &MainWindow::updateSourceFileActions);

    connect(ui->tabWidget_Sources, &QTabWidget::tabCloseRequested,
            this, &MainWindow::onSourceTabCloseRequested);

    updateSourceFileActions();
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

    if (!validateConfiguration())
        return false;

    m_ptrKeyboardController = new KeyboardController(m_ptrConfigurationManager, this);
    qApp->installEventFilter(m_ptrKeyboardController);

    connect(m_ptrKeyboardController, &KeyboardController::input,
            m_ptrEmulatorController, &EmulatorController::input);

    m_ptrEmulatorController = new EmulatorController(this);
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
    if (!maybeSaveAllSourceFiles())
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

        QMessageBox::critical(this, tr("Project Load Error"), errorText);
        return false;
    }

    if (!maybeSaveAllSourceFiles())
        return false;

    while (ui->tabWidget_Sources->count() > 0)
    {
        QWidget *page = ui->tabWidget_Sources->widget(0);
        ui->tabWidget_Sources->removeTab(0);
        delete page;
    }

    m_project = loadedProject;
    m_projectFileName = QFileInfo(projectPath).absoluteFilePath();

    QString projectDirectory = QFileInfo(m_projectFileName).absolutePath();

    m_ptrProjectExplorerModel->setProject(&m_project, projectDirectory);
    ui->treeView_ProjectExplorer->expandAll();

    setWindowTitle(QString("%1 - C64Foundry").arg(m_project.name()));

    addRecentProject(m_projectFileName);

    updateSourceFileActions();

    qDebug() << "MainWindow: Project loaded:" << m_projectFileName;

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

void MainWindow::onProjectExplorerDoubleClicked(const QModelIndex &index)
{
    if (!index.isValid())
        return;

    QString filePath = index.data(Qt::UserRole).toString();

    if (filePath.isEmpty())
        return;

    QIcon icon = qvariant_cast<QIcon>(index.data(Qt::DecorationRole));

    openSourceFile(filePath, icon);
}
bool MainWindow::openSourceFile(const QString &filePath, const QIcon &icon)
{
    if (filePath.isEmpty())
        return false;

    QFileInfo fileInfo(filePath);

    if (!fileInfo.exists() || !fileInfo.isFile())
    {
        QMessageBox::warning(
            this,
            tr("Source File Not Found"),
            tr("The source file could not be found:\n%1").arg(filePath));

        return false;
    }

    QString absolutePath = fileInfo.absoluteFilePath();

    for (int i = 0; i < ui->tabWidget_Sources->count(); ++i)
    {
        QPlainTextEdit *editor = qobject_cast<QPlainTextEdit *>(ui->tabWidget_Sources->widget(i));

        if (editor == nullptr)
            continue;

        if (editor->property("filePath").toString() == absolutePath)
        {
            ui->tabWidget_Sources->setCurrentIndex(i);
            return true;
        }
    }

    QFile file(absolutePath);

    if (!file.open(QIODevice::ReadOnly))
    {
        QMessageBox::warning(
            this,
            tr("Source File Open Error"),
            tr("The source file could not be opened:\n%1\n\n%2")
                .arg(absolutePath, file.errorString()));

        return false;
    }

    QByteArray fileContent = file.readAll();

    if (file.error() != QFile::NoError)
    {
        QMessageBox::warning(
            this,
            tr("Source File Read Error"),
            tr("The source file could not be read:\n%1\n\n%2")
                .arg(absolutePath, file.errorString()));

        return false;
    }

    QPlainTextEdit *editor = new QPlainTextEdit(ui->tabWidget_Sources);
    editor->setProperty("filePath", absolutePath);
    editor->setPlainText(QString::fromUtf8(fileContent));
    editor->document()->setModified(false);

    int tabIndex = ui->tabWidget_Sources->addTab(editor, icon, fileInfo.fileName());

    ui->tabWidget_Sources->setTabToolTip(tabIndex, absolutePath);
    ui->tabWidget_Sources->setCurrentIndex(tabIndex);

    connect(editor->document(), &QTextDocument::modificationChanged,
            this, &MainWindow::onSourceDocumentModificationChanged);

    return true;
}

void MainWindow::onSourceDocumentModificationChanged(bool modified)
{
    QTextDocument *document = qobject_cast<QTextDocument *>(sender());

    if (document == nullptr)
        return;

    for (int i = 0; i < ui->tabWidget_Sources->count(); ++i)
    {
        QPlainTextEdit *editor =
            qobject_cast<QPlainTextEdit *>(ui->tabWidget_Sources->widget(i));

        if (editor == nullptr || editor->document() != document)
            continue;

        QString fileName = QFileInfo(editor->property("filePath").toString()).fileName();

        if (modified)
            fileName.prepend('*');

        ui->tabWidget_Sources->setTabText(i, fileName);
        break;
    }

    updateSourceFileActions();
}

void MainWindow::onEmulatorStateChanged(Emulator::State state)
{
    const bool bPoweredOn = state != Emulator::State::PoweredOff;

    m_ptrKeyboardController->setEnabled(bPoweredOn);
    ui->dockWidgetContents_VirtualKeyboard->setEnabled(bPoweredOn);
}

bool MainWindow::saveSourceFile(QPlainTextEdit *editor, bool saveAs)
{
    if (editor == nullptr)
        return false;

    QString filePath = editor->property("filePath").toString();

    if (filePath.isEmpty())
        saveAs = true;

    if (saveAs)
    {
        filePath = QFileDialog::getSaveFileName(
            this,
            tr("Save Source File"),
            filePath,
            tr("All Files (*)"));

        if (filePath.isEmpty())
            return false;
    }

    QSaveFile file(filePath);

    if (!file.open(QIODevice::WriteOnly))
    {
        QMessageBox::warning(
            this,
            tr("Source File Save Error"),
            tr("The source file could not be saved:\n%1\n\n%2")
                .arg(filePath, file.errorString()));

        return false;
    }

    const QByteArray fileContent = editor->toPlainText().toUtf8();

    if (file.write(fileContent) != fileContent.size())
    {
        const QString error = file.errorString();
        file.cancelWriting();

        QMessageBox::warning(
            this,
            tr("Source File Save Error"),
            tr("The source file could not be written:\n%1\n\n%2")
                .arg(filePath, error));

        return false;
    }

    if (!file.commit())
    {
        QMessageBox::warning(
            this,
            tr("Source File Save Error"),
            tr("The source file could not be saved:\n%1\n\n%2")
                .arg(filePath, file.errorString()));

        return false;
    }

    const QString absolutePath = QFileInfo(filePath).absoluteFilePath();

    editor->setProperty("filePath", absolutePath);

    for (int i = 0; i < ui->tabWidget_Sources->count(); ++i)
    {
        if (ui->tabWidget_Sources->widget(i) != editor)
            continue;

        ui->tabWidget_Sources->setTabText(i, QFileInfo(absolutePath).fileName());
        ui->tabWidget_Sources->setTabToolTip(i, absolutePath);
        break;
    }

    editor->document()->setModified(false);

    updateSourceFileActions();

    return true;
}
bool MainWindow::saveAllSourceFiles()
{
    for (int i = 0; i < ui->tabWidget_Sources->count(); ++i)
    {
        QPlainTextEdit *editor =
            qobject_cast<QPlainTextEdit *>(ui->tabWidget_Sources->widget(i));

        if (editor == nullptr || !editor->document()->isModified())
            continue;

        if (!saveSourceFile(editor, false))
            return false;
    }

    updateSourceFileActions();

    return true;
}
void MainWindow::updateSourceFileActions()
{
    QPlainTextEdit *currentEditor =
        qobject_cast<QPlainTextEdit *>(ui->tabWidget_Sources->currentWidget());

    bool hasModifiedDocuments = false;

    for (int i = 0; i < ui->tabWidget_Sources->count(); ++i)
    {
        QPlainTextEdit *editor =
            qobject_cast<QPlainTextEdit *>(ui->tabWidget_Sources->widget(i));

        if (editor != nullptr && editor->document()->isModified())
        {
            hasModifiedDocuments = true;
            break;
        }
    }

    const bool hasCurrentEditor = currentEditor != nullptr;
    const bool currentModified = hasCurrentEditor && currentEditor->document()->isModified();

    ui->actionFile_Save->setEnabled(currentModified);
    ui->actionFile_SaveAs->setEnabled(hasCurrentEditor);
    ui->actionFile_SaveAll->setEnabled(hasModifiedDocuments);
}
void MainWindow::on_actionFile_Save_triggered()
{
    QPlainTextEdit *editor =
        qobject_cast<QPlainTextEdit *>(ui->tabWidget_Sources->currentWidget());

    if (editor == nullptr)
        return;

    saveSourceFile(editor, false);
}
void MainWindow::on_actionFile_SaveAs_triggered()
{
    QPlainTextEdit *editor =
        qobject_cast<QPlainTextEdit *>(ui->tabWidget_Sources->currentWidget());

    if (editor == nullptr)
        return;

    saveSourceFile(editor, true);
}
void MainWindow::on_actionFile_SaveAll_triggered()
{
    saveAllSourceFiles();
}

bool MainWindow::maybeSaveSourceFile(QPlainTextEdit *editor)
{
    if (editor == nullptr || !editor->document()->isModified())
        return true;

    const QString fileName = QFileInfo(editor->property("filePath").toString()).fileName();

    const QMessageBox::StandardButton result = QMessageBox::warning(
        this,
        tr("Unsaved Changes"),
        tr("The source file '%1' has been modified.\n\nDo you want to save your changes?").arg(fileName),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
        QMessageBox::Save);

    if (result == QMessageBox::Save)
        return saveSourceFile(editor, false);

    if (result == QMessageBox::Discard)
        return true;

    return false;
}
bool MainWindow::maybeSaveAllSourceFiles()
{
    for (int i = 0; i < ui->tabWidget_Sources->count(); ++i)
    {
        QPlainTextEdit *editor =
            qobject_cast<QPlainTextEdit *>(ui->tabWidget_Sources->widget(i));

        if (editor == nullptr)
            continue;

        if (!maybeSaveSourceFile(editor))
            return false;
    }

    return true;
}
void MainWindow::onSourceTabCloseRequested(int index)
{
    if (index < 0 || index >= ui->tabWidget_Sources->count())
        return;

    QPlainTextEdit *editor =
        qobject_cast<QPlainTextEdit *>(ui->tabWidget_Sources->widget(index));

    if (editor != nullptr && !maybeSaveSourceFile(editor))
        return;

    QWidget *page = ui->tabWidget_Sources->widget(index);

    ui->tabWidget_Sources->removeTab(index);

    delete page;

    updateSourceFileActions();
}

void MainWindow::onProjectExplorerAddExistingFile(const QString &sourceName)
{
    if (m_projectFileName.isEmpty() || m_project.source(sourceName) == nullptr)
        return;

    const QString projectDirectory = QFileInfo(m_projectFileName).absolutePath();

    const QString filePath = QFileDialog::getOpenFileName(
        this,
        tr("Add Existing File"),
        projectDirectory,
        tr("All Files (*)"));

    if (filePath.isEmpty())
        return;

    const QString relativePath = QDir(projectDirectory).relativeFilePath(QFileInfo(filePath).absoluteFilePath());

    Project previousProject = m_project;

    if (!m_project.addSourceFile(sourceName, relativePath))
    {
        QMessageBox::warning(
            this,
            tr("Add Source File"),
            tr("The file could not be added to the source group. It may already exist there."));

        return;
    }

    saveProjectChanges(previousProject);
}


void MainWindow::onProjectExplorerRenameSource(const QString &sourceName)
{
    if (m_project.source(sourceName) == nullptr)
        return;

    bool accepted = false;

    const QString newName = QInputDialog::getText(
        this,
        tr("Rename Source"),
        tr("New source name:"),
        QLineEdit::Normal,
        sourceName,
        &accepted);

    if (!accepted || newName == sourceName)
        return;

    Project previousProject = m_project;

    if (!m_project.renameSource(sourceName, newName))
    {
        QMessageBox::warning(
            this,
            tr("Rename Source"),
            tr("The source group could not be renamed. The new name may already be in use."));

        return;
    }

    saveProjectChanges(previousProject);
}


void MainWindow::onProjectExplorerRemoveSource(const QString &sourceName)
{
    if (m_project.source(sourceName) == nullptr)
        return;

    QStringList usedByExecutables;

    for (int i = 0; i < m_project.executables().size(); ++i)
    {
        if (m_project.executables().at(i).sources().contains(sourceName))
            usedByExecutables.append(m_project.executables().at(i).name());
    }

    QString message;

    if (usedByExecutables.isEmpty())
    {
        message = tr("Do you really want to remove the source group '%1' from the project?").arg(sourceName);
    }
    else
    {
        message = tr("The source group '%1' is still used by the following executables:\n\n%2\n\n"
                     "Do you want to remove it from all these executables and delete the source group?")
                      .arg(sourceName, usedByExecutables.join(QStringLiteral("\n")));
    }

    const QMessageBox::StandardButton result = QMessageBox::question(
        this,
        tr("Remove Source"),
        message,
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);

    if (result != QMessageBox::Yes)
        return;

    Project previousProject = m_project;

    if (!m_project.removeSource(sourceName, !usedByExecutables.isEmpty()))
    {
        QMessageBox::warning(
            this,
            tr("Remove Source"),
            tr("The source group could not be removed."));

        return;
    }

    saveProjectChanges(previousProject);
}

bool MainWindow::saveProjectChanges(const Project &previousProject)
{
    if (m_projectFileName.isEmpty())
        return false;

    if (!m_projectWriter.writeFile(m_projectFileName, m_project))
    {
        const QString errorMessage = m_projectWriter.errorMessage();

        m_project = previousProject;
        refreshProjectExplorer();

        QMessageBox::critical(
            this,
            tr("Project Save Error"),
            tr("The project file could not be saved:\n%1\n\n%2")
                .arg(m_projectFileName, errorMessage));

        return false;
    }

    refreshProjectExplorer();

    return true;
}


void MainWindow::refreshProjectExplorer()
{
    if (m_projectFileName.isEmpty())
    {
        m_ptrProjectExplorerModel->clear();
        return;
    }

    const QString projectDirectory = QFileInfo(m_projectFileName).absolutePath();

    m_ptrProjectExplorerModel->setProject(&m_project, projectDirectory);
    ui->treeView_ProjectExplorer->expandAll();
}
