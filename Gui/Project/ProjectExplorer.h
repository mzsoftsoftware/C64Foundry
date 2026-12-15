#pragma once

#include <QTreeView>

class QContextMenuEvent;

class ProjectExplorer : public QTreeView
{
    Q_OBJECT

public:
    explicit ProjectExplorer(QWidget *parent = nullptr);

signals:
    void editProjectFileRequested();
    void buildRequested(const QString &executableName);
    void diskBuildRequested(const QString &diskName);
    void buildAllRequested();
    void runRequested(const QString &runName);
    void addExistingFileRequested(const QString &sourceName);
    void addNewFileRequested(const QString &sourceName);
    void renameSourceRequested(const QString &sourceName);
    void removeSourceRequested(const QString &sourceName);

protected:
    void contextMenuEvent(QContextMenuEvent *event) override;
};
