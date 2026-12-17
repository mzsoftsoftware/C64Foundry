#pragma once

#include <QObject>
#include <QString>

#include "Project/Project.h"
#include "Project/ProjectWriter.h"

class QAction;
class QModelIndex;
class QPlainTextEdit;
class QTabWidget;
class QWidget;
class QIcon;

class LanguagePluginManager;
class ProjectExplorer;
class ProjectExplorerModel;


class ProjectEditorController : public QObject
{
    Q_OBJECT

public:
    explicit ProjectEditorController(ProjectExplorer *explorer, QTabWidget *tabWidget, Project *project, QAction *saveAction, QAction *saveAsAction, QAction *saveAllAction, QWidget *dialogParent, LanguagePluginManager *languagePluginManager, QObject *parent = nullptr);

    bool maybeSaveAllSourceFiles();
    bool closeAllSourceFiles();
    void refreshProjectExplorer();
    bool openProjectFileForEditing(const QString &filePath);

private slots:
    void onEditProjectFileRequested();
    void onAddNewFileRequested(const QString &sourceName);
    void onAddExistingFileRequested(const QString &sourceName);
    void onRenameSourceRequested(const QString &sourceName);
    void onRemoveSourceRequested(const QString &sourceName);

    void onProjectExplorerDoubleClicked(const QModelIndex &index);
    void onSourceDocumentModificationChanged(bool modified);
    void onSourceTabCloseRequested(int index);

    void onSaveTriggered();
    void onSaveAsTriggered();
    void onSaveAllTriggered();

    void updateSourceFileActions();

private:
    bool saveProjectChanges(const Project &previousProject);
    bool openProjectFile();
    bool openSourceFile(const QString &filePath, const QIcon &icon, const QString &languageId, const QString &dialectId);
    bool saveProjectFile(QPlainTextEdit *editor);
    bool saveSourceFile(QPlainTextEdit *editor, bool saveAs);
    bool saveAllSourceFiles();
    bool maybeSaveSourceFile(QPlainTextEdit *editor);

private:
    ProjectExplorer *m_ptrProjectExplorer = nullptr;
    ProjectExplorerModel *m_ptrProjectExplorerModel = nullptr;
    QTabWidget *m_ptrTabWidget = nullptr;
    Project *m_ptrProject = nullptr;
    QWidget *m_ptrDialogParent = nullptr;
    LanguagePluginManager *m_ptrLanguagePluginManager = nullptr;

    QAction *m_ptrSaveAction = nullptr;
    QAction *m_ptrSaveAsAction = nullptr;
    QAction *m_ptrSaveAllAction = nullptr;

    ProjectWriter m_projectWriter;
};
