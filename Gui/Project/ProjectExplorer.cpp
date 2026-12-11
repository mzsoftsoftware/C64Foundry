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

    if (nodeKind == QStringLiteral("Project"))
    {
        QMenu menu(this);

        QAction *editProjectFileAction = menu.addAction(tr("Edit .prj"));

        QAction *selectedAction = menu.exec(event->globalPos());

        if (selectedAction == editProjectFileAction)
            emit editProjectFileRequested();

        return;
    }

    if (nodeKind != QStringLiteral("Source"))
        return;

    const QString sourceName = index.data(ProjectExplorerModel::NodeNameRole).toString();

    if (sourceName.isEmpty())
        return;

    QMenu menu(this);

    QAction *addExistingFileAction = menu.addAction(tr("Add Existing File..."));
    QAction *renameSourceAction = menu.addAction(tr("Rename Source"));
    QAction *removeSourceAction = menu.addAction(tr("Remove Source"));

    QAction *selectedAction = menu.exec(event->globalPos());

    if (selectedAction == addExistingFileAction)
        emit addExistingFileRequested(sourceName);
    else if (selectedAction == renameSourceAction)
        emit renameSourceRequested(sourceName);
    else if (selectedAction == removeSourceAction)
        emit removeSourceRequested(sourceName);
}
