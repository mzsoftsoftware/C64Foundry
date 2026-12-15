#include "ProjectExplorer.h"

#include "ProjectExplorerModel.h"

#include <QContextMenuEvent>
#include <QMenu>
#include <QModelIndex>


ProjectExplorer::ProjectExplorer(QWidget *parent)
    : QTreeView(parent)
{
    setContextMenuPolicy(Qt::DefaultContextMenu);
}


void ProjectExplorer::contextMenuEvent(QContextMenuEvent *event)
{
    QModelIndex index = indexAt(event->pos());

    if (!index.isValid())
        return;

    setCurrentIndex(index);

    const QString nodeKind = index.data(ProjectExplorerModel::NodeKindRole).toString();
    const QString nodeName = index.data(ProjectExplorerModel::NodeNameRole).toString();

    if (nodeKind == QStringLiteral("Project"))
    {
        QMenu menu(this);

        QAction *buildAllAction = menu.addAction(tr("Build All"));
        QAction *runAction = menu.addAction(tr("Run"));
        menu.addSeparator();
        QAction *editProjectFileAction = menu.addAction(tr("Edit .prj"));

        QAction *selectedAction = menu.exec(event->globalPos());

        if (selectedAction == buildAllAction)
            emit buildAllRequested();
        else if (selectedAction == runAction)
            emit runRequested(QString());
        else if (selectedAction == editProjectFileAction)
            emit editProjectFileRequested();

        return;
    }

    if (nodeKind == QStringLiteral("Executable"))
    {
        if (nodeName.isEmpty())
            return;

        QMenu menu(this);

        QAction *buildAction = menu.addAction(tr("Build"));

        QAction *selectedAction = menu.exec(event->globalPos());

        if (selectedAction == buildAction)
            emit buildRequested(nodeName);

        return;
    }

    if (nodeKind == QStringLiteral("Disk"))
    {
        if (nodeName.isEmpty())
            return;

        QMenu menu(this);

        QAction *buildAction = menu.addAction(tr("Build"));

        QAction *selectedAction = menu.exec(event->globalPos());

        if (selectedAction == buildAction)
            emit diskBuildRequested(nodeName);

        return;
    }

    if (nodeKind == QStringLiteral("Run"))
    {
        if (nodeName.isEmpty())
            return;

        QMenu menu(this);

        QAction *runAction = menu.addAction(tr("Run"));

        QAction *selectedAction = menu.exec(event->globalPos());

        if (selectedAction == runAction)
            emit runRequested(nodeName);

        return;
    }

    if (nodeKind != QStringLiteral("Source") || nodeName.isEmpty())
        return;

    QMenu menu(this);

    QAction *addNewFileAction = menu.addAction(tr("Add New File..."));
    QAction *addExistingFileAction = menu.addAction(tr("Add Existing File..."));
    menu.addSeparator();
    QAction *renameSourceAction = menu.addAction(tr("Rename Source"));
    QAction *removeSourceAction = menu.addAction(tr("Remove Source"));

    QAction *selectedAction = menu.exec(event->globalPos());

    if (selectedAction == addNewFileAction)
        emit addNewFileRequested(nodeName);
    else if (selectedAction == addExistingFileAction)
        emit addExistingFileRequested(nodeName);
    else if (selectedAction == renameSourceAction)
        emit renameSourceRequested(nodeName);
    else if (selectedAction == removeSourceAction)
        emit removeSourceRequested(nodeName);
}
