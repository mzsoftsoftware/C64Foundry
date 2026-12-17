#include "ProjectEditorController.h"

#include <QAction>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QIcon>
#include <QInputDialog>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QSaveFile>
#include <QTabWidget>
#include <QTextDocument>
#include <QLineEdit>
#include <QStringList>

#include "Language/LanguagePlugin.h"
#include "Language/LanguagePluginManager.h"
#include "ProjectExplorer.h"
#include "ProjectExplorerModel.h"
#include "Project/ProjectParser.h"
#include "Gui/Editor/CodeEditor.h"


ProjectEditorController::ProjectEditorController(
    ProjectExplorer *explorer,
    QTabWidget *tabWidget,
    Project *project,
    QAction *saveAction,
    QAction *saveAsAction,
    QAction *saveAllAction,
    QWidget *dialogParent,
    LanguagePluginManager *languagePluginManager,
    QObject *parent)
    : QObject(parent)
    , m_ptrProjectExplorer(explorer)
    , m_ptrTabWidget(tabWidget)
    , m_ptrProject(project)
    , m_ptrDialogParent(dialogParent)
    , m_ptrLanguagePluginManager(languagePluginManager)
    , m_ptrSaveAction(saveAction)
    , m_ptrSaveAsAction(saveAsAction)
    , m_ptrSaveAllAction(saveAllAction)
{
    if (m_ptrProjectExplorer == nullptr || m_ptrTabWidget == nullptr || m_ptrProject == nullptr)
        return;

    m_ptrProjectExplorerModel = new ProjectExplorerModel(m_ptrLanguagePluginManager, this);
    m_ptrProjectExplorer->setModel(m_ptrProjectExplorerModel);

    m_ptrTabWidget->clear();
    m_ptrTabWidget->setTabsClosable(true);

    connect(m_ptrProjectExplorer, &ProjectExplorer::editProjectFileRequested,
            this, &ProjectEditorController::onEditProjectFileRequested);

    connect(m_ptrProjectExplorer, &ProjectExplorer::addNewFileRequested,
            this, &ProjectEditorController::onAddNewFileRequested);

    connect(m_ptrProjectExplorer, &ProjectExplorer::addExistingFileRequested,
            this, &ProjectEditorController::onAddExistingFileRequested);

    connect(m_ptrProjectExplorer, &ProjectExplorer::renameSourceRequested,
            this, &ProjectEditorController::onRenameSourceRequested);

    connect(m_ptrProjectExplorer, &ProjectExplorer::removeSourceRequested,
            this, &ProjectEditorController::onRemoveSourceRequested);

    connect(m_ptrProjectExplorer, &QTreeView::doubleClicked,
            this, &ProjectEditorController::onProjectExplorerDoubleClicked);

    connect(m_ptrTabWidget, &QTabWidget::currentChanged,
            this, &ProjectEditorController::updateSourceFileActions);

    connect(m_ptrTabWidget, &QTabWidget::tabCloseRequested,
            this, &ProjectEditorController::onSourceTabCloseRequested);

    if (m_ptrSaveAction != nullptr)
        connect(m_ptrSaveAction, &QAction::triggered, this, &ProjectEditorController::onSaveTriggered);

    if (m_ptrSaveAsAction != nullptr)
        connect(m_ptrSaveAsAction, &QAction::triggered, this, &ProjectEditorController::onSaveAsTriggered);

    if (m_ptrSaveAllAction != nullptr)
        connect(m_ptrSaveAllAction, &QAction::triggered, this, &ProjectEditorController::onSaveAllTriggered);

    updateSourceFileActions();
}

