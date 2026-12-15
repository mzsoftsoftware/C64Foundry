#pragma once

#include <QAbstractItemModel>
#include <QIcon>
#include <QList>
#include <QString>

class LanguagePlugin;
class LanguagePluginManager;
class Project;


class ProjectExplorerModel : public QAbstractItemModel
{
    Q_OBJECT

public:
    enum DataRole
    {
        NodeKindRole = Qt::UserRole + 1,
        NodeNameRole = Qt::UserRole + 2,
        LanguageIdRole = Qt::UserRole + 3,
        DialectIdRole = Qt::UserRole + 4
    };

    explicit ProjectExplorerModel(LanguagePluginManager *pluginManager, QObject *parent = nullptr);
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
        Replacements,
        ReplacementFile,
        Disk,
        DiskExecutable,
        DiskFile,
        Run,
        RunStep
    };

    struct Node
    {
        NodeType type;
        QString text;
        QString toolTip;
        QString filePath;
        QString languageId;
        QString dialectId;
        QIcon icon;
        Node *parent;
        QList<Node *> children;
        int row;
        bool missing = false;
    };

    Node *createNode(NodeType type, const QString &text, const QString &toolTip, Node *parent, const QIcon &icon = QIcon());

    void createSourceFileNode(
        Node *sourceNode,
        const QString &filePath,
        const QString &projectDirectory,
        const QString &languageId,
        const QString &dialectId,
        LanguagePlugin *plugin);

    void clearNodes();

private:
    LanguagePluginManager *m_ptrLanguagePluginManager = nullptr;
    Node *m_root = nullptr;
    QList<Node *> m_nodes;
};
