#pragma once

#include <QObject>

class QAction;
class QPlainTextEdit;
class QTabWidget;
class QWidget;

class LanguagePluginManager;
class Project;
class ProjectEditorController;


class ProjectBuildController : public QObject
{
    Q_OBJECT

public:
    explicit ProjectBuildController(Project *project, LanguagePluginManager *languagePluginManager, ProjectEditorController *projectEditorController, QAction *buildAction, QAction *rebuildAction, QAction *cancelBuildAction, QTabWidget *outputTabWidget, QWidget *dialogParent, QObject *parent = nullptr);

    void setProjectAvailable(bool available);

private:
    void onBuildTriggered();
    void buildExecutable();
    void appendError(const QString &message);

private:
    Project *m_ptrProject = nullptr;
    LanguagePluginManager *m_ptrLanguagePluginManager = nullptr;
    ProjectEditorController *m_ptrProjectEditorController = nullptr;

    QAction *m_ptrBuildAction = nullptr;
    QAction *m_ptrRebuildAction = nullptr;
    QAction *m_ptrCancelBuildAction = nullptr;

    QTabWidget *m_ptrOutputTabWidget = nullptr;
    QPlainTextEdit *m_ptrBuildOutput = nullptr;
    QPlainTextEdit *m_ptrIssuesOutput = nullptr;

    QWidget *m_ptrDialogParent = nullptr;
};
