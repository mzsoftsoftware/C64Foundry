#include "ProjectExplorerModel.h"

#include "Project/Project.h"
#include "Language/LanguagePlugin.h"
#include "Language/LanguagePluginManager.h"

#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QPainter>
#include <QPixmap>
#include <QStyle>
#include <QStringList>
#include <QVariant>


ProjectExplorerModel::ProjectExplorerModel(LanguagePluginManager *pluginManager, QObject *parent)
    : QAbstractItemModel(parent)
    , m_ptrLanguagePluginManager(pluginManager)
{
    m_root = createNode(NodeType::Root, QString(), QString(), nullptr);
}

ProjectExplorerModel::~ProjectExplorerModel()
{
    clearNodes();
}





void ProjectExplorerModel::setProject(const Project *project, const QString &projectDirectory)
{
    Q_UNUSED(projectDirectory);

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

                LanguagePlugin *plugin = nullptr;

                if (m_ptrLanguagePluginManager != nullptr)
                    plugin = m_ptrLanguagePluginManager->plugin(source->languageId());

                QIcon sourceGroupIcon;

                if (plugin != nullptr && plugin->supportsDialect(source->dialectId()))
                    sourceGroupIcon = plugin->sourceGroupIcon(source->dialectId());

                Node *sourceNode = createNode(
                    NodeType::Source,
                    source->name(),
                    QString("%1 / %2").arg(source->languageId(), source->dialectId()),
                    projectNode,
                    sourceGroupIcon);

                const QString sourceDirectory = project->sourceDirectory(source->name());

                for (int j = 0; j < source->files().size(); ++j)
                {
                    createSourceFileNode(
                        sourceNode,
                        source->files().at(j),
                        sourceDirectory,
                        source->languageId(),
                        source->dialectId(),
                        plugin);
                }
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
                    createNode(
                        NodeType::ExecutableSource,
                        executable->sources().at(j),
                        QString("Source group"),
                        executableNode);
                }

                if (!executable->replacementFiles().isEmpty())
                {
                    Node *replacementsNode = createNode(
                        NodeType::Replacements,
                        QStringLiteral("Replacements"),
                        QStringLiteral("Replacement files"),
                        executableNode);

                    for (int j = 0; j < executable->replacementFiles().size(); ++j)
                    {
                        const QString replacementPath = executable->replacementFiles().at(j);
                        const QString absolutePath = QDir(project->projectDirectory()).absoluteFilePath(replacementPath);
                        const QFileInfo fileInfo(absolutePath);

                        Node *replacementFileNode = createNode(
                            NodeType::ReplacementFile,
                            fileInfo.fileName(),
                            replacementPath,
                            replacementsNode);

                        replacementFileNode->filePath = fileInfo.absoluteFilePath();
                        replacementFileNode->missing = !fileInfo.exists() || !fileInfo.isFile();

                        if (replacementFileNode->missing)
                            replacementFileNode->toolTip = QString("%1\nFile not found").arg(replacementPath);
                    }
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
            else if (declaration.type() == ProjectDeclarationType::Run)
            {
                const ProjectRun *run = project->run(declaration.name());

                if (run == nullptr)
                    continue;

                Node *runNode = createNode(
                    NodeType::Run,
                    run->name(),
                    QString("%1 step(s)").arg(run->steps().size()),
                    projectNode);

                for (int j = 0; j < run->steps().size(); ++j)
                {
                    const ProjectRunStep &step = run->steps().at(j);
                    QString stepText;

                    switch (step.type())
                    {
                    case ProjectRunStepType::ResetHard:
                        stepText = QStringLiteral("RESET HARD");
                        break;

                    case ProjectRunStepType::ResetSoft:
                        stepText = QStringLiteral("RESET SOFT");
                        break;

                    case ProjectRunStepType::LoadDisk:
                        stepText = QString("LOAD_DISK %1 %2")
                                       .arg(static_cast<int>(step.deviceNumber()))
                                       .arg(step.value());
                        break;

                    case ProjectRunStepType::EjectDisk:
                        stepText = QString("EJECT %1")
                                       .arg(static_cast<int>(step.deviceNumber()));
                        break;

                    case ProjectRunStepType::ExtractDisk:
                        stepText = QString("EXTRACT_DISK %1 %2")
                                       .arg(step.value(), step.fileName());
                        break;

                    case ProjectRunStepType::LoadPRG:
                        stepText = QString("LOAD_PRG %1").arg(step.value());
                        break;

                    case ProjectRunStepType::Type:
                        stepText = QString("TYPE `%1`").arg(step.value());

                        if (step.enter())
                            stepText.append(" ENTER");

                        break;

                    case ProjectRunStepType::WaitFor:
                        stepText = QString("WAIT FOR %1 TIMEOUT %2")
                                       .arg(step.value())
                                       .arg(step.timeoutSeconds());
                        break;

                    case ProjectRunStepType::Emulator:
                        stepText = QString("EMULATOR %1").arg(step.value());
                        break;
                    }

                    createNode(
                        NodeType::RunStep,
                        stepText,
                        QString("Step %1").arg(j + 1),
                        runNode);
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

    if (role == Qt::UserRole &&
        (node->type == NodeType::SourceFile || node->type == NodeType::ReplacementFile))
    {
        return node->filePath;
    }

    if (role == LanguageIdRole && node->type == NodeType::SourceFile)
        return node->languageId;

    if (role == DialectIdRole && node->type == NodeType::SourceFile)
        return node->dialectId;

    if (role == NodeKindRole)
    {
        if (node->type == NodeType::Project)
            return QStringLiteral("Project");

        if (node->type == NodeType::Source)
            return QStringLiteral("Source");

        if (node->type == NodeType::Executable)
            return QStringLiteral("Executable");

        if (node->type == NodeType::Replacements)
            return QStringLiteral("Replacements");

        if (node->type == NodeType::ReplacementFile)
            return QStringLiteral("ReplacementFile");

        if (node->type == NodeType::Run)
            return QStringLiteral("Run");

        return QString();
    }

    if (role == NodeNameRole)
        return node->text;

    if (role == Qt::ForegroundRole && node->missing)
        return QColor(Qt::red);

    if (role == Qt::DecorationRole)
    {
        if (node->missing)
            return QApplication::style()->standardIcon(QStyle::SP_MessageBoxWarning);

        if (!node->icon.isNull())
            return node->icon;

        QStyle::StandardPixmap standardPixmap = QStyle::SP_FileIcon;

        switch (node->type)
        {
        case NodeType::Project:
            standardPixmap = QStyle::SP_ComputerIcon;
            break;

        case NodeType::Source:
        case NodeType::Directory:
        case NodeType::Replacements:
            standardPixmap = QStyle::SP_DirIcon;
            break;

        case NodeType::SourceFile:
        case NodeType::ReplacementFile:
        case NodeType::DiskFile:
        case NodeType::RunStep:
            standardPixmap = QStyle::SP_FileIcon;
            break;

        case NodeType::Executable:
            standardPixmap = QStyle::SP_FileDialogDetailedView;
            break;

        case NodeType::ExecutableSource:
        case NodeType::DiskExecutable:
            standardPixmap = QStyle::SP_FileLinkIcon;
            break;

        case NodeType::Disk:
            standardPixmap = QStyle::SP_DriveHDIcon;
            break;

        case NodeType::Run:
            standardPixmap = QStyle::SP_MediaPlay;
            break;

        case NodeType::Root:
            return QVariant();
        }

        return QApplication::style()->standardIcon(standardPixmap);
    }

    return QVariant();
}

ProjectExplorerModel::Node *ProjectExplorerModel::createNode(
    NodeType type,
    const QString &text,
    const QString &toolTip,
    Node *parent,
    const QIcon &icon)
{
    Node *node = new Node();

    node->type = type;
    node->text = text;
    node->toolTip = toolTip;
    node->parent = parent;
    node->row = parent == nullptr ? 0 : parent->children.size();
    node->icon = icon;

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
    const QString &sourceDirectory,
    const QString &languageId,
    const QString &dialectId,
    LanguagePlugin *plugin)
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

    QString absoluteFilePath = QDir(sourceDirectory).absoluteFilePath(filePath);
    QFileInfo fileInfo(absoluteFilePath);

    QIcon sourceFileIcon;

    if (plugin != nullptr && plugin->supportsDialect(dialectId))
        sourceFileIcon = plugin->sourceFileIcon(dialectId);

    Node *fileNode = createNode(
        NodeType::SourceFile,
        fileName,
        filePath,
        parentNode,
        sourceFileIcon);

    fileNode->filePath = fileInfo.absoluteFilePath();
    fileNode->languageId = languageId;
    fileNode->dialectId = dialectId;
    fileNode->missing = !fileInfo.exists() || !fileInfo.isFile();

    if (fileNode->missing)
        fileNode->toolTip = QString("%1\nFile not found").arg(filePath);
}
