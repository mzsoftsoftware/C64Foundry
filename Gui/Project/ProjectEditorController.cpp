#include "ProjectEditorController.h"

#include "ProjectExplorer.h"
#include "ProjectExplorerModel.h"

#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QInputDialog>
#include <QLineEdit>
#include <QMessageBox>


ProjectEditorController::ProjectEditorController(ProjectExplorer *explorer, Project *project, QWidget *dialogParent, QObject *parent)
    : QObject(parent)
    , m_ptrProjectExplorer(explorer)
    , m_ptrProject(project)
    , m_ptrDialogParent(dialogParent)
{
    if (m_ptrProjectExplorer == nullptr || m_ptrProject == nullptr)
        return;

    m_ptrProjectExplorerModel = new ProjectExplorerModel(this);
    m_ptrProjectExplorer->setModel(m_ptrProjectExplorerModel);

    connect(m_ptrProjectExplorer, &ProjectExplorer::addExistingFileRequested,
            this, &ProjectEditorController::onAddExistingFileRequested);

    connect(m_ptrProjectExplorer, &ProjectExplorer::renameSourceRequested,
            this, &ProjectEditorController::onRenameSourceRequested);

    connect(m_ptrProjectExplorer, &ProjectExplorer::removeSourceRequested,
            this, &ProjectEditorController::onRemoveSourceRequested);
}


void ProjectEditorController::setProjectFileName(const QString &projectFileName)
{
    if (projectFileName.isEmpty())
        m_projectFileName.clear();
    else
        m_projectFileName = QFileInfo(projectFileName).absoluteFilePath();

    refreshProjectExplorer();
}


void ProjectEditorController::onAddExistingFileRequested(const QString &sourceName)
{
    if (m_ptrProject == nullptr || m_projectFileName.isEmpty() || m_ptrProject->source(sourceName) == nullptr)
        return;

    const QString projectDirectory = QFileInfo(m_projectFileName).absolutePath();

    const QString filePath = QFileDialog::getOpenFileName(
        m_ptrDialogParent,
        tr("Add Existing File"),
        projectDirectory,
        tr("All Files (*)"));

    if (filePath.isEmpty())
        return;

    const QString relativePath = QDir(projectDirectory).relativeFilePath(QFileInfo(filePath).absoluteFilePath());

    Project previousProject = *m_ptrProject;

    if (!m_ptrProject->addSourceFile(sourceName, relativePath))
    {
        QMessageBox::warning(
            m_ptrDialogParent,
            tr("Add Source File"),
            tr("The file could not be added to the source group. It may already exist there."));

        return;
    }

    saveProjectChanges(previousProject);
}


void ProjectEditorController::onRenameSourceRequested(const QString &sourceName)
{
    if (m_ptrProject == nullptr || m_ptrProject->source(sourceName) == nullptr)
        return;

    bool accepted = false;

    const QString newName = QInputDialog::getText(
        m_ptrDialogParent,
        tr("Rename Source"),
        tr("New source name:"),
        QLineEdit::Normal,
        sourceName,
        &accepted);

    if (!accepted || newName == sourceName)
        return;

    Project previousProject = *m_ptrProject;

    if (!m_ptrProject->renameSource(sourceName, newName))
    {
        QMessageBox::warning(
            m_ptrDialogParent,
            tr("Rename Source"),
            tr("The source group could not be renamed. The new name may already be in use."));

        return;
    }

    saveProjectChanges(previousProject);
}


void ProjectEditorController::onRemoveSourceRequested(const QString &sourceName)
{
    if (m_ptrProject == nullptr || m_ptrProject->source(sourceName) == nullptr)
        return;

    QStringList usedByExecutables;

    for (int i = 0; i < m_ptrProject->executables().size(); ++i)
    {
        if (m_ptrProject->executables().at(i).sources().contains(sourceName))
            usedByExecutables.append(m_ptrProject->executables().at(i).name());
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
        m_ptrDialogParent,
        tr("Remove Source"),
        message,
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);

    if (result != QMessageBox::Yes)
        return;

    Project previousProject = *m_ptrProject;

    if (!m_ptrProject->removeSource(sourceName, !usedByExecutables.isEmpty()))
    {
        QMessageBox::warning(
            m_ptrDialogParent,
            tr("Remove Source"),
            tr("The source group could not be removed."));

        return;
    }

    saveProjectChanges(previousProject);
}


bool ProjectEditorController::saveProjectChanges(const Project &previousProject)
{
    if (m_ptrProject == nullptr || m_projectFileName.isEmpty())
        return false;

    if (!m_projectWriter.writeFile(m_projectFileName, *m_ptrProject))
    {
        const QString errorMessage = m_projectWriter.errorMessage();

        *m_ptrProject = previousProject;
        refreshProjectExplorer();

        QMessageBox::critical(
            m_ptrDialogParent,
            tr("Project Save Error"),
            tr("The project file could not be saved:\n%1\n\n%2")
                .arg(m_projectFileName, errorMessage));

        return false;
    }

    refreshProjectExplorer();

    return true;
}


void ProjectEditorController::refreshProjectExplorer()
{
    if (m_ptrProjectExplorerModel == nullptr)
        return;

    if (m_ptrProject == nullptr || m_projectFileName.isEmpty())
    {
        m_ptrProjectExplorerModel->clear();
        return;
    }

    const QString projectDirectory = QFileInfo(m_projectFileName).absolutePath();

    m_ptrProjectExplorerModel->setProject(m_ptrProject, projectDirectory);
    m_ptrProjectExplorer->expandAll();
}
