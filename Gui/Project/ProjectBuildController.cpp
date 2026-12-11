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
        connect(projectExplorer, &ProjectExplorer::buildRequested, this, &ProjectBuildController::buildExecutable);

    if (m_ptrCancelBuildAction != nullptr)
        m_ptrCancelBuildAction->setEnabled(false);

    setProjectAvailable(false);
}


void ProjectBuildController::setProjectAvailable(bool available)
{
    const bool canBuild = available && m_ptrProject != nullptr && !m_ptrProject->executables().isEmpty();

    if (m_ptrBuildAction != nullptr)
        m_ptrBuildAction->setEnabled(canBuild);

    if (m_ptrRebuildAction != nullptr)
        m_ptrRebuildAction->setEnabled(canBuild);
}

void ProjectBuildController::onBuildTriggered()
{
    buildExecutable(QString());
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

    const ProjectExecutable *projectExecutable = m_ptrProject->executable(executableName);

    if (projectExecutable == nullptr)
    {
        appendError(tr("The selected executable could not be found in the project."));
        return;
    }

    const QString buildDirectory = m_ptrProject->buildDirectory();

    if (buildDirectory.isEmpty() || !QDir().mkpath(buildDirectory))
    {
        appendError(tr("The build directory could not be created: %1").arg(buildDirectory));
        return;
    }

    m_ptrBuildOutput->appendPlainText(tr("Building executable: %1").arg(executableName));
    m_ptrBuildOutput->appendPlainText(tr("Project directory: %1").arg(projectDirectory));
    m_ptrBuildOutput->appendPlainText(tr("Build directory: %1").arg(buildDirectory));
    m_ptrBuildOutput->appendPlainText(QString());

    QStringList languageIds;

    for (int i = 0; i < projectExecutable->sources().size(); ++i)
    {
        const QString sourceName = projectExecutable->sources().at(i);
        const ProjectSource *projectSource = m_ptrProject->source(sourceName);

        if (projectSource == nullptr)
        {
            appendError(tr("The executable references the unknown source group '%1'.").arg(sourceName));
            return;
        }

        if (!languageIds.contains(projectSource->languageId()))
            languageIds.append(projectSource->languageId());
    }

    if (languageIds.isEmpty())
    {
        appendError(tr("The executable does not contain any source groups."));
        return;
    }

    if (languageIds.size() != 1)
    {
        appendError(tr("An executable can currently use only one language plugin. The selected executable uses: %1")
                        .arg(languageIds.join(QStringLiteral(", "))));
        return;
    }

    if (m_ptrLanguagePluginManager == nullptr)
    {
        appendError(tr("The language plugin manager is not available."));
        return;
    }

    LanguagePlugin *languagePlugin = m_ptrLanguagePluginManager->plugin(languageIds.first());

    if (languagePlugin == nullptr)
    {
        appendError(tr("The required language plugin '%1' is not loaded.").arg(languageIds.first()));
        return;
    }

    m_ptrBuildOutput->appendPlainText(
        tr("Language plugin: %1 (%2)")
            .arg(languagePlugin->displayName(), languagePlugin->languageId()));

    m_ptrBuildOutput->appendPlainText(tr("Build started."));
    m_ptrBuildOutput->appendPlainText(QString());

    const LanguageBuildResult result = languagePlugin->build(*m_ptrProject, executableName);

    for (int i = 0; i < result.diagnostics.size(); ++i)
    {
        const LanguageDiagnostic &diagnostic = result.diagnostics.at(i);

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

    if (result.diagnostics.isEmpty())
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
        m_ptrBuildOutput->appendPlainText(tr("Build succeeded."));
    }
    else
    {
        m_ptrBuildOutput->appendPlainText(tr("Build failed."));
        m_ptrOutputTabWidget->setCurrentWidget(m_ptrIssuesOutput);
    }
}
