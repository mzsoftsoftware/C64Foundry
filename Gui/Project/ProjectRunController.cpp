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
        stepDescription = tr("EXTRACT_DISK %1 %2")
                              .arg(step.value(), step.fileName());
        break;

    case ProjectRunStepType::LoadPRG:
        stepDescription = tr("LOAD_PRG %1").arg(step.value());
        break;

    case ProjectRunStepType::Run:
        stepDescription = tr("RUN");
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

        const QString diskPath =
            m_ptrProject->buildOutputPath(projectDisk->output());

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

    case ProjectRunStepType::Run:
        m_runKeys.clear();
        m_runKeys.append(C64Key::KeyR);
        m_runKeys.append(C64Key::KeyU);
        m_runKeys.append(C64Key::KeyN);
        m_runKeys.append(C64Key::Return);
        m_runKeyIndex = 0;
        requestRunKeyPress();
        return;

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

    m_bRunActive = false;
    m_pendingRequestId = 0;
    m_pendingIECRequestId = 0;
    m_pendingOperation = PendingOperation::None;

    m_steps.clear();
    m_programs.clear();
    m_currentStepIndex = 0;

    m_runKeys.clear();
    m_runKeyIndex = 0;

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

    m_bRunActive = false;
    m_pendingRequestId = 0;
    m_pendingIECRequestId = 0;
    m_pendingOperation = PendingOperation::None;

    m_steps.clear();
    m_programs.clear();
    m_currentStepIndex = 0;

    m_runKeys.clear();
    m_runKeyIndex = 0;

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
