#include "ProjectBuildController.h"

#include <QAction>
#include <QDir>
#include <QFileInfo>
#include <QInputDialog>
#include <QPlainTextEdit>
#include <QTabWidget>

#include "Language/LanguagePlugin.h"
#include "Language/LanguagePluginManager.h"
#include "ProjectExplorer.h"
#include "Project/Project.h"
#include "Project/ProjectExecutable.h"
#include "Project/ProjectSource.h"
#include "Gui/Project/ProjectEditorController.h"
#include "C64/IEC/IECFoundryDisk.h"
#include "Project/ProjectDisk.h"



ProjectBuildController::ProjectBuildController(
    Project *project,
    LanguagePluginManager *languagePluginManager,
    ProjectEditorController *projectEditorController,
    ProjectExplorer *projectExplorer,
    QAction *buildAction,
    QAction *rebuildAction,
    QAction *cancelBuildAction,
    QTabWidget *outputTabWidget,
    QWidget *dialogParent,
    QObject *parent)
    : QObject(parent)
    , m_ptrProject(project)
    , m_ptrLanguagePluginManager(languagePluginManager)
    , m_ptrProjectEditorController(projectEditorController)
    , m_ptrBuildAction(buildAction)
    , m_ptrRebuildAction(rebuildAction)
    , m_ptrCancelBuildAction(cancelBuildAction)
    , m_ptrOutputTabWidget(outputTabWidget)
    , m_ptrDialogParent(dialogParent)
{
    if (m_ptrOutputTabWidget != nullptr)
    {
        while (m_ptrOutputTabWidget->count() > 0)
        {
            QWidget *page = m_ptrOutputTabWidget->widget(0);
            m_ptrOutputTabWidget->removeTab(0);
            delete page;
        }

        m_ptrBuildOutput = new QPlainTextEdit(m_ptrOutputTabWidget);
        m_ptrBuildOutput->setReadOnly(true);
        m_ptrBuildOutput->setLineWrapMode(QPlainTextEdit::NoWrap);

        m_ptrIssuesOutput = new QPlainTextEdit(m_ptrOutputTabWidget);
        m_ptrIssuesOutput->setReadOnly(true);
        m_ptrIssuesOutput->setLineWrapMode(QPlainTextEdit::NoWrap);

        m_ptrOutputTabWidget->addTab(m_ptrBuildOutput, tr("Build"));
        m_ptrOutputTabWidget->addTab(m_ptrIssuesOutput, tr("Issues"));
    }

    if (m_ptrBuildAction != nullptr)
        connect(m_ptrBuildAction, &QAction::triggered, this, &ProjectBuildController::onBuildTriggered);

    if (m_ptrRebuildAction != nullptr)
        connect(m_ptrRebuildAction, &QAction::triggered, this, &ProjectBuildController::onBuildTriggered);

    if (projectExplorer != nullptr)
    {
        connect(projectExplorer, &ProjectExplorer::buildRequested, this, &ProjectBuildController::buildExecutable);
        connect(projectExplorer, &ProjectExplorer::diskBuildRequested, this, &ProjectBuildController::buildDisk);
        connect(projectExplorer, &ProjectExplorer::buildAllRequested, this, &ProjectBuildController::buildAll);
    }

    if (m_ptrCancelBuildAction != nullptr)
        m_ptrCancelBuildAction->setEnabled(false);

    setProjectAvailable(false);
}


void ProjectBuildController::setProjectAvailable(bool available)
{
    const bool canBuild = available && m_ptrProject != nullptr && (!m_ptrProject->executables().isEmpty() || !m_ptrProject->disks().isEmpty());

    if (m_ptrBuildAction != nullptr)
        m_ptrBuildAction->setEnabled(canBuild);

    if (m_ptrRebuildAction != nullptr)
        m_ptrRebuildAction->setEnabled(canBuild);
}


void ProjectBuildController::onBuildTriggered()
{
    buildAll();
}


void ProjectBuildController::appendError(const QString &message)
{
    if (m_ptrBuildOutput != nullptr)
        m_ptrBuildOutput->appendPlainText(QString("ERROR: %1").arg(message));

    if (m_ptrIssuesOutput != nullptr)
        m_ptrIssuesOutput->appendPlainText(QString("ERROR: %1").arg(message));

    if (m_ptrOutputTabWidget != nullptr)
        m_ptrOutputTabWidget->setCurrentWidget(m_ptrIssuesOutput);
}


