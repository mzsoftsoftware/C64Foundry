#include "ProjectExplorerModel.h"

#include "Project/Project.h"

#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QPainter>
#include <QPixmap>
#include <QStyle>
#include <QStringList>
#include <QVariant>


ProjectExplorerModel::ProjectExplorerModel(QObject *parent)
    : QAbstractItemModel(parent)
{
    m_root = createNode(NodeType::Root, QString(), QString(), nullptr);
}

ProjectExplorerModel::~ProjectExplorerModel()
{
    clearNodes();
}


void ProjectExplorerModel::setProject(const Project *project, const QString &projectDirectory)
{
    beginResetModel();

    clearNodes();

    m_root = createNode(NodeType::Root, QString(), QString(), nullptr);

    if (project != nullptr)
    {
        Node *projectNode = createNode(NodeType::Project, project->name(), QString(), m_root);

        for (int i = 0; i < project->declarations().size(); ++i)
        {
            const ProjectDeclaration &declaration = project->declarations().at(i);

            if (declaration.type() == ProjectDeclarationType::Source)
            {
                const ProjectSource *source = project->source(declaration.name());

                if (source == nullptr)
                    continue;

                QColor sourceColor = dialectColor(source->languageId(), source->dialectId());

                Node *sourceNode = createNode(
                    NodeType::Source,
                    source->name(),
                    QString("%1 / %2").arg(source->languageId(), source->dialectId()),
                    projectNode,
                    sourceColor);

                for (int j = 0; j < source->files().size(); ++j)
                    createSourceFileNode(sourceNode, source->files().at(j), projectDirectory, sourceColor);
            }
            else if (declaration.type() == ProjectDeclarationType::Executable)
            {
                const ProjectExecutable *executable = project->executable(declaration.name());

                if (executable == nullptr)
                    continue;

                Node *executableNode = createNode(
                    NodeType::Executable,
                    executable->name(),
                    QString("Output: %1").arg(executable->output()),
                    projectNode);

                for (int j = 0; j < executable->sources().size(); ++j)
                {
                    const ProjectSource *source = project->source(executable->sources().at(j));
                    QColor sourceColor;

                    if (source != nullptr)
                        sourceColor = dialectColor(source->languageId(), source->dialectId());

                    createNode(
                        NodeType::ExecutableSource,
                        executable->sources().at(j),
                        QString("Source group"),
                        executableNode,
                        sourceColor);
                }
            }
            else if (declaration.type() == ProjectDeclarationType::Disk)
            {
                const ProjectDisk *disk = project->disk(declaration.name());

                if (disk == nullptr)
                    continue;

                Node *diskNode = createNode(
                    NodeType::Disk,
                    disk->name(),
                    QString("Output: %1").arg(disk->output()),
                    projectNode);

                for (int j = 0; j < disk->executables().size(); ++j)
                {
                    createNode(
                        NodeType::DiskExecutable,
                        disk->executables().at(j),
                        QString("Executable"),
                        diskNode);
                }

                for (int j = 0; j < disk->files().size(); ++j)
                {
                    createNode(
                        NodeType::DiskFile,
                        disk->files().at(j),
                        QString("File"),
                        diskNode);
                }
            }
        }
    }

    endResetModel();
}

void ProjectExplorerModel::clear()
{
    setProject(nullptr);
}


QModelIndex ProjectExplorerModel::index(int row, int column, const QModelIndex &parentIndex) const
{
    if (row < 0 || column != 0)
        return QModelIndex();

    Node *parentNode = m_root;

    if (parentIndex.isValid())
    {
        parentNode = static_cast<Node *>(parentIndex.internalPointer());

        if (parentNode == nullptr)
            return QModelIndex();
    }

    if (row >= parentNode->children.size())
        return QModelIndex();

    Node *childNode = parentNode->children.at(row);

    return createIndex(row, column, childNode);
}

QModelIndex ProjectExplorerModel::parent(const QModelIndex &modelIndex) const
{
    if (!modelIndex.isValid())
        return QModelIndex();

    Node *node = static_cast<Node *>(modelIndex.internalPointer());

    if (node == nullptr || node->parent == nullptr || node->parent == m_root)
        return QModelIndex();

    return createIndex(node->parent->row, 0, node->parent);
}

int ProjectExplorerModel::rowCount(const QModelIndex &parentIndex) const
{
    if (parentIndex.isValid() && parentIndex.column() != 0)
        return 0;

    Node *parentNode = m_root;

    if (parentIndex.isValid())
    {
        parentNode = static_cast<Node *>(parentIndex.internalPointer());

        if (parentNode == nullptr)
            return 0;
    }

    return parentNode->children.size();
}

int ProjectExplorerModel::columnCount(const QModelIndex &parentIndex) const
{
    Q_UNUSED(parentIndex);

    return 1;
}

