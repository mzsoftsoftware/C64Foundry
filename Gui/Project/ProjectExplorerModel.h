#pragma once

#include <QAbstractItemModel>
#include <QList>
#include <QString>

class Project;

class ProjectExplorerModel : public QAbstractItemModel
{
    Q_OBJECT

public:
    explicit ProjectExplorerModel(QObject *parent = nullptr);
    ~ProjectExplorerModel() override;

    void setProject(const Project *project, const QString &projectDirectory = QString());
    void clear();

    QModelIndex index(int row, int column, const QModelIndex &parent = QModelIndex()) const override;
    QModelIndex parent(const QModelIndex &index) const override;

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;

    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;

private:
    enum class NodeType
    {
        Root,
        Project,
        Source,
        Directory,
        SourceFile,
        Executable,
        ExecutableSource,
        Disk,
        DiskExecutable,
        DiskFile
    };

    struct Node
    {
        NodeType type;
        QString text;
        QString toolTip;
        Node *parent;
        QList<Node *> children;
        int row;
        bool missing = false;
    };

    Node *createNode(NodeType type, const QString &text, const QString &toolTip, Node *parent);
    void createSourceFileNode(Node *sourceNode, const QString &filePath, const QString &projectDirectory);
    void clearNodes();

private:
    Node *m_root = nullptr;
    QList<Node *> m_nodes;
};
