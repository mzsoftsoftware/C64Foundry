#pragma once

#include <QObject>
#include <QString>

#include "Project/Project.h"
#include "Project/ProjectWriter.h"

class QWidget;
class ProjectExplorer;
class ProjectExplorerModel;


class ProjectEditorController : public QObject
{
    Q_OBJECT

public:
    explicit ProjectEditorController(ProjectExplorer *explorer, Project *project, QWidget *dialogParent, QObject *parent = nullptr);

    void setProjectFileName(const QString &projectFileName);

private slots:
    void onAddExistingFileRequested(const QString &sourceName);
    void onRenameSourceRequested(const QString &sourceName);
    void onRemoveSourceRequested(const QString &sourceName);

private:
    bool saveProjectChanges(const Project &previousProject);
    void refreshProjectExplorer();

private:
    ProjectExplorer *m_ptrProjectExplorer = nullptr;
    ProjectExplorerModel *m_ptrProjectExplorerModel = nullptr;
    Project *m_ptrProject = nullptr;
    QWidget *m_ptrDialogParent = nullptr;

    ProjectWriter m_projectWriter;
    QString m_projectFileName;
};
