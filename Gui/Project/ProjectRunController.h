#pragma once

#include <QObject>
#include <QList>
#include <QSharedPointer>
#include <QString>

#include "Emulator/EmulatorRequest.h"
#include "Emulator/EmulatorTypes.h"

#include "Storage/PRG/C64PRGFile.h"

class EmulatorController;
class EmulatorResponse;
class Project;
class ProjectExplorer;
class QWidget;


class ProjectRunController : public QObject
{
    Q_OBJECT

public:
    explicit ProjectRunController(Project *project, EmulatorController *emulatorController, ProjectExplorer *projectExplorer, QWidget *dialogParent, QObject *parent = nullptr);

public slots:
    void run(const QString &runName = QString());

private slots:
    void onEmulatorStateChanged(Emulator::State state);
    void onEmulatorRequestDone(QSharedPointer<EmulatorResponse> response);

private:
    enum class PendingOperation
    {
        None,
        PowerOn,
        PauseBeforeLoad,
        LoadProgram,
        Resume
    };

    void requestPowerOn();
    void requestPause(bool paused);
    void loadNextProgram();
    void finishRun();
    void failRun(const QString &message);

private:
    Project *m_ptrProject = nullptr;
    EmulatorController *m_ptrEmulatorController = nullptr;
    ProjectExplorer *m_ptrProjectExplorer = nullptr;
    QWidget *m_ptrDialogParent = nullptr;

    Emulator::State m_emulatorState = Emulator::State::PoweredOff;

    QList<C64PRGFile> m_programs;
    int m_nextProgramIndex = 0;

    QString m_runName;

    EmulatorRequest::RequestId m_pendingRequestId = 0;
    PendingOperation m_pendingOperation = PendingOperation::None;

    bool m_bRunActive = false;
};