void ProjectBuildController::buildExecutable(const QString &requestedExecutableName)
{
    if (m_ptrProject == nullptr || m_ptrProject->projectFilePath().isEmpty())
        return;

    if (m_ptrOutputTabWidget == nullptr || m_ptrBuildOutput == nullptr || m_ptrIssuesOutput == nullptr)
        return;

    m_ptrBuildOutput->clear();
    m_ptrIssuesOutput->clear();
    m_ptrOutputTabWidget->setCurrentWidget(m_ptrBuildOutput);

    const QString projectDirectory = m_ptrProject->projectDirectory();

    if (projectDirectory.isEmpty() || !QDir(projectDirectory).exists())
    {
        appendError(tr("The project directory does not exist."));
        return;
    }

    if (m_ptrProject->executables().isEmpty())
    {
        appendError(tr("The project does not contain any executables."));
        return;
    }

    QStringList executableNames;

    for (int i = 0; i < m_ptrProject->executables().size(); ++i)
        executableNames.append(m_ptrProject->executables().at(i).name());

    QString executableName = requestedExecutableName;

    if (executableName.isEmpty())
    {
        if (executableNames.size() == 1)
        {
            executableName = executableNames.first();
        }
        else
        {
            bool accepted = false;

            executableName = QInputDialog::getItem(
                m_ptrDialogParent,
                tr("Build Executable"),
                tr("Select the executable to build:"),
                executableNames,
                0,
                false,
                &accepted);

            if (!accepted || executableName.isEmpty())
                return;
        }
    }
    else if (!executableNames.contains(executableName))
    {
        appendError(tr("The selected executable '%1' does not exist in the project.").arg(executableName));
        return;
    }

    if (m_ptrProjectEditorController == nullptr || !m_ptrProjectEditorController->maybeSaveAllSourceFiles())
    {
        appendError(tr("The build was cancelled because source files could not be saved."));
        return;
    }

    m_ptrBuildOutput->appendPlainText(tr("Build started."));
    m_ptrBuildOutput->appendPlainText(QString());

    if (buildExecutableInternal(executableName))
        m_ptrBuildOutput->appendPlainText(tr("Build succeeded."));
    else
    {
        m_ptrBuildOutput->appendPlainText(tr("Build failed."));
        m_ptrOutputTabWidget->setCurrentWidget(m_ptrIssuesOutput);
    }
}