void ProjectEditorController::onAddExistingFileRequested(const QString &sourceName)
{
    if (m_ptrProject == nullptr || m_ptrProject->projectFilePath().isEmpty() || m_ptrProject->source(sourceName) == nullptr)
        return;

    const QString sourceDirectory = m_ptrProject->sourceDirectory(sourceName);

    if (sourceDirectory.isEmpty())
        return;

    const QString filePath = QFileDialog::getOpenFileName(
        m_ptrDialogParent,
        tr("Add Existing File"),
        sourceDirectory,
        tr("All Files (*)"));

    if (filePath.isEmpty())
        return;

    const QString relativePath = QDir(sourceDirectory).relativeFilePath(QFileInfo(filePath).absoluteFilePath());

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
    if (m_ptrProject == nullptr || m_ptrProject->projectFilePath().isEmpty())
        return false;

    const QString projectFilePath = m_ptrProject->projectFilePath();

    if (!m_projectWriter.writeFile(projectFilePath, *m_ptrProject))
    {
        const QString errorMessage = m_projectWriter.errorMessage();

        *m_ptrProject = previousProject;
        refreshProjectExplorer();

        QMessageBox::critical(
            m_ptrDialogParent,
            tr("Project Save Error"),
            tr("The project file could not be saved:\n%1\n\n%2")
                .arg(projectFilePath, errorMessage));

        return false;
    }

    refreshProjectExplorer();

    return true;
}

void ProjectEditorController::refreshProjectExplorer()
{
    if (m_ptrProjectExplorerModel == nullptr)
        return;

    if (m_ptrProject == nullptr || m_ptrProject->projectFilePath().isEmpty())
    {
        m_ptrProjectExplorerModel->clear();
        return;
    }

    m_ptrProjectExplorerModel->setProject(m_ptrProject);
    m_ptrProjectExplorer->expandAll();
}

void ProjectEditorController::onProjectExplorerDoubleClicked(const QModelIndex &index)
{
    if (!index.isValid())
        return;

    const QString filePath = index.data(Qt::UserRole).toString();

    if (filePath.isEmpty())
        return;

    const QIcon icon = qvariant_cast<QIcon>(index.data(Qt::DecorationRole));
    const QString languageId = index.data(ProjectExplorerModel::LanguageIdRole).toString();
    const QString dialectId = index.data(ProjectExplorerModel::DialectIdRole).toString();

    openSourceFile(filePath, icon, languageId, dialectId);
}


bool ProjectEditorController::openSourceFile(
    const QString &filePath,
    const QIcon &icon,
    const QString &languageId,
    const QString &dialectId)
{
    if (filePath.isEmpty() || m_ptrTabWidget == nullptr)
        return false;

    const QFileInfo fileInfo(filePath);

    if (!fileInfo.exists() || !fileInfo.isFile())
    {
        QMessageBox::warning(
            m_ptrDialogParent,
            tr("Source File Not Found"),
            tr("The source file could not be found:\n%1").arg(filePath));

        return false;
    }

    const QString absolutePath = fileInfo.absoluteFilePath();

    for (int i = 0; i < m_ptrTabWidget->count(); ++i)
    {
        QPlainTextEdit *editor = qobject_cast<QPlainTextEdit *>(m_ptrTabWidget->widget(i));

        if (editor == nullptr)
            continue;

        if (editor->property("filePath").toString() == absolutePath)
        {
            m_ptrTabWidget->setCurrentIndex(i);
            return true;
        }
    }

    QFile file(absolutePath);

    if (!file.open(QIODevice::ReadOnly))
    {
        QMessageBox::warning(
            m_ptrDialogParent,
            tr("Source File Open Error"),
            tr("The source file could not be opened:\n%1\n\n%2")
                .arg(absolutePath, file.errorString()));

        return false;
    }

    const QByteArray fileContent = file.readAll();

    if (file.error() != QFile::NoError)
    {
        QMessageBox::warning(
            m_ptrDialogParent,
            tr("Source File Read Error"),
            tr("The source file could not be read:\n%1\n\n%2")
                .arg(absolutePath, file.errorString()));

        return false;
    }

    QPlainTextEdit *editor = new CodeEditor(m_ptrTabWidget);
    editor->setProperty("filePath", absolutePath);
    editor->setPlainText(QString::fromUtf8(fileContent));
    editor->document()->setModified(false);

    QIcon tabIcon = icon;

    if (m_ptrLanguagePluginManager != nullptr)
    {
        LanguagePlugin *plugin = m_ptrLanguagePluginManager->plugin(languageId);

        if (plugin != nullptr && plugin->supportsDialect(dialectId))
        {
            QIcon pluginTabIcon = plugin->editorTabIcon(dialectId);

            if (!pluginTabIcon.isNull())
                tabIcon = pluginTabIcon;

            plugin->createSyntaxHighlighter(dialectId, editor->document());
        }
    }

    const int tabIndex = m_ptrTabWidget->addTab(editor, tabIcon, fileInfo.fileName());

    m_ptrTabWidget->setTabToolTip(tabIndex, absolutePath);
    m_ptrTabWidget->setCurrentIndex(tabIndex);

    connect(editor->document(), &QTextDocument::modificationChanged,
            this, &ProjectEditorController::onSourceDocumentModificationChanged);

    updateSourceFileActions();

    return true;
}

