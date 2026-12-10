#pragma once

#include <QMainWindow>
#include <QModelIndex>
#include <QSharedPointer>
#include <QString>

#include "Emulator/EmulatorRequest.h"
#include "Emulator/EmulatorResponse.h"
#include "Emulator/EmulatorTypes.h"

#include "C64/IO/C64IODeviceRequest.h"
#include "C64/IO/C64IODeviceResponse.h"

#include "C64/IEC/IECRequest.h"
#include "C64/IEC/IECResponse.h"

#include "C64/VideoFrameSource.h"

#include "Project/Project.h"
#include "Project/ProjectParser.h"
#include "Project/ProjectWriter.h"
#include "Gui/Project/ProjectExplorerModel.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE
class QPlainTextEdit;

class ConfigurationManager;
class EmulatorController;
class KeyboardController;
class VideoController;


class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

    bool initialize();

private slots:
    void onEmulatorStateChanged(Emulator::State state);
    void onIODeviceConfigurationsRestored(QSharedPointer<C64IODeviceResponse> response);
    void onIECConfigurationsRestored(QSharedPointer<IECResponse> response);
    void onVideoFrameSourceReady(VideoFrameSource* ptrSource);
    void romSetLoaded(bool bLoaded);
    void onConfigurationSaveErrorChanged(bool bError);

    void on_actionFile_NewProject_triggered();
    void on_actionFile_OpenProject_triggered();
    void on_actionFile_Save_triggered();
    void on_actionFile_SaveAs_triggered();
    void on_actionFile_SaveAll_triggered();
    void on_actionFile_Exit_triggered();
    void onRecentProjectTriggered();

    void onProjectExplorerAddExistingFile(const QString &sourceName);
    void onProjectExplorerRenameSource(const QString &sourceName);
    void onProjectExplorerRemoveSource(const QString &sourceName);
    void onProjectExplorerDoubleClicked(const QModelIndex &index);
    void onSourceDocumentModificationChanged(bool modified);
    void onSourceTabCloseRequested(int index);

protected:
    void closeEvent(QCloseEvent* ptrEvent) override;

private:
    void setupDockWidgetsMenu();
    void setupRecentProjectsMenu();

    bool loadProject(const QString &projectPath);
    bool saveProjectChanges(const Project &previousProject);
    void addRecentProject(const QString &projectPath);
    void refreshProjectExplorer();
    bool openSourceFile(const QString &filePath, const QIcon &icon);
    bool saveSourceFile(QPlainTextEdit *editor, bool saveAs);
    bool saveAllSourceFiles();
    void updateSourceFileActions();
    bool maybeSaveSourceFile(QPlainTextEdit *editor);
    bool maybeSaveAllSourceFiles();

    void saveWindowLayout();
    void restoreWindowLayout();
    void resetWindowLayout();

    bool validateConfiguration();

private:
    Ui::MainWindow* ui;

    ConfigurationManager* m_ptrConfigurationManager = nullptr;
    EmulatorController* m_ptrEmulatorController = nullptr;

    KeyboardController* m_ptrKeyboardController = nullptr;
    VideoController* m_ptrVideoController = nullptr;

    Project m_project;
    ProjectParser m_projectParser;
    ProjectWriter m_projectWriter;
    ProjectExplorerModel* m_ptrProjectExplorerModel = nullptr;
    QString m_projectFileName;

    C64IODeviceRequest::RequestId m_restoreIODeviceRequestId = 0;
    IECRequest::RequestId m_restoreIECRequestId = 0;
};