bool ProjectBuildController::buildDiskImage(const QString &diskName)
{
    if (m_ptrProject == nullptr)
    {
        appendError(tr("No project is available."));
        return false;
    }

    const ProjectDisk *projectDisk = m_ptrProject->disk(diskName);

    if (projectDisk == nullptr)
    {
        appendError(tr("The selected disk '%1' does not exist in the project.").arg(diskName));
        return false;
    }

    const QString projectDirectory = m_ptrProject->projectDirectory();

    if (projectDirectory.isEmpty() || !QDir(projectDirectory).exists())
    {
        appendError(tr("The project directory does not exist."));
        return false;
    }

    const QString outputPath = m_ptrProject->buildOutputPath(projectDisk->output());

    if (outputPath.isEmpty())
    {
        appendError(tr("The output path for disk '%1' is invalid.").arg(diskName));
        return false;
    }

    const QString outputDirectory = QFileInfo(outputPath).absolutePath();

    if (!QDir().mkpath(outputDirectory))
    {
        appendError(tr("The output directory for disk '%1' could not be created: %2").arg(diskName, outputDirectory));
        return false;
    }

    const QByteArray diskNameBytes = diskName.toLatin1();

    if (diskNameBytes.isEmpty() || QString::fromLatin1(diskNameBytes) != diskName)
    {
        appendError(tr("The disk name '%1' cannot be represented in the C64 disk format.").arg(diskName));
        return false;
    }

    IECFoundryDiskConfiguration configuration;
    IECFoundryDisk disk(configuration);

    m_ptrBuildOutput->appendPlainText(tr("Building disk: %1").arg(diskName));
    m_ptrBuildOutput->appendPlainText(tr("Output: %1").arg(outputPath));

    if (!disk.createImage(outputPath, diskNameBytes, QByteArrayLiteral("00")))
    {
        appendError(tr("The disk image could not be created: %1").arg(disk.lastError()));
        return false;
    }

    for (int i = 0; i < projectDisk->executables().size(); ++i)
    {
        const QString executableName = projectDisk->executables().at(i);
        const ProjectExecutable *projectExecutable = m_ptrProject->executable(executableName);

        if (projectExecutable == nullptr)
        {
            appendError(tr("Disk '%1' references the unknown executable '%2'.").arg(diskName, executableName));
            return false;
        }

        const QString executablePath = m_ptrProject->buildOutputPath(projectExecutable->output());
        const QFileInfo executableInfo(executablePath);

        if (!executableInfo.exists() || !executableInfo.isFile())
        {
            appendError(tr("The executable '%1' has not been built or its output file is missing: %2").arg(executableName, executablePath));
            return false;
        }

        m_ptrBuildOutput->appendPlainText(tr("Adding PRG: %1").arg(executableInfo.fileName()));

        if (!disk.addHostFile(executablePath, true))
        {
            appendError(tr("The executable '%1' could not be added to the disk: %2").arg(executableName, disk.lastError()));
            return false;
        }
    }

    for (int i = 0; i < projectDisk->files().size(); ++i)
    {
        const QString relativeFilePath = projectDisk->files().at(i);
        const QString filePath = QDir(projectDirectory).absoluteFilePath(relativeFilePath);
        const QFileInfo fileInfo(filePath);

        if (!fileInfo.exists() || !fileInfo.isFile())
        {
            appendError(tr("The disk file does not exist or is not a regular file: %1").arg(filePath));
            return false;
        }

        const bool programFile = fileInfo.suffix().compare(QStringLiteral("prg"), Qt::CaseInsensitive) == 0;

        m_ptrBuildOutput->appendPlainText(
            tr("Adding %1: %2")
                .arg(programFile ? QStringLiteral("PRG") : QStringLiteral("SEQ"), fileInfo.fileName()));

        if (!disk.addHostFile(filePath, programFile))
        {
            appendError(tr("The file '%1' could not be added to the disk: %2").arg(fileInfo.fileName(), disk.lastError()));
            return false;
        }
    }

    if (!disk.saveImage())
    {
        appendError(tr("The disk image could not be saved: %1").arg(disk.lastError()));
        return false;
    }

    m_ptrBuildOutput->appendPlainText(tr("Disk image created successfully."));
    m_ptrBuildOutput->appendPlainText(QString());

    return true;
}


void ProjectBuildController::buildDisk(const QString &diskName)
{
    if (m_ptrProject == nullptr || m_ptrProject->projectFilePath().isEmpty())
        return;

    if (m_ptrOutputTabWidget == nullptr || m_ptrBuildOutput == nullptr || m_ptrIssuesOutput == nullptr)
        return;

    m_ptrBuildOutput->clear();
    m_ptrIssuesOutput->clear();
    m_ptrOutputTabWidget->setCurrentWidget(m_ptrBuildOutput);

    if (m_ptrProjectEditorController == nullptr || !m_ptrProjectEditorController->maybeSaveAllSourceFiles())
    {
        appendError(tr("The build was cancelled because source files could not be saved."));
        return;
    }

    const ProjectDisk *projectDisk = m_ptrProject->disk(diskName);

    if (projectDisk == nullptr)
    {
        appendError(tr("The selected disk '%1' does not exist in the project.").arg(diskName));
        return;
    }

    m_ptrBuildOutput->appendPlainText(tr("Building disk: %1").arg(diskName));
    m_ptrBuildOutput->appendPlainText(QString());

    for (int i = 0; i < projectDisk->executables().size(); ++i)
    {
        const QString executableName = projectDisk->executables().at(i);

        m_ptrBuildOutput->appendPlainText(tr("Building required executable: %1").arg(executableName));

        if (!buildExecutableInternal(executableName))
        {
            appendError(tr("Disk build cancelled because executable '%1' could not be built.").arg(executableName));
            m_ptrBuildOutput->appendPlainText(tr("Disk build failed."));
            m_ptrOutputTabWidget->setCurrentWidget(m_ptrIssuesOutput);
            return;
        }

        m_ptrBuildOutput->appendPlainText(QString());
    }

    if (!buildDiskImage(diskName))
    {
        m_ptrBuildOutput->appendPlainText(tr("Disk build failed."));
        m_ptrOutputTabWidget->setCurrentWidget(m_ptrIssuesOutput);
        return;
    }

    m_ptrBuildOutput->appendPlainText(tr("Disk build succeeded."));
}