void ProjectEditorController::onSourceDocumentModificationChanged(bool modified)
{
    QTextDocument *document = qobject_cast<QTextDocument *>(sender());

    if (document == nullptr || m_ptrTabWidget == nullptr)
        return;

    for (int i = 0; i < m_ptrTabWidget->count(); ++i)
    {
        QPlainTextEdit *editor = qobject_cast<QPlainTextEdit *>(m_ptrTabWidget->widget(i));

        if (editor == nullptr || editor->document() != document)
            continue;

        QString fileName = QFileInfo(editor->property("filePath").toString()).fileName();

        if (modified)
            fileName.prepend('*');

        m_ptrTabWidget->setTabText(i, fileName);
        break;
    }

    updateSourceFileActions();
}


bool ProjectEditorController::saveSourceFile(QPlainTextEdit *editor, bool saveAs)
{
    if (editor == nullptr)
        return false;

    if (editor->property("isProjectFile").toBool())
    {
        if (saveAs)
            return false;

        return saveProjectFile(editor);
    }

    QString filePath = editor->property("filePath").toString();

    if (filePath.isEmpty())
        saveAs = true;

    if (saveAs)
    {
        filePath = QFileDialog::getSaveFileName(
            m_ptrDialogParent,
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
            m_ptrDialogParent,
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
            m_ptrDialogParent,
            tr("Source File Save Error"),
            tr("The source file could not be written:\n%1\n\n%2")
                .arg(filePath, error));

        return false;
    }

    if (!file.commit())
    {
        QMessageBox::warning(
            m_ptrDialogParent,
            tr("Source File Save Error"),
            tr("The source file could not be saved:\n%1\n\n%2")
                .arg(filePath, file.errorString()));

        return false;
    }

    const QString absolutePath = QFileInfo(filePath).absoluteFilePath();

    editor->setProperty("filePath", absolutePath);

    for (int i = 0; i < m_ptrTabWidget->count(); ++i)
    {
        if (m_ptrTabWidget->widget(i) != editor)
            continue;

        m_ptrTabWidget->setTabText(i, QFileInfo(absolutePath).fileName());
        m_ptrTabWidget->setTabToolTip(i, absolutePath);
        break;
    }

    editor->document()->setModified(false);

    updateSourceFileActions();

    return true;
}

bool ProjectEditorController::saveAllSourceFiles()
{
    if (m_ptrTabWidget == nullptr)
        return false;

    for (int i = 0; i < m_ptrTabWidget->count(); ++i)
    {
        QPlainTextEdit *editor = qobject_cast<QPlainTextEdit *>(m_ptrTabWidget->widget(i));

        if (editor == nullptr || editor->property("isProjectFile").toBool() || !editor->document()->isModified())
            continue;

        if (!saveSourceFile(editor, false))
            return false;
    }

    updateSourceFileActions();

    return true;
}

