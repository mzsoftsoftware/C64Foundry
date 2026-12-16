#pragma once

#include <QObject>
#include <QList>
#include <QMap>
#include <QSharedPointer>
#include <QString>

#include "Emulator/EmulatorRequest.h"
#include "Emulator/EmulatorTypes.h"
#include "Input/InputEvent.h"
#include "Project/ProjectRunStep.h"
#include "Storage/PRG/C64PRGFile.h"
#include "C64/IEC/IECResponse.h"

class ConfigurationManager;
class EmulatorController;
class EmulatorResponse;
class Project;
class ProjectExplorer;
class QPlainTextEdit;
class QTabWidget;
class QTimer;
class QWidget;


class ProjectRunController : public QObject
{
    Q_OBJECT

public:
    explicit ProjectRunController(Project *project, EmulatorController *emulatorController, ConfigurationManager *configurationManager, ProjectExplorer *projectExplorer, QTabWidget *outputTabWidget, QWidget *dialogParent, QObject *parent = nullptr);

public slots:
    void run(const QString &runName = QString());

private slots:
    void onEmulatorStateChanged(Emulator::State state);
    void onEmulatorRequestDone(QSharedPointer<EmulatorResponse> response);
    void onIECRequestDone(QSharedPointer<IECResponse> response);
    void onRunKeyPressTimeout();

private:
    enum class PendingOperation
    {
        None,
        PowerOn,
        ResumeAtStart,
        PauseForLoad,
        LoadProgram,
        ResumeAfterLoad,
        ResetHard,
        ResetSoft,
        WaitAfterPowerOn,
        WaitAfterReset,
        RunKeyPress,
        RunKeyRelease,
        LoadDisk,
        EjectDisk
    };

    bool findDriveConfiguration(quint8 deviceNumber, quint64 &deviceId) const;
    bool extractDiskFile(const ProjectRunStep &step, QString &errorMessage);

    void appendLog(const QString &message);
    void advanceRun();
    void submitEmulatorRequest(EmulatorRequest *request, PendingOperation operation);
    void requestPowerOn();
    void requestPause(bool paused, PendingOperation operation);
    void requestRunKeyPress();
    void requestRunKeyRelease();
    void finishRun();
    void failRun(const QString &message);

private:
    Project *m_ptrProject = nullptr;
    EmulatorController *m_ptrEmulatorController = nullptr;
    ConfigurationManager *m_ptrConfigurationManager = nullptr;
    ProjectExplorer *m_ptrProjectExplorer = nullptr;
    QTabWidget *m_ptrOutputTabWidget = nullptr;
    QPlainTextEdit *m_ptrRunOutput = nullptr;
    QWidget *m_ptrDialogParent = nullptr;
    QTimer *m_ptrRunKeyTimer = nullptr;

    Emulator::State m_emulatorState = Emulator::State::PoweredOff;

    QList<ProjectRunStep> m_steps;
    QMap<int, C64PRGFile> m_programs;
    int m_currentStepIndex = 0;

    QList<C64Key> m_runKeys;
    int m_runKeyIndex = 0;

    QString m_runName;
    C64PRGFile m_currentProgram;

    EmulatorRequest::RequestId m_pendingRequestId = 0;
    IECResponse::RequestId m_pendingIECRequestId = 0;
    PendingOperation m_pendingOperation = PendingOperation::None;

    bool m_bRunActive = false;
    bool m_bResumeAfterLoad = false;
};
