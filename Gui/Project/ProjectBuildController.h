#pragma once

#include <QObject>
#include <QString>

class QAction;
class QPlainTextEdit;
class QTabWidget;
class QWidget;

class LanguagePluginManager;
class Project;
class ProjectEditorController;
class ProjectExplorer;


class ProjectBuildController : public QObject
{
    Q_OBJECT

public:
    explicit ProjectBuildController(Project *project, LanguagePluginManager *languagePluginManager, ProjectEditorController *projectEditorController, ProjectExplorer *projectExplorer, QAction *buildAction, QAction *rebuildAction, QAction *cancelBuildAction, QTabWidget *outputTabWidget, QWidget *dialogParent, QObject *parent = nullptr);

    void setProjectAvailable(bool available);

public slots:
    void buildExecutable(const QString &executableName = QString());
    void buildDisk(const QString &diskName);
    void buildAll();

private slots:
    void onBuildTriggered();

private:
    void appendError(const QString &message);
    bool buildExecutableInternal(const QString &executableName);
    bool buildDiskImage(const QString &diskName);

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