void ProjectEditorController::updateSourceFileActions()
{
    if (m_ptrTabWidget == nullptr)
        return;

    QPlainTextEdit *currentEditor = qobject_cast<QPlainTextEdit *>(m_ptrTabWidget->currentWidget());

    bool hasModifiedSourceDocuments = false;

    for (int i = 0; i < m_ptrTabWidget->count(); ++i)
    {
        QPlainTextEdit *editor = qobject_cast<QPlainTextEdit *>(m_ptrTabWidget->widget(i));

        if (editor != nullptr &&
            !editor->property("isProjectFile").toBool() &&
            editor->document()->isModified())
        {
            hasModifiedSourceDocuments = true;
            break;
        }
    }

    const bool hasCurrentEditor = currentEditor != nullptr;
    const bool currentModified = hasCurrentEditor && currentEditor->document()->isModified();
    const bool currentIsProjectFile = hasCurrentEditor && currentEditor->property("isProjectFile").toBool();

    if (m_ptrSaveAction != nullptr)
        m_ptrSaveAction->setEnabled(currentModified);

    if (m_ptrSaveAsAction != nullptr)
        m_ptrSaveAsAction->setEnabled(hasCurrentEditor && !currentIsProjectFile);

    if (m_ptrSaveAllAction != nullptr)
        m_ptrSaveAllAction->setEnabled(hasModifiedSourceDocuments);
}

void ProjectEditorController::onSaveTriggered()
{
    QPlainTextEdit *editor = qobject_cast<QPlainTextEdit *>(m_ptrTabWidget->currentWidget());

    if (editor != nullptr)
        saveSourceFile(editor, false);
}


void ProjectEditorController::onSaveAsTriggered()
{
    QPlainTextEdit *editor = qobject_cast<QPlainTextEdit *>(m_ptrTabWidget->currentWidget());

    if (editor != nullptr)
        saveSourceFile(editor, true);
}


void ProjectEditorController::onSaveAllTriggered()
{
    saveAllSourceFiles();
}


