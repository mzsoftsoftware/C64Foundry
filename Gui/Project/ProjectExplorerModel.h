#pragma once

#include <QAbstractItemModel>
#include <QColor>
#include <QList>
#include <QString>

class Project;

class ProjectExplorerModel : public QAbstractItemModel
{
    Q_OBJECT

public:
    enum DataRole
    {
        NodeKindRole = Qt::UserRole + 1,
        NodeNameRole = Qt::UserRole + 2
    };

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
        QString filePath;
        Node *parent;
        QList<Node *> children;
        int row;
        bool missing = false;
        QColor iconColor;
    };

    Node *createNode(NodeType type, const QString &text, const QString &toolTip, Node *parent, const QColor &iconColor = QColor());
    void createSourceFileNode(Node *sourceNode, const QString &filePath, const QString &projectDirectory, const QColor &iconColor);
    QColor dialectColor(const QString &languageId, const QString &dialectId) const;
    void clearNodes();

private:
    Node *m_root = nullptr;
    QList<Node *> m_nodes;
};
