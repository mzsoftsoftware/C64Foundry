#include "ProjectRunController.h"

#include <QTimer>
#include <QDir>
#include <QSaveFile>
#include <QFileInfo>
#include <QMessageBox>
#include <QSharedPointer>
#include <QPlainTextEdit>

#include "Configuration/C64Configuration.h"
#include "Configuration/ConfigurationManager.h"

#include "Emulator/EmulatorController.h"
#include "Emulator/EmulatorResponse.h"

#include "C64/IO/FoundryControl.h"

#include "C64/IEC/IECDeviceConfiguration.h"
#include "C64/IEC/IECDeviceRequest.h"
#include "C64/IEC/IECFoundryDriveConfiguration.h"
#include "C64/IEC/IECFoundryDiskConfiguration.h"
#include "C64/IEC/IECFoundryDisk.h"
#include "C64/IEC/IECResponse.h"

#include "Gui/Project/ProjectExplorer.h"

#include "Project/Project.h"
#include "Project/ProjectDisk.h"
#include "Project/ProjectExecutable.h"
#include "Project/ProjectRun.h"

#include "Storage/PRG/C64PRGFile.h"


ProjectRunController::ProjectRunController(
    Project *project,
    EmulatorController *emulatorController,
    ConfigurationManager *configurationManager,
    ProjectExplorer *projectExplorer,
    QTabWidget *outputTabWidget,
    QWidget *dialogParent,
    QObject *parent)
    : QObject(parent)
    , m_ptrProject(project)
    , m_ptrEmulatorController(emulatorController)
    , m_ptrConfigurationManager(configurationManager)
    , m_ptrProjectExplorer(projectExplorer)
    , m_ptrOutputTabWidget(outputTabWidget)
    , m_ptrDialogParent(dialogParent)
{
    m_ptrRunKeyTimer = new QTimer(this);
    m_ptrRunKeyTimer->setSingleShot(true);

    connect(m_ptrRunKeyTimer, &QTimer::timeout,
            this, &ProjectRunController::onRunKeyPressTimeout);

    m_ptrWaitTimer = new QTimer(this);
    m_ptrWaitTimer->setSingleShot(true);

    connect(m_ptrWaitTimer, &QTimer::timeout,
            this, &ProjectRunController::onWaitTimeout);

    if (m_ptrOutputTabWidget != nullptr)
    {
        m_ptrRunOutput = new QPlainTextEdit(m_ptrOutputTabWidget);
        m_ptrRunOutput->setReadOnly(true);
        m_ptrRunOutput->setLineWrapMode(QPlainTextEdit::NoWrap);

        m_ptrOutputTabWidget->addTab(m_ptrRunOutput, tr("Run"));
    }

    if (m_ptrEmulatorController != nullptr)
    {
        connect(m_ptrEmulatorController, &EmulatorController::stateChanged,
                this, &ProjectRunController::onEmulatorStateChanged);

        connect(m_ptrEmulatorController, &EmulatorController::requestDone,
                this, &ProjectRunController::onEmulatorRequestDone);

        connect(m_ptrEmulatorController, &EmulatorController::iecRequestDone,
                this, &ProjectRunController::onIECRequestDone);

        connect(m_ptrEmulatorController, &EmulatorController::foundryControlStatusChanged,
                this, &ProjectRunController::onFoundryControlStatusChanged);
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

    if (m_ptrProject == nullptr ||
        m_ptrEmulatorController == nullptr ||
        m_ptrConfigurationManager == nullptr)
    {
        return;
    }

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

    QMap<int, C64PRGFile> programs;

    for (int i = 0; i < projectRun->steps().size(); ++i)
    {
        const ProjectRunStep &step = projectRun->steps().at(i);

        if (step.type() == ProjectRunStepType::LoadDisk)
        {
            const ProjectDisk *projectDisk = m_ptrProject->disk(step.value());

            if (projectDisk == nullptr)
            {
                QMessageBox::critical(
                    m_ptrDialogParent,
                    tr("Run"),
                    tr("The Disk '%1' referenced by the Run configuration does not exist.")
                        .arg(step.value()));

                return;
            }

            const QString diskPath = m_ptrProject->buildOutputPath(projectDisk->output());
            const QFileInfo diskInfo(diskPath);

            if (!diskInfo.isFile() || !diskInfo.isReadable())
            {
                QMessageBox::critical(
                    m_ptrDialogParent,
                    tr("Run"),
                    tr("The Disk image could not be found or read:\n%1").arg(diskPath));

                return;
            }

            quint64 deviceId = 0;

            if (!findDriveConfiguration(step.deviceNumber(), deviceId))
            {
                QMessageBox::critical(
                    m_ptrDialogParent,
                    tr("Run"),
                    tr("No enabled FoundryDrive is configured for IEC device number %1.")
                        .arg(step.deviceNumber()));

                return;
            }
        }
        else if (step.type() == ProjectRunStepType::EjectDisk)
        {
            quint64 deviceId = 0;

            if (!findDriveConfiguration(step.deviceNumber(), deviceId))
            {
                QMessageBox::critical(
                    m_ptrDialogParent,
                    tr("Run"),
                    tr("No enabled FoundryDrive is configured for IEC device number %1.")
                        .arg(step.deviceNumber()));

                return;
            }
        }
        else if (step.type() == ProjectRunStepType::ExtractDisk)
        {
            const ProjectDisk *projectDisk = m_ptrProject->disk(step.value());

            if (projectDisk == nullptr)
            {
                QMessageBox::critical(
                    m_ptrDialogParent,
                    tr("Run"),
                    tr("The Disk '%1' referenced by EXTRACT_DISK does not exist.")
                        .arg(step.value()));

                return;
            }

            const QString diskPath = m_ptrProject->buildOutputPath(projectDisk->output());
            const QFileInfo diskInfo(diskPath);

            if (!diskInfo.isFile() || !diskInfo.isReadable())
            {
                QMessageBox::critical(
                    m_ptrDialogParent,
                    tr("Run"),
                    tr("The Disk image required by EXTRACT_DISK could not be found or read:\n%1")
                        .arg(diskPath));

                return;
            }
        }
        else if (step.type() == ProjectRunStepType::LoadPRG)
        {
            const ProjectExecutable *executable = m_ptrProject->executable(step.value());

            if (executable == nullptr)
            {
                QMessageBox::critical(
                    m_ptrDialogParent,
                    tr("Run"),
                    tr("The Executable '%1' referenced by the Run configuration does not exist.")
                        .arg(step.value()));

                return;
            }

            const QString programPath = m_ptrProject->buildOutputPath(executable->output());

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

            programs.insert(i, program);
        }
    }

    m_runName = runName;
    m_steps = projectRun->steps();
    m_programs = programs;
    m_currentStepIndex = 0;
    m_runKeys.clear();
    m_runKeyIndex = 0;
    m_pendingRequestId = 0;
    m_pendingIECRequestId = 0;
    m_pendingOperation = PendingOperation::None;
    m_bResumeAfterLoad = false;
    m_bRunActive = true;

    if (m_ptrRunOutput != nullptr)
    {
        m_ptrRunOutput->clear();
        m_ptrOutputTabWidget->setCurrentWidget(m_ptrRunOutput);
    }

    appendLog(tr("Run started: %1").arg(m_runName));
    appendLog(QString());

    if (m_emulatorState == Emulator::State::PoweredOff)
    {
        requestPowerOn();
    }
    else if (m_emulatorState == Emulator::State::Paused)
    {
        appendLog(tr("Resuming emulator."));
        requestPause(false, PendingOperation::ResumeAtStart);
    }
    else
    {
        advanceRun();
    }
}

bool ProjectRunController::findDriveConfiguration(const quint8 deviceNumber, quint64 &deviceId) const
{
    if (m_ptrConfigurationManager == nullptr)
        return false;

    const C64Configuration *ptrActiveConfiguration =
        m_ptrConfigurationManager->activeConfiguration();

    if (ptrActiveConfiguration == nullptr)
        return false;

    for (const QSharedPointer<IECDeviceConfiguration> &configuration : ptrActiveConfiguration->iecDevices)
    {
        if (configuration.isNull() ||
            configuration->type() != IECDeviceType::FoundryDrive ||
            !configuration->enabled())
        {
            continue;
        }

        const IECFoundryDriveConfiguration *ptrDriveConfiguration =
            dynamic_cast<const IECFoundryDriveConfiguration *>(configuration.data());

        if (ptrDriveConfiguration == nullptr)
            continue;

        const int slotIndex =
            static_cast<int>(deviceNumber) -
            static_cast<int>(ptrDriveConfiguration->startDeviceNumber());

        if (slotIndex < 0 || slotIndex >= ptrDriveConfiguration->slotCount())
            continue;

        const IECFoundryDiskConfiguration *ptrDiskConfiguration =
            ptrDriveConfiguration->diskConfiguration(slotIndex);

        if (ptrDiskConfiguration == nullptr || !ptrDiskConfiguration->enabled())
            return false;

        deviceId = configuration->id();

        return deviceId != 0;
    }

    return false;
}


void ProjectRunController::advanceRun()
{
    if (!m_bRunActive || m_ptrEmulatorController == nullptr)
        return;

    if (m_currentStepIndex >= m_steps.size())
    {
        finishRun();
        return;
    }

    if (m_emulatorState == Emulator::State::PoweredOff)
    {
        failRun(tr("The emulator was switched off while executing '%1'.").arg(m_runName));
        return;
    }

    const ProjectRunStep &step = m_steps.at(m_currentStepIndex);

    if (step.type() != ProjectRunStepType::Type &&
        step.type() != ProjectRunStepType::WaitFor &&
        step.type() != ProjectRunStepType::Emulator)
    {
        m_bStatusSequenceActive = false;
    }

    QString stepDescription;

    switch (step.type())
    {
    case ProjectRunStepType::ResetHard:
        stepDescription = tr("RESET HARD");
        break;

    case ProjectRunStepType::ResetSoft:
        stepDescription = tr("RESET SOFT");
        break;

    case ProjectRunStepType::LoadDisk:
        stepDescription = tr("LOAD_DISK %1 %2").arg(step.deviceNumber()).arg(step.value());
        break;

    case ProjectRunStepType::EjectDisk:
        stepDescription = tr("EJECT %1").arg(step.deviceNumber());
        break;

    case ProjectRunStepType::ExtractDisk:
        stepDescription = tr("EXTRACT_DISK %1 %2").arg(step.value(), step.fileName());
        break;

    case ProjectRunStepType::LoadPRG:
        stepDescription = tr("LOAD_PRG %1").arg(step.value());
        break;

    case ProjectRunStepType::Type:
        stepDescription = tr("TYPE %1").arg(step.value());

        if (step.enter())
            stepDescription.append(" ENTER");

        break;

    case ProjectRunStepType::WaitFor:
        stepDescription = tr("WAIT FOR %1 TIMEOUT %2")
                              .arg(step.value())
                              .arg(step.timeoutSeconds());
        break;

    case ProjectRunStepType::Emulator:
        stepDescription = tr("EMULATOR %1").arg(step.value());
        break;

    default:
        stepDescription = tr("Unknown operation");
        break;
    }

    appendLog(tr("Step %1/%2: %3")
                  .arg(m_currentStepIndex + 1)
                  .arg(m_steps.size())
                  .arg(stepDescription));

    switch (step.type())
    {
    case ProjectRunStepType::ResetHard:
        submitEmulatorRequest(
            new EmulatorRequestHardReset(),
            PendingOperation::ResetHard);
        return;

    case ProjectRunStepType::ResetSoft:
        submitEmulatorRequest(
            new EmulatorRequestSoftReset(),
            PendingOperation::ResetSoft);
        return;

    case ProjectRunStepType::LoadDisk:
    {
        const ProjectDisk *projectDisk = m_ptrProject->disk(step.value());

        if (projectDisk == nullptr)
        {
            failRun(tr("The Disk '%1' does not exist.").arg(step.value()));
            return;
        }

        quint64 deviceId = 0;

        if (!findDriveConfiguration(step.deviceNumber(), deviceId))
        {
            failRun(tr("No enabled FoundryDrive is configured for IEC device number %1.")
                        .arg(step.deviceNumber()));
            return;
        }

        const QString diskPath = m_ptrProject->buildOutputPath(projectDisk->output());

        m_pendingOperation = PendingOperation::LoadDisk;
        m_pendingIECRequestId = m_ptrEmulatorController->request(
            new IECFoundryDriveInsertImageRequest(
                deviceId,
                step.deviceNumber(),
                diskPath));

        if (m_pendingIECRequestId == 0)
            failRun(tr("The LOAD_DISK request could not be submitted."));

        return;
    }

    case ProjectRunStepType::EjectDisk:
    {
        quint64 deviceId = 0;

        if (!findDriveConfiguration(step.deviceNumber(), deviceId))
        {
            failRun(tr("No enabled FoundryDrive is configured for IEC device number %1.")
                        .arg(step.deviceNumber()));
            return;
        }

        m_pendingOperation = PendingOperation::EjectDisk;
        m_pendingIECRequestId = m_ptrEmulatorController->request(
            new IECFoundryDriveEjectImageRequest(
                deviceId,
                step.deviceNumber()));

        if (m_pendingIECRequestId == 0)
            failRun(tr("The EJECT request could not be submitted."));

        return;
    }

    case ProjectRunStepType::ExtractDisk:
    {
        QString errorMessage;

        if (!extractDiskFile(step, errorMessage))
        {
            failRun(errorMessage);
            return;
        }

        ++m_currentStepIndex;
        advanceRun();
        return;
    }

    case ProjectRunStepType::LoadPRG:
    {
        if (!m_programs.contains(m_currentStepIndex))
        {
            failRun(tr("The PRG file for Executable '%1' was not prepared.")
                        .arg(step.value()));
            return;
        }

        m_currentProgram = m_programs.value(m_currentStepIndex);
        m_bResumeAfterLoad = true;

        if (m_emulatorState == Emulator::State::Running)
        {
            requestPause(true, PendingOperation::PauseForLoad);
        }
        else if (m_emulatorState == Emulator::State::Paused)
        {
            submitEmulatorRequest(
                new EmulatorRequestLoadProgram(
                    m_currentProgram.loadAddress(),
                    m_currentProgram.data(),
                    m_currentProgram.isBasicProgram(),
                    m_currentProgram.basicEndAddress()),
                PendingOperation::LoadProgram);
        }
        else
        {
            failRun(tr("The emulator is not available for LOAD_PRG."));
        }

        return;
    }

    case ProjectRunStepType::Type:
    {
        if (m_emulatorState != Emulator::State::Running)
        {
            failRun(tr("The emulator must be running for TYPE."));
            return;
        }

        m_statusChanges.clear();
        m_bStatusSequenceActive = true;

        if (!buildTypeEvents(step.value(), step.enter(), m_typeEvents))
        {
            failRun(tr("The TYPE operation contains an unsupported character."));
            return;
        }

        m_typeEventIndex = 0;
        requestTypeEvent();
        return;
    }

    case ProjectRunStepType::WaitFor:
        startWaitForStatus(step);
        return;

    case ProjectRunStepType::Emulator:
    {
        if (step.value() == "PAUSE")
        {
            if (m_emulatorState == Emulator::State::Running)
            {
                requestPause(true, PendingOperation::EmulatorControl);
            }
            else if (m_emulatorState == Emulator::State::Paused)
            {
                ++m_currentStepIndex;
                advanceRun();
            }
            else
            {
                failRun(tr("The emulator is not available for EMULATOR PAUSE."));
            }

            return;
        }

        if (step.value() == "RESUME")
        {
            if (m_emulatorState == Emulator::State::Paused)
            {
                requestPause(false, PendingOperation::EmulatorControl);
            }
            else if (m_emulatorState == Emulator::State::Running)
            {
                ++m_currentStepIndex;
                advanceRun();
            }
            else
            {
                failRun(tr("The emulator is not available for EMULATOR RESUME."));
            }

            return;
        }

        quint8 speed = FoundryControl::SpeedNormal;

        if (step.value() == "SPEED HALF")
            speed = 0x01;
        else if (step.value() == "SPEED NORMAL")
            speed = 0x02;
        else if (step.value() == "SPEED 2X")
            speed = 0x03;
        else if (step.value() == "SPEED 3X")
            speed = 0x04;
        else if (step.value() == "SPEED 4X")
            speed = 0x05;
        else if (step.value() == "SPEED 5X")
            speed = 0x06;
        else if (step.value() == "SPEED 6X")
            speed = 0x07;
        else if (step.value() == "SPEED 7X")
            speed = 0x08;
        else if (step.value() == "SPEED 8X")
            speed = 0x09;
        else if (step.value() == "SPEED WARP")
            speed = FoundryControl::SpeedWarp;
        else
        {
            failRun(tr("The EMULATOR command is invalid."));
            return;
        }

        submitEmulatorRequest(
            new EmulatorRequestSetSpeed(speed),
            PendingOperation::EmulatorControl);
        return;
    }

    default:
        failRun(tr("The Run configuration contains an unknown operation."));
        return;
    }
}

void ProjectRunController::submitEmulatorRequest(EmulatorRequest *request, PendingOperation operation)
{
    if (request == nullptr || m_ptrEmulatorController == nullptr)
    {
        delete request;
        failRun(tr("The emulator request could not be created."));
        return;
    }

    m_pendingOperation = operation;
    m_pendingRequestId = m_ptrEmulatorController->request(request);

    if (m_pendingRequestId == 0)
        failRun(tr("The emulator request could not be submitted."));
}



void ProjectRunController::requestPowerOn()
{
    appendLog(tr("Power ON (implicit)."));

    submitEmulatorRequest(
        new EmulatorRequestPowerOn(),
        PendingOperation::PowerOn);
}


void ProjectRunController::requestPause(const bool paused, PendingOperation operation)
{
    submitEmulatorRequest(
        new EmulatorRequestPause(paused),
        operation);
}


void ProjectRunController::requestRunKeyPress()
{
    if (!m_bRunActive ||
        m_runKeyIndex < 0 ||
        m_runKeyIndex >= m_runKeys.size())
    {
        failRun(tr("The RUN keyboard sequence is invalid."));
        return;
    }

    const InputEvent event = {
        InputEventType::KeyPress,
        m_runKeys.at(m_runKeyIndex)
    };

    submitEmulatorRequest(
        new EmulatorRequestInput(event),
        PendingOperation::RunKeyPress);
}


void ProjectRunController::requestRunKeyRelease()
{
    if (!m_bRunActive ||
        m_runKeyIndex < 0 ||
        m_runKeyIndex >= m_runKeys.size())
    {
        failRun(tr("The RUN keyboard sequence is invalid."));
        return;
    }

    const InputEvent event = {
        InputEventType::KeyRelease,
        m_runKeys.at(m_runKeyIndex)
    };

    submitEmulatorRequest(
        new EmulatorRequestInput(event),
        PendingOperation::RunKeyRelease);
}


void ProjectRunController::onEmulatorStateChanged(Emulator::State state)
{
    m_emulatorState = state;

    if (m_bRunActive && state == Emulator::State::PoweredOff)
        failRun(tr("The emulator was switched off while executing '%1'.").arg(m_runName));
}

void ProjectRunController::onEmulatorRequestDone(QSharedPointer<EmulatorResponse> response)
{
    if (response.isNull() ||
        !m_bRunActive ||
        m_pendingRequestId == 0 ||
        response->id() != m_pendingRequestId)
    {
        return;
    }

    const PendingOperation operation = m_pendingOperation;

    m_pendingRequestId = 0;
    m_pendingOperation = PendingOperation::None;

    if (!response->success())
    {
        failRun(tr("The emulator rejected an operation while executing '%1'.").arg(m_runName));
        return;
    }

    switch (operation)
    {
    case PendingOperation::PowerOn:
        if (m_ptrRunKeyTimer == nullptr)
        {
            failRun(tr("The Run timer is not available."));
            return;
        }

        m_pendingOperation = PendingOperation::WaitAfterPowerOn;
        m_ptrRunKeyTimer->start(5000);
        return;

    case PendingOperation::ResumeAtStart:
        advanceRun();
        return;

    case PendingOperation::ResetHard:
    case PendingOperation::ResetSoft:
        ++m_currentStepIndex;

        if (m_ptrRunKeyTimer == nullptr)
        {
            failRun(tr("The Run timer is not available."));
            return;
        }

        m_pendingOperation = PendingOperation::WaitAfterReset;
        m_ptrRunKeyTimer->start(5000);
        return;

    case PendingOperation::PauseForLoad:
        submitEmulatorRequest(
            new EmulatorRequestLoadProgram(
                m_currentProgram.loadAddress(),
                m_currentProgram.data(),
                m_currentProgram.isBasicProgram(),
                m_currentProgram.basicEndAddress()),
            PendingOperation::LoadProgram);
        return;

    case PendingOperation::LoadProgram:
        if (m_bResumeAfterLoad)
        {
            requestPause(false, PendingOperation::ResumeAfterLoad);
        }
        else
        {
            ++m_currentStepIndex;
            advanceRun();
        }
        return;

    case PendingOperation::ResumeAfterLoad:
        m_bResumeAfterLoad = false;
        ++m_currentStepIndex;
        advanceRun();
        return;

    case PendingOperation::RunKeyPress:
        if (m_ptrRunKeyTimer == nullptr)
        {
            failRun(tr("The RUN keyboard timer is not available."));
            return;
        }

        m_ptrRunKeyTimer->start(50);
        return;

    case PendingOperation::RunKeyRelease:
        ++m_runKeyIndex;

        if (m_runKeyIndex < m_runKeys.size())
        {
            requestRunKeyPress();
        }
        else
        {
            m_runKeys.clear();
            m_runKeyIndex = 0;
            ++m_currentStepIndex;
            advanceRun();
        }

        return;

    case PendingOperation::TypeEvent:
        if (m_ptrRunKeyTimer == nullptr)
        {
            failRun(tr("The TYPE keyboard timer is not available."));
            return;
        }

        m_pendingOperation = PendingOperation::TypeEventDelay;
        m_ptrRunKeyTimer->start(50);
        return;

    case PendingOperation::EmulatorControl:
        ++m_currentStepIndex;
        advanceRun();
        return;

    default:
        failRun(tr("The emulator returned an unexpected response while executing '%1'.").arg(m_runName));
        return;
    }
}

void ProjectRunController::onIECRequestDone(QSharedPointer<IECResponse> response)
{
    if (response.isNull() ||
        !m_bRunActive ||
        m_pendingIECRequestId == 0 ||
        response->requestId() != m_pendingIECRequestId)
    {
        return;
    }

    const PendingOperation operation = m_pendingOperation;

    m_pendingIECRequestId = 0;
    m_pendingOperation = PendingOperation::None;

    if (!response->success())
    {
        const IECFoundryDriveResponse *ptrDriveResponse =
            dynamic_cast<const IECFoundryDriveResponse *>(response.data());

        QString errorMessage;

        if (ptrDriveResponse != nullptr)
            errorMessage = ptrDriveResponse->errorMessage();

        if (errorMessage.isEmpty())
        {
            if (operation == PendingOperation::EjectDisk)
                errorMessage = tr("The IEC device rejected EJECT.");
            else
                errorMessage = tr("The IEC device rejected LOAD_DISK.");
        }

        failRun(tr("%1\n\n%2")
                    .arg(operation == PendingOperation::EjectDisk
                             ? tr("EJECT failed while executing '%1'.").arg(m_runName)
                             : tr("LOAD_DISK failed while executing '%1'.").arg(m_runName),
                         errorMessage));
        return;
    }

    if (operation == PendingOperation::EjectDisk)
        appendLog(tr("Disk ejected successfully from IEC device %1.")
                      .arg(m_steps.at(m_currentStepIndex).deviceNumber()));

    ++m_currentStepIndex;
    advanceRun();
}

void ProjectRunController::finishRun()
{
    appendLog(QString());
    appendLog(tr("Run completed successfully."));
    appendLog(QString());

    if (m_ptrRunKeyTimer != nullptr)
        m_ptrRunKeyTimer->stop();

    if (m_ptrWaitTimer != nullptr)
        m_ptrWaitTimer->stop();

    m_bRunActive = false;
    m_pendingRequestId = 0;
    m_pendingIECRequestId = 0;
    m_pendingOperation = PendingOperation::None;

    m_steps.clear();
    m_programs.clear();
    m_currentStepIndex = 0;

    m_runKeys.clear();
    m_runKeyIndex = 0;

    m_typeEvents.clear();
    m_typeEventIndex = 0;

    m_statusChanges.clear();
    m_waitExpectedStatus = FoundryControl::StatusReady;
    m_waitExpectedStatusName.clear();
    m_waitTimeoutSeconds = 0;
    m_bStatusSequenceActive = false;

    m_runName.clear();
    m_bResumeAfterLoad = false;
}

void ProjectRunController::failRun(const QString &message)
{
    appendLog(QString());
    appendLog(tr("Run failed: %1").arg(message));
    appendLog(QString());

    if (m_ptrRunKeyTimer != nullptr)
        m_ptrRunKeyTimer->stop();

    if (m_ptrWaitTimer != nullptr)
        m_ptrWaitTimer->stop();

    m_bRunActive = false;
    m_pendingRequestId = 0;
    m_pendingIECRequestId = 0;
    m_pendingOperation = PendingOperation::None;

    m_steps.clear();
    m_programs.clear();
    m_currentStepIndex = 0;

    m_runKeys.clear();
    m_runKeyIndex = 0;

    m_typeEvents.clear();
    m_typeEventIndex = 0;

    m_statusChanges.clear();
    m_waitExpectedStatus = FoundryControl::StatusReady;
    m_waitExpectedStatusName.clear();
    m_waitTimeoutSeconds = 0;
    m_bStatusSequenceActive = false;

    m_runName.clear();
    m_bResumeAfterLoad = false;

    QMessageBox::critical(
        m_ptrDialogParent,
        tr("Run Error"),
        message);
}

void ProjectRunController::onRunKeyPressTimeout()
{
    if (!m_bRunActive)
        return;

    if (m_pendingOperation == PendingOperation::WaitAfterPowerOn ||
        m_pendingOperation == PendingOperation::WaitAfterReset)
    {
        m_pendingOperation = PendingOperation::None;
        advanceRun();
        return;
    }

    if (m_pendingOperation == PendingOperation::TypeEventDelay)
    {
        m_pendingOperation = PendingOperation::None;
        ++m_typeEventIndex;

        if (m_typeEventIndex < m_typeEvents.size())
        {
            requestTypeEvent();
        }
        else
        {
            m_typeEvents.clear();
            m_typeEventIndex = 0;
            ++m_currentStepIndex;
            advanceRun();
        }

        return;
    }

    requestRunKeyRelease();
}

void ProjectRunController::appendLog(const QString &message)
{
    if (m_ptrRunOutput == nullptr)
        return;

    m_ptrRunOutput->appendPlainText(message);
}

bool ProjectRunController::extractDiskFile(const ProjectRunStep &step, QString &errorMessage)
{
    errorMessage.clear();

    if (m_ptrProject == nullptr)
    {
        errorMessage = tr("No project is available for EXTRACT_DISK.");
        return false;
    }

    const ProjectDisk *projectDisk = m_ptrProject->disk(step.value());

    if (projectDisk == nullptr)
    {
        errorMessage = tr("The Disk '%1' does not exist.").arg(step.value());
        return false;
    }

    if (step.fileName().isEmpty() ||
        step.fileName().contains('/') ||
        step.fileName().contains('\\'))
    {
        errorMessage = tr("EXTRACT_DISK requires a filename without a directory path.");
        return false;
    }

    const QFileInfo hostFileInfo(step.fileName());
    const QString suffix = hostFileInfo.suffix().toLower();
    const QString diskFileName = hostFileInfo.completeBaseName();

    quint8 expectedFileType = 0;

    if (suffix == QStringLiteral("seq"))
    {
        expectedFileType = 1;
    }
    else if (suffix == QStringLiteral("prg"))
    {
        expectedFileType = 2;
    }
    else
    {
        errorMessage = tr("EXTRACT_DISK supports only .seq and .prg files: %1")
        .arg(step.fileName());
        return false;
    }

    if (diskFileName.isEmpty() ||
        diskFileName.size() > 16 ||
        QString::fromLatin1(diskFileName.toLatin1()) != diskFileName)
    {
        errorMessage = tr("The disk filename is invalid or exceeds the 16-character C64 filename limit: %1")
        .arg(step.fileName());
        return false;
    }

    const QString diskPath =
        m_ptrProject->buildOutputPath(projectDisk->output());

    IECFoundryDiskConfiguration diskConfiguration;
    diskConfiguration.setEnabled(true);
    diskConfiguration.setImageFileName(diskPath);

    IECFoundryDisk disk(diskConfiguration);

    if (!disk.imageValid())
    {
        errorMessage = tr("The Disk image could not be opened:\n%1\n\n%2")
        .arg(diskPath, disk.lastError());
        return false;
    }

    QByteArray fileData;

    if (!disk.readFileData(
            diskFileName.toLatin1(),
            expectedFileType,
            fileData))
    {
        errorMessage = tr("Could not extract '%1' from Disk '%2':\n%3")
        .arg(step.fileName(), step.value(), disk.lastError());
        return false;
    }

    const QString targetDirectory =
        QDir(m_ptrProject->projectDirectory()).absoluteFilePath(step.path());

    QDir directory;

    if (!directory.mkpath(targetDirectory))
    {
        errorMessage = tr("The EXTRACT_DISK destination directory could not be created:\n%1")
        .arg(targetDirectory);
        return false;
    }

    const QString targetFilePath =
        QDir(targetDirectory).filePath(step.fileName());

    QSaveFile outputFile(targetFilePath);

    if (!outputFile.open(QIODevice::WriteOnly))
    {
        errorMessage = tr("The extracted file could not be opened for writing:\n%1\n\n%2")
        .arg(targetFilePath, outputFile.errorString());
        return false;
    }

    if (outputFile.write(fileData) != fileData.size())
    {
        errorMessage = tr("The extracted file could not be completely written:\n%1\n\n%2")
        .arg(targetFilePath, outputFile.errorString());
        outputFile.cancelWriting();
        return false;
    }

    if (!outputFile.commit())
    {
        errorMessage = tr("The extracted file could not be saved:\n%1\n\n%2")
        .arg(targetFilePath, outputFile.errorString());
        return false;
    }

    appendLog(tr("Extracted %1 from %2 to %3 (%4 bytes).")
                  .arg(step.fileName(), step.value(), targetFilePath)
                  .arg(fileData.size()));

    return true;
}

void ProjectRunController::appendTypeKeyEvents(QList<InputEvent> &events, C64Key key) const
{
    events.append(InputEvent{InputEventType::KeyPress, key});
    events.append(InputEvent{InputEventType::KeyRelease, key});
}

bool ProjectRunController::buildTypeEvents(const QString &text, bool enter, QList<InputEvent> &events) const
{
    events.clear();

    for (int i = 0; i < text.size(); ++i)
    {
        const QChar character = text.at(i);
        C64Key key = C64Key::Space;
        bool keyAvailable = true;

        switch (character.unicode())
        {
        case 'A': key = C64Key::KeyA; break;
        case 'B': key = C64Key::KeyB; break;
        case 'C': key = C64Key::KeyC; break;
        case 'D': key = C64Key::KeyD; break;
        case 'E': key = C64Key::KeyE; break;
        case 'F': key = C64Key::KeyF; break;
        case 'G': key = C64Key::KeyG; break;
        case 'H': key = C64Key::KeyH; break;
        case 'I': key = C64Key::KeyI; break;
        case 'J': key = C64Key::KeyJ; break;
        case 'K': key = C64Key::KeyK; break;
        case 'L': key = C64Key::KeyL; break;
        case 'M': key = C64Key::KeyM; break;
        case 'N': key = C64Key::KeyN; break;
        case 'O': key = C64Key::KeyO; break;
        case 'P': key = C64Key::KeyP; break;
        case 'Q': key = C64Key::KeyQ; break;
        case 'R': key = C64Key::KeyR; break;
        case 'S': key = C64Key::KeyS; break;
        case 'T': key = C64Key::KeyT; break;
        case 'U': key = C64Key::KeyU; break;
        case 'V': key = C64Key::KeyV; break;
        case 'W': key = C64Key::KeyW; break;
        case 'X': key = C64Key::KeyX; break;
        case 'Y': key = C64Key::KeyY; break;
        case 'Z': key = C64Key::KeyZ; break;

        case '0': key = C64Key::Key0; break;
        case '1': key = C64Key::Key1; break;
        case '2': key = C64Key::Key2; break;
        case '3': key = C64Key::Key3; break;
        case '4': key = C64Key::Key4; break;
        case '5': key = C64Key::Key5; break;
        case '6': key = C64Key::Key6; break;
        case '7': key = C64Key::Key7; break;
        case '8': key = C64Key::Key8; break;
        case '9': key = C64Key::Key9; break;

        case ' ': key = C64Key::Space; break;
        case ':': key = C64Key::Colon; break;
        case '@': key = C64Key::At; break;
        case ',': key = C64Key::Comma; break;
        case '.': key = C64Key::Period; break;

        case '"':
            events.append(InputEvent{InputEventType::KeyPress, C64Key::LeftShift});
            events.append(InputEvent{InputEventType::KeyPress, C64Key::Key2});
            events.append(InputEvent{InputEventType::KeyRelease, C64Key::Key2});
            events.append(InputEvent{InputEventType::KeyRelease, C64Key::LeftShift});
            keyAvailable = false;
            break;

        default:
            return false;
        }

        if (keyAvailable)
            appendTypeKeyEvents(events, key);
    }

    if (enter)
        appendTypeKeyEvents(events, C64Key::Return);

    return !events.isEmpty();
}

void ProjectRunController::requestTypeEvent()
{
    if (!m_bRunActive ||
        m_typeEventIndex < 0 ||
        m_typeEventIndex >= m_typeEvents.size())
    {
        failRun(tr("The TYPE keyboard sequence is invalid."));
        return;
    }

    const InputEvent event = m_typeEvents.at(m_typeEventIndex);

    submitEmulatorRequest(
        new EmulatorRequestInput(event),
        PendingOperation::TypeEvent);
}

void ProjectRunController::startWaitForStatus(const ProjectRunStep &step)
{
    if (step.timeoutSeconds() <= 0 || step.timeoutSeconds() > 1800)
    {
        failRun(tr("The WAIT timeout must be between 1 and 1800 seconds."));
        return;
    }

    const C64Configuration *activeConfiguration =
        m_ptrConfigurationManager != nullptr
            ? m_ptrConfigurationManager->activeConfiguration()
            : nullptr;

    if (activeConfiguration == nullptr)
    {
        failRun(tr("The active C64 configuration is not available."));
        return;
    }

    bool foundryControlEnabled = false;

    for (int i = 0; i < activeConfiguration->ioDevices.size(); ++i)
    {
        const QSharedPointer<C64IODeviceConfiguration> &configuration =
            activeConfiguration->ioDevices.at(i);

        if (!configuration.isNull() &&
            configuration->type() == C64IODeviceType::FoundryControl &&
            configuration->enabled())
        {
            foundryControlEnabled = true;
            break;
        }
    }

    if (!foundryControlEnabled)
    {
        failRun(tr("FoundryControl must be enabled to use WAIT FOR."));
        return;
    }

    if (!m_bStatusSequenceActive)
    {
        m_statusChanges.clear();
        m_bStatusSequenceActive = true;
    }

    m_waitExpectedStatusName = step.value();
    m_waitTimeoutSeconds = step.timeoutSeconds();

    if (step.value() == "READY")
        m_waitExpectedStatus = FoundryControl::StatusReady;
    else if (step.value() == "RUNNING")
        m_waitExpectedStatus = FoundryControl::StatusRunning;
    else if (step.value() == "DONE")
        m_waitExpectedStatus = FoundryControl::StatusDone;
    else if (step.value() == "ERROR")
        m_waitExpectedStatus = FoundryControl::StatusError;
    else if (step.value() == "USER_EVENT_1")
        m_waitExpectedStatus = FoundryControl::StatusUserEvent1;
    else if (step.value() == "USER_EVENT_2")
        m_waitExpectedStatus = FoundryControl::StatusUserEvent2;
    else if (step.value() == "USER_EVENT_3")
        m_waitExpectedStatus = FoundryControl::StatusUserEvent3;
    else if (step.value() == "USER_EVENT_4")
        m_waitExpectedStatus = FoundryControl::StatusUserEvent4;
    else if (step.value() == "USER_EVENT_5")
        m_waitExpectedStatus = FoundryControl::StatusUserEvent5;
    else
    {
        failRun(tr("The WAIT FOR status '%1' is invalid.").arg(step.value()));
        return;
    }

    if (m_ptrWaitTimer == nullptr)
    {
        failRun(tr("The WAIT timer is not available."));
        return;
    }

    m_pendingOperation = PendingOperation::WaitForStatus;

    if (!m_statusChanges.isEmpty())
    {
        const quint8 status = m_statusChanges.dequeue();
        processWaitStatus(status);
        return;
    }

    m_ptrWaitTimer->start(m_waitTimeoutSeconds * 1000);
}

void ProjectRunController::processWaitStatus(quint8 status)
{
    if (!m_bRunActive || m_pendingOperation != PendingOperation::WaitForStatus)
        return;

    if (m_ptrWaitTimer != nullptr)
        m_ptrWaitTimer->stop();

    m_pendingOperation = PendingOperation::None;

    if (status != m_waitExpectedStatus)
    {
        failRun(
            tr("WAIT FOR %1 received unexpected FoundryControl status %2.")
                .arg(m_waitExpectedStatusName)
                .arg(status));
        return;
    }

    appendLog(tr("FoundryControl status: %1.")
                  .arg(m_waitExpectedStatusName));

    ++m_currentStepIndex;
    advanceRun();
}

void ProjectRunController::onFoundryControlStatusChanged(quint8 status)
{
    if (!m_bRunActive)
        return;

    m_statusChanges.enqueue(status);

    if (m_pendingOperation == PendingOperation::WaitForStatus && !m_statusChanges.isEmpty())
    {
        const quint8 nextStatus = m_statusChanges.dequeue();
        processWaitStatus(nextStatus);
    }
}

void ProjectRunController::onWaitTimeout()
{
    if (!m_bRunActive || m_pendingOperation != PendingOperation::WaitForStatus)
        return;

    m_pendingOperation = PendingOperation::None;

    failRun(
        tr("WAIT FOR %1 timed out after %2 seconds.")
            .arg(m_waitExpectedStatusName)
            .arg(m_waitTimeoutSeconds));
}