QVariant ProjectExplorerModel::data(const QModelIndex &modelIndex, int role) const
{
    if (!modelIndex.isValid())
        return QVariant();

    Node *node = static_cast<Node *>(modelIndex.internalPointer());

    if (node == nullptr)
        return QVariant();

    if (role == Qt::DisplayRole)
        return node->text;

    if (role == Qt::ToolTipRole)
        return node->toolTip;

    if (role == Qt::UserRole && node->type == NodeType::SourceFile)
        return node->filePath;

    if (role == NodeKindRole)
    {
        if (node->type == NodeType::Source)
            return QStringLiteral("Source");

        return QString();
    }

    if (role == NodeNameRole)
        return node->text;

    if (role == Qt::ForegroundRole && node->missing)
        return QColor(Qt::red);

    if (role == Qt::DecorationRole)
    {
        QStyle::StandardPixmap standardPixmap = QStyle::SP_FileIcon;

        switch (node->type)
        {
        case NodeType::Project:
            standardPixmap = QStyle::SP_ComputerIcon;
            break;

        case NodeType::Source:
        case NodeType::Directory:
            standardPixmap = QStyle::SP_DirIcon;
            break;

        case NodeType::SourceFile:
            standardPixmap = node->missing ? QStyle::SP_MessageBoxWarning : QStyle::SP_FileIcon;
            break;

        case NodeType::Executable:
            standardPixmap = QStyle::SP_FileDialogDetailedView;
            break;

        case NodeType::ExecutableSource:
            standardPixmap = QStyle::SP_FileLinkIcon;
            break;

        case NodeType::Disk:
            standardPixmap = QStyle::SP_DriveHDIcon;
            break;

        case NodeType::DiskExecutable:
            standardPixmap = QStyle::SP_FileLinkIcon;
            break;

        case NodeType::DiskFile:
            standardPixmap = QStyle::SP_FileIcon;
            break;

        case NodeType::Root:
            return QVariant();
        }

        QIcon icon = QApplication::style()->standardIcon(standardPixmap);

        if (node->iconColor.isValid() && !node->missing)
        {
            QPixmap pixmap = icon.pixmap(16, 16);

            if (!pixmap.isNull())
            {
                QPainter painter(&pixmap);
                painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
                painter.fillRect(pixmap.rect(), node->iconColor);
                painter.end();

                return QIcon(pixmap);
            }
        }

        return icon;
    }

    return QVariant();
}

ProjectExplorerModel::Node *ProjectExplorerModel::createNode(
    NodeType type,
    const QString &text,
    const QString &toolTip,
    Node *parent,
    const QColor &iconColor)
{
    Node *node = new Node();

    node->type = type;
    node->text = text;
    node->toolTip = toolTip;
    node->parent = parent;
    node->row = parent == nullptr ? 0 : parent->children.size();
    node->iconColor = iconColor;

    m_nodes.append(node);

    if (parent != nullptr)
        parent->children.append(node);

    return node;
}


void ProjectExplorerModel::clearNodes()
{
    for (int i = 0; i < m_nodes.size(); ++i)
        delete m_nodes.at(i);

    m_nodes.clear();
    m_root = nullptr;
}



void ProjectExplorerModel::createSourceFileNode(
    Node *sourceNode,
    const QString &filePath,
    const QString &projectDirectory,
    const QColor &iconColor)
{
    if (sourceNode == nullptr || filePath.isEmpty())
        return;

    QString normalizedPath = QDir::cleanPath(QDir::fromNativeSeparators(filePath));
    QStringList pathParts = normalizedPath.split('/', Qt::SkipEmptyParts);

    if (pathParts.isEmpty())
        return;

    QString fileName = pathParts.takeLast();
    Node *parentNode = sourceNode;

    for (int i = 0; i < pathParts.size(); ++i)
    {
        const QString &directoryName = pathParts.at(i);
        Node *directoryNode = nullptr;

        for (int j = 0; j < parentNode->children.size(); ++j)
        {
            Node *childNode = parentNode->children.at(j);

            if (childNode->type == NodeType::Directory && childNode->text == directoryName)
            {
                directoryNode = childNode;
                break;
            }
        }

        if (directoryNode == nullptr)
        {
            directoryNode = createNode(
                NodeType::Directory,
                directoryName,
                QString(),
                parentNode);
        }

        parentNode = directoryNode;
    }

    QString absoluteFilePath = QDir(projectDirectory).absoluteFilePath(filePath);
    QFileInfo fileInfo(absoluteFilePath);

    Node *fileNode = createNode(
        NodeType::SourceFile,
        fileName,
        filePath,
        parentNode,
        iconColor);

    fileNode->filePath = fileInfo.absoluteFilePath();
    fileNode->missing = !fileInfo.exists() || !fileInfo.isFile();

    if (fileNode->missing)
        fileNode->toolTip = QString("%1\nFile not found").arg(filePath);
}


QColor ProjectExplorerModel::dialectColor(const QString &languageId, const QString &dialectId) const
{
    QString identifier = languageId.toUpper() + QStringLiteral("_") + dialectId.toUpper();

    if (identifier == QStringLiteral("BASIC_V2"))
        return QColor(45, 125, 210);

    if (identifier == QStringLiteral("BASIC_HARE"))
        return QColor(220, 125, 35);

    unsigned int hash = 0;

    for (int i = 0; i < identifier.size(); ++i)
        hash = hash * 31 + identifier.at(i).unicode();

    int hue = static_cast<int>(hash % 360);

    return QColor::fromHsv(hue, 175, 210);
}
