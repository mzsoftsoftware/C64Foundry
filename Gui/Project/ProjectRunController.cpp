#include "ProjectRunController.h"

#include <QMessageBox>
#include <QSharedPointer>

#include "Emulator/EmulatorController.h"
#include "Emulator/EmulatorResponse.h"

#include "Gui/Project/ProjectExplorer.h"

#include "Project/Project.h"
#include "Project/ProjectRun.h"
#include "Project/ProjectRunStep.h"

#include "Storage/PRG/C64PRGFile.h"


ProjectRunController::ProjectRunController(
    Project *project,
    EmulatorController *emulatorController,
    ProjectExplorer *projectExplorer,
    QWidget *dialogParent,
    QObject *parent)
    : QObject(parent)
    , m_ptrProject(project)
    , m_ptrEmulatorController(emulatorController)
    , m_ptrProjectExplorer(projectExplorer)
    , m_ptrDialogParent(dialogParent)
{
    if (m_ptrEmulatorController != nullptr)
    {
        connect(m_ptrEmulatorController, &EmulatorController::stateChanged,
                this, &ProjectRunController::onEmulatorStateChanged);

        connect(m_ptrEmulatorController, &EmulatorController::requestDone,
                this, &ProjectRunController::onEmulatorRequestDone);
    }

    if (m_ptrProjectExplorer != nullptr)
    {
        connect(m_ptrProjectExplorer, &ProjectExplorer::runRequested,
                this, &ProjectRunController::run);
    }
}


void ProjectRunController::run(const QString &requestedRunName)
{
    if (m_bRunActive)
    {
        QMessageBox::warning(
            m_ptrDialogParent,
            tr("Run"),
            tr("A run configuration is already being executed."));

        return;
    }

    if (m_ptrProject == nullptr || m_ptrEmulatorController == nullptr)
        return;

    if (m_ptrProject->projectFilePath().isEmpty())
    {
        QMessageBox::warning(
            m_ptrDialogParent,
            tr("Run"),
            tr("The project has not been saved yet."));

        return;
    }

    QString runName = requestedRunName;

    if (runName.isEmpty())
        runName = m_ptrProject->defaultRun();

    if (runName.isEmpty())
    {
        QMessageBox::warning(
            m_ptrDialogParent,
            tr("Run"),
            tr("The project does not define a DEFAULT_RUN configuration."));

        return;
    }

    const ProjectRun *projectRun = m_ptrProject->run(runName);

    if (projectRun == nullptr)
    {
        QMessageBox::warning(
            m_ptrDialogParent,
            tr("Run"),
            tr("The run configuration '%1' does not exist.").arg(runName));

        return;
    }

    QList<C64PRGFile> programs;

    for (int i = 0; i < projectRun->steps().size(); ++i)
    {
        const ProjectRunStep &step = projectRun->steps().at(i);

        if (step.type() != ProjectRunStepType::LoadPRG)
        {
            QMessageBox::warning(
                m_ptrDialogParent,
                tr("Run"),
                tr("The run configuration '%1' contains an unsupported operation.").arg(runName));

            return;
        }

        if (step.value().isEmpty())
        {
            QMessageBox::warning(
                m_ptrDialogParent,
                tr("Run"),
                tr("The run configuration '%1' contains an empty PRG file path.").arg(runName));

            return;
        }

        const QString programPath = m_ptrProject->buildOutputPath(step.value());

        C64PRGFile program;

        if (!program.load(programPath))
        {
            QMessageBox::critical(
                m_ptrDialogParent,
                tr("Run"),
                tr("The PRG file could not be loaded:\n%1\n\n%2")
                    .arg(programPath, program.errorString()));

            return;
        }

        programs.append(program);
    }

    if (programs.isEmpty())
    {
        QMessageBox::warning(
            m_ptrDialogParent,
            tr("Run"),
            tr("The run configuration '%1' does not contain any operations.").arg(runName));

        return;
    }

    m_runName = runName;
    m_programs = programs;
    m_nextProgramIndex = 0;
    m_bRunActive = true;

    if (m_emulatorState == Emulator::State::PoweredOff)
    {
        requestPowerOn();
    }
    else if (m_emulatorState == Emulator::State::Running)
    {
        requestPause(true);
    }
    else
    {
        loadNextProgram();
    }
}


void ProjectRunController::onEmulatorStateChanged(Emulator::State state)
{
    m_emulatorState = state;
}


void ProjectRunController::onEmulatorRequestDone(QSharedPointer<EmulatorResponse> response)
{
    if (response.isNull() || !m_bRunActive || m_pendingRequestId == 0)
        return;

    if (response->id() != m_pendingRequestId)
        return;

    const PendingOperation operation = m_pendingOperation;

    m_pendingRequestId = 0;
    m_pendingOperation = PendingOperation::None;

    if (!response->success())
    {
        failRun(tr("The emulator rejected an operation while executing '%1'.").arg(m_runName));
        return;
    }

    if (operation == PendingOperation::PowerOn)
    {
        requestPause(true);
        return;
    }

    if (operation == PendingOperation::PauseBeforeLoad)
    {
        loadNextProgram();
        return;
    }

    if (operation == PendingOperation::LoadProgram)
    {
        ++m_nextProgramIndex;
        loadNextProgram();
        return;
    }

    if (operation == PendingOperation::Resume)
    {
        finishRun();
    }
}


void ProjectRunController::requestPowerOn()
{
    if (m_ptrEmulatorController == nullptr)
    {
        failRun(tr("The emulator controller is not available."));
        return;
    }

    m_pendingOperation = PendingOperation::PowerOn;
    m_pendingRequestId = m_ptrEmulatorController->request(new EmulatorRequestPowerOn());

    if (m_pendingRequestId == 0)
        failRun(tr("The emulator could not be started."));
}


void ProjectRunController::requestPause(bool paused)
{
    if (m_ptrEmulatorController == nullptr)
    {
        failRun(tr("The emulator controller is not available."));
        return;
    }

    m_pendingOperation = paused ? PendingOperation::PauseBeforeLoad : PendingOperation::Resume;
    m_pendingRequestId = m_ptrEmulatorController->request(new EmulatorRequestPause(paused));

    if (m_pendingRequestId == 0)
        failRun(tr("The emulator pause request could not be submitted."));
}


void ProjectRunController::loadNextProgram()
{
    if (!m_bRunActive || m_ptrEmulatorController == nullptr)
        return;

    if (m_nextProgramIndex >= m_programs.size())
    {
        requestPause(false);
        return;
    }

    const C64PRGFile &program = m_programs.at(m_nextProgramIndex);

    m_pendingOperation = PendingOperation::LoadProgram;
    m_pendingRequestId = m_ptrEmulatorController->request(
        new EmulatorRequestLoadProgram(program.loadAddress(), program.data()));

    if (m_pendingRequestId == 0)
        failRun(tr("The PRG load request could not be submitted."));
}


void ProjectRunController::finishRun()
{
    m_bRunActive = false;
    m_pendingRequestId = 0;
    m_pendingOperation = PendingOperation::None;
    m_programs.clear();
    m_nextProgramIndex = 0;
    m_runName.clear();
}


void ProjectRunController::failRun(const QString &message)
{
    m_bRunActive = false;
    m_pendingRequestId = 0;
    m_pendingOperation = PendingOperation::None;
    m_programs.clear();
    m_nextProgramIndex = 0;
    m_runName.clear();

    QMessageBox::critical(
        m_ptrDialogParent,
        tr("Run Error"),
        message);
}