void ProjectBuildController::buildAll()
{
    if (m_ptrProject == nullptr || m_ptrProject->projectFilePath().isEmpty())
        return;

    if (m_ptrOutputTabWidget == nullptr || m_ptrBuildOutput == nullptr || m_ptrIssuesOutput == nullptr)
        return;

    m_ptrBuildOutput->clear();
    m_ptrIssuesOutput->clear();
    m_ptrOutputTabWidget->setCurrentWidget(m_ptrBuildOutput);

    const QString projectDirectory = m_ptrProject->projectDirectory();

    if (projectDirectory.isEmpty() || !QDir(projectDirectory).exists())
    {
        appendError(tr("The project directory does not exist."));
        return;
    }

    if (m_ptrProject->executables().isEmpty() && m_ptrProject->disks().isEmpty())
    {
        appendError(tr("The project does not contain any executables or disks."));
        return;
    }

    if (m_ptrProjectEditorController == nullptr || !m_ptrProjectEditorController->maybeSaveAllSourceFiles())
    {
        appendError(tr("The build was cancelled because source files could not be saved."));
        return;
    }

    m_ptrBuildOutput->appendPlainText(tr("Build All started."));
    m_ptrBuildOutput->appendPlainText(QString());

    for (int i = 0; i < m_ptrProject->executables().size(); ++i)
    {
        const QString executableName = m_ptrProject->executables().at(i).name();

        m_ptrBuildOutput->appendPlainText(tr("Building executable: %1").arg(executableName));

        if (!buildExecutableInternal(executableName))
        {
            appendError(tr("Build All cancelled because executable '%1' could not be built.").arg(executableName));
            m_ptrBuildOutput->appendPlainText(tr("Build All failed."));
            m_ptrOutputTabWidget->setCurrentWidget(m_ptrIssuesOutput);
            return;
        }

        m_ptrBuildOutput->appendPlainText(QString());
    }

    for (int i = 0; i < m_ptrProject->disks().size(); ++i)
    {
        const QString diskName = m_ptrProject->disks().at(i).name();

        if (!buildDiskImage(diskName))
        {
            appendError(tr("Build All cancelled because disk '%1' could not be created.").arg(diskName));
            m_ptrBuildOutput->appendPlainText(tr("Build All failed."));
            m_ptrOutputTabWidget->setCurrentWidget(m_ptrIssuesOutput);
            return;
        }
    }

    m_ptrBuildOutput->appendPlainText(tr("Build All succeeded."));
}