bool ProjectEditorController::maybeSaveSourceFile(QPlainTextEdit *editor)
{
    if (editor == nullptr || !editor->document()->isModified())
        return true;

    const QString fileName = QFileInfo(editor->property("filePath").toString()).fileName();

    const QMessageBox::StandardButton result = QMessageBox::warning(
        m_ptrDialogParent,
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


bool ProjectEditorController::maybeSaveAllSourceFiles()
{
    if (m_ptrTabWidget == nullptr)
        return true;

    for (int i = 0; i < m_ptrTabWidget->count(); ++i)
    {
        QPlainTextEdit *editor = qobject_cast<QPlainTextEdit *>(m_ptrTabWidget->widget(i));

        if (editor == nullptr)
            continue;

        if (!maybeSaveSourceFile(editor))
            return false;
    }

    return true;
}


bool ProjectEditorController::closeAllSourceFiles()
{
    if (m_ptrTabWidget == nullptr || !maybeSaveAllSourceFiles())
        return false;

    while (m_ptrTabWidget->count() > 0)
    {
        QWidget *page = m_ptrTabWidget->widget(0);
        m_ptrTabWidget->removeTab(0);
        delete page;
    }

    updateSourceFileActions();

    return true;
}


void ProjectEditorController::onSourceTabCloseRequested(int index)
{
    if (m_ptrTabWidget == nullptr || index < 0 || index >= m_ptrTabWidget->count())
        return;

    QPlainTextEdit *editor = qobject_cast<QPlainTextEdit *>(m_ptrTabWidget->widget(index));

    if (editor != nullptr && !maybeSaveSourceFile(editor))
        return;

    QWidget *page = m_ptrTabWidget->widget(index);

    m_ptrTabWidget->removeTab(index);

    delete page;

    updateSourceFileActions();
}

void ProjectEditorController::onEditProjectFileRequested()
{
    openProjectFile();
}


bool ProjectEditorController::openProjectFile()
{
    if (m_ptrProject == nullptr || m_ptrProject->projectFilePath().isEmpty())
        return false;

    return openProjectFileForEditing(m_ptrProject->projectFilePath());
}


bool ProjectEditorController::openProjectFileForEditing(const QString &filePath)
{
    if (filePath.isEmpty() || m_ptrTabWidget == nullptr)
        return false;

    const QString absolutePath = QFileInfo(filePath).absoluteFilePath();

    for (int i = 0; i < m_ptrTabWidget->count(); ++i)
    {
        QPlainTextEdit *editor = qobject_cast<QPlainTextEdit *>(m_ptrTabWidget->widget(i));

        if (editor == nullptr)
            continue;

        if (editor->property("filePath").toString() == absolutePath)
        {
            m_ptrTabWidget->setCurrentIndex(i);
            return true;
        }
    }

    QFile file(absolutePath);

    if (!file.open(QIODevice::ReadOnly))
    {
        QMessageBox::warning(
            m_ptrDialogParent,
            tr("Project File Open Error"),
            tr("The project file could not be opened:\n%1\n\n%2")
                .arg(absolutePath, file.errorString()));

        return false;
    }

    const QByteArray fileContent = file.readAll();

    if (file.error() != QFile::NoError)
    {
        QMessageBox::warning(
            m_ptrDialogParent,
            tr("Project File Read Error"),
            tr("The project file could not be read:\n%1\n\n%2")
                .arg(absolutePath, file.errorString()));

        return false;
    }

    QPlainTextEdit *editor = new CodeEditor(m_ptrTabWidget);
    editor->setProperty("filePath", absolutePath);
    editor->setProperty("isProjectFile", true);
    editor->setPlainText(QString::fromUtf8(fileContent));
    editor->document()->setModified(false);

    const int tabIndex = m_ptrTabWidget->addTab(editor, QFileInfo(absolutePath).fileName());

    m_ptrTabWidget->setTabToolTip(tabIndex, absolutePath);
    m_ptrTabWidget->setCurrentIndex(tabIndex);

    connect(editor->document(), &QTextDocument::modificationChanged,
            this, &ProjectEditorController::onSourceDocumentModificationChanged);

    updateSourceFileActions();

    return true;
}



bool ProjectEditorController::saveProjectFile(QPlainTextEdit *editor)
{
    if (editor == nullptr)
        return false;

    const QString filePath = editor->property("filePath").toString();

    if (filePath.isEmpty())
        return false;

    QSaveFile file(filePath);

    if (!file.open(QIODevice::WriteOnly))
    {
        QMessageBox::warning(
            m_ptrDialogParent,
            tr("Project File Save Error"),
            tr("The project file could not be saved:\n%1\n\n%2")
                .arg(filePath, file.errorString()));

        return false;
    }

    const QByteArray fileContent = editor->toPlainText().toUtf8();

    if (file.write(fileContent) != fileContent.size())
    {
        const QString error = file.errorString();
        file.cancelWriting();

        QMessageBox::warning(
            m_ptrDialogParent,
            tr("Project File Save Error"),
            tr("The project file could not be written:\n%1\n\n%2")
                .arg(filePath, error));

        return false;
    }

    if (!file.commit())
    {
        QMessageBox::warning(
            m_ptrDialogParent,
            tr("Project File Save Error"),
            tr("The project file could not be saved:\n%1\n\n%2")
                .arg(filePath, file.errorString()));

        return false;
    }

    editor->document()->setModified(false);

    for (int i = 0; i < m_ptrTabWidget->count(); ++i)
    {
        if (m_ptrTabWidget->widget(i) != editor)
            continue;

        m_ptrTabWidget->setTabText(i, QFileInfo(filePath).fileName());
        m_ptrTabWidget->setTabToolTip(i, filePath);
        break;
    }

    ProjectParser parser;
    Project parsedProject;

    if (!parser.parseFile(filePath, &parsedProject))
    {
        QMessageBox::critical(
            m_ptrDialogParent,
            tr("Project Parse Error"),
            tr("%1\n\nLine: %2\nColumn: %3\n\n"
               "The project file was saved, but the current project model was not changed.")
                .arg(parser.errorMessage())
                .arg(parser.errorLine())
                .arg(parser.errorColumn()));

        updateSourceFileActions();

        return false;
    }

    if (m_ptrProject != nullptr && !m_ptrProject->projectFilePath().isEmpty())
    {
        const QString activeProjectPath = QFileInfo(m_ptrProject->projectFilePath()).absoluteFilePath();
        const QString savedProjectPath = QFileInfo(filePath).absoluteFilePath();

        if (activeProjectPath == savedProjectPath)
        {
            *m_ptrProject = parsedProject;
            refreshProjectExplorer();
        }
    }

    updateSourceFileActions();

    return true;
}

void ProjectEditorController::onAddNewFileRequested(const QString &sourceName)
{
    if (m_ptrProject == nullptr || m_ptrProject->projectFilePath().isEmpty() || m_ptrProject->source(sourceName) == nullptr)
        return;

    const QString sourceDirectory = m_ptrProject->sourceDirectory(sourceName);

    if (sourceDirectory.isEmpty())
        return;

    if (!QDir().mkpath(sourceDirectory))
    {
        QMessageBox::warning(
            m_ptrDialogParent,
            tr("Add New File"),
            tr("The source directory could not be created:\n%1").arg(sourceDirectory));

        return;
    }

    const QString filePath = QFileDialog::getSaveFileName(
        m_ptrDialogParent,
        tr("Add New File"),
        sourceDirectory,
        tr("All Files (*)"));

    if (filePath.isEmpty())
        return;

    const QString absolutePath = QFileInfo(filePath).absoluteFilePath();
    const QString relativePath = QDir(sourceDirectory).relativeFilePath(absolutePath);
    const QString normalizedRelativePath = QDir::cleanPath(QDir::fromNativeSeparators(relativePath));

    const ProjectSource *source = m_ptrProject->source(sourceName);

    if (source == nullptr || source->files().contains(normalizedRelativePath))
    {
        QMessageBox::warning(
            m_ptrDialogParent,
            tr("Add New File"),
            tr("This file is already part of the source group."));

        return;
    }

    QFile newFile(absolutePath);

    if (!newFile.open(QIODevice::WriteOnly | QIODevice::NewOnly))
    {
        QMessageBox::warning(
            m_ptrDialogParent,
            tr("Add New File"),
            tr("The new file could not be created:\n%1\n\n%2")
                .arg(absolutePath, newFile.errorString()));

        return;
    }

    newFile.close();

    Project previousProject = *m_ptrProject;

    if (!m_ptrProject->addSourceFile(sourceName, normalizedRelativePath))
    {
        QFile::remove(absolutePath);

        QMessageBox::warning(
            m_ptrDialogParent,
            tr("Add New File"),
            tr("The file could not be added to the source group."));

        return;
    }

    if (!saveProjectChanges(previousProject))
    {
        QFile::remove(absolutePath);
        refreshProjectExplorer();
        return;
    }

    const ProjectSource *updatedSource = m_ptrProject->source(sourceName);

    if (updatedSource == nullptr)
        return;

    QIcon icon;

    if (m_ptrLanguagePluginManager != nullptr)
    {
        LanguagePlugin *plugin = m_ptrLanguagePluginManager->plugin(updatedSource->languageId());

        if (plugin != nullptr && plugin->supportsDialect(updatedSource->dialectId()))
            icon = plugin->sourceFileIcon(updatedSource->dialectId());
    }

    openSourceFile(
        absolutePath,
        icon,
        updatedSource->languageId(),
        updatedSource->dialectId());
}