bool ProjectBuildController::buildExecutableInternal(const QString &executableName)
{
    if (m_ptrProject == nullptr)
    {
        appendError(tr("No project is available."));
        return false;
    }

    const ProjectExecutable *projectExecutable = m_ptrProject->executable(executableName);

    if (projectExecutable == nullptr)
    {
        appendError(tr("The selected executable '%1' does not exist in the project.").arg(executableName));
        return false;
    }

    const QString projectDirectory = m_ptrProject->projectDirectory();

    if (projectDirectory.isEmpty() || !QDir(projectDirectory).exists())
    {
        appendError(tr("The project directory does not exist."));
        return false;
    }

    const QString buildDirectory = m_ptrProject->buildDirectory();

    if (buildDirectory.isEmpty() || !QDir().mkpath(buildDirectory))
    {
        appendError(tr("The build directory could not be created: %1").arg(buildDirectory));
        return false;
    }

    QStringList languageIds;

    for (int i = 0; i < projectExecutable->sources().size(); ++i)
    {
        const QString sourceName = projectExecutable->sources().at(i);
        const ProjectSource *projectSource = m_ptrProject->source(sourceName);

        if (projectSource == nullptr)
        {
            appendError(tr("The executable references the unknown source group '%1'.").arg(sourceName));
            return false;
        }

        if (!languageIds.contains(projectSource->languageId()))
            languageIds.append(projectSource->languageId());
    }

    if (languageIds.isEmpty())
    {
        appendError(tr("The executable does not contain any source groups."));
        return false;
    }

    if (languageIds.size() != 1)
    {
        appendError(tr("An executable can currently use only one language plugin. The selected executable uses: %1")
                        .arg(languageIds.join(QStringLiteral(", "))));
        return false;
    }

    if (m_ptrLanguagePluginManager == nullptr)
    {
        appendError(tr("The language plugin manager is not available."));
        return false;
    }

    LanguagePlugin *languagePlugin = m_ptrLanguagePluginManager->plugin(languageIds.first());

    if (languagePlugin == nullptr)
    {
        appendError(tr("The required language plugin '%1' is not loaded.").arg(languageIds.first()));
        return false;
    }

    m_ptrBuildOutput->appendPlainText(tr("Building executable: %1").arg(executableName));
    m_ptrBuildOutput->appendPlainText(tr("Project directory: %1").arg(projectDirectory));
    m_ptrBuildOutput->appendPlainText(tr("Build directory: %1").arg(buildDirectory));
    m_ptrBuildOutput->appendPlainText(tr("Language plugin: %1 (%2)").arg(languagePlugin->displayName(), languagePlugin->languageId()));
    m_ptrBuildOutput->appendPlainText(tr("Build started."));
    m_ptrBuildOutput->appendPlainText(QString());

    const LanguageBuildResult result = languagePlugin->build(*m_ptrProject, executableName);

    QList<LanguageDiagnostic> diagnostics = result.diagnostics;

    for (int i = 1; i < diagnostics.size(); ++i)
    {
        const LanguageDiagnostic currentDiagnostic = diagnostics.at(i);
        int insertPosition = i;

        while (insertPosition > 0)
        {
            const LanguageDiagnostic &previousDiagnostic = diagnostics.at(insertPosition - 1);

            int pathComparison = QString::compare(currentDiagnostic.filePath, previousDiagnostic.filePath, Qt::CaseInsensitive);

            if (pathComparison == 0)
                pathComparison = QString::compare(currentDiagnostic.filePath, previousDiagnostic.filePath, Qt::CaseSensitive);

            bool currentComesFirst = false;

            if (pathComparison < 0)
            {
                currentComesFirst = true;
            }
            else if (pathComparison == 0)
            {
                if (currentDiagnostic.line < previousDiagnostic.line)
                {
                    currentComesFirst = true;
                }
                else if (currentDiagnostic.line == previousDiagnostic.line
                         && currentDiagnostic.column < previousDiagnostic.column)
                {
                    currentComesFirst = true;
                }
            }

            if (!currentComesFirst)
                break;

            diagnostics[insertPosition] = previousDiagnostic;
            --insertPosition;
        }

        diagnostics[insertPosition] = currentDiagnostic;
    }

    for (int i = 0; i < diagnostics.size(); ++i)
    {
        const LanguageDiagnostic &diagnostic = diagnostics.at(i);

        QString severity;

        switch (diagnostic.severity)
        {
        case LanguageDiagnosticSeverity::Information:
            severity = QStringLiteral("INFO");
            break;

        case LanguageDiagnosticSeverity::Warning:
            severity = QStringLiteral("WARNING");
            break;

        case LanguageDiagnosticSeverity::Error:
            severity = QStringLiteral("ERROR");
            break;
        }

        QString location = diagnostic.filePath;

        if (diagnostic.line > 0)
            location += QString(":%1").arg(diagnostic.line);

        if (diagnostic.column > 0)
            location += QString(":%1").arg(diagnostic.column);

        QString message;

        if (location.isEmpty())
            message = QString("%1: %2").arg(severity, diagnostic.message);
        else
            message = QString("%1: %2: %3").arg(severity, location, diagnostic.message);

        m_ptrIssuesOutput->appendPlainText(message);
    }

    if (diagnostics.isEmpty())
        m_ptrIssuesOutput->appendPlainText(tr("No diagnostics."));

    if (!result.outputFiles.isEmpty())
    {
        m_ptrBuildOutput->appendPlainText(tr("Output files:"));

        for (int i = 0; i < result.outputFiles.size(); ++i)
            m_ptrBuildOutput->appendPlainText(QString("  %1").arg(result.outputFiles.at(i)));

        m_ptrBuildOutput->appendPlainText(QString());
    }

    if (result.success)
    {
        m_ptrBuildOutput->appendPlainText(tr("Executable build succeeded."));
        return true;
    }

    m_ptrBuildOutput->appendPlainText(tr("Executable build failed."));
    return false;
}
