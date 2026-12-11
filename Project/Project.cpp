#include "Project.h"

#include <QDir>
#include <QFileInfo>


Project::Project()
{
}

const QString &Project::sourceDir() const
{
    return m_sourceDir;
}
const QString &Project::buildDir() const
{
    return m_buildDir;
}
QString Project::sourceBaseDirectory() const
{
    if (projectDirectory().isEmpty())
        return QString();

    return QDir(projectDirectory()).absoluteFilePath(m_sourceDir);
}
QString Project::sourceDirectory(const QString &sourceName) const
{
    const ProjectSource *projectSource = source(sourceName);

    if (projectSource == nullptr)
        return QString();

    const QString baseDirectory = sourceBaseDirectory();

    if (baseDirectory.isEmpty() || projectSource->directory().isEmpty())
        return baseDirectory;

    return QDir(baseDirectory).absoluteFilePath(projectSource->directory());
}
QString Project::sourceFilePath(const QString &sourceName, const QString &filePath) const
{
    const QString directory = sourceDirectory(sourceName);

    if (directory.isEmpty() || filePath.isEmpty())
        return QString();

    return QDir(directory).absoluteFilePath(filePath);
}
QString Project::buildDirectory() const
{
    if (projectDirectory().isEmpty())
        return QString();

    return QDir(projectDirectory()).absoluteFilePath(m_buildDir);
}
QString Project::buildOutputPath(const QString &outputPath) const
{
    const QString directory = buildDirectory();

    if (directory.isEmpty() || outputPath.isEmpty())
        return QString();

    return QDir(directory).absoluteFilePath(outputPath);
}

void Project::setSourceDir(const QString &sourceDir)
{
    m_sourceDir = sourceDir;
}
void Project::setBuildDir(const QString &buildDir)
{
    m_buildDir = buildDir;
}

const QString &Project::projectFilePath() const
{
    return m_projectFilePath;
}

QString Project::projectDirectory() const
{
    if (m_projectFilePath.isEmpty())
        return QString();

    return QFileInfo(m_projectFilePath).absolutePath();
}

void Project::setProjectFilePath(const QString &projectFilePath)
{
    if (projectFilePath.isEmpty())
        m_projectFilePath.clear();
    else
        m_projectFilePath = QFileInfo(projectFilePath).absoluteFilePath();
}

const QString &Project::name() const
{
    return m_name;
}

const QString &Project::version() const
{
    return m_version;
}

const QStringList &Project::comments() const
{
    return m_comments;
}

const QList<ProjectSource> &Project::sources() const
{
    return m_sources;
}

const QList<ProjectExecutable> &Project::executables() const
{
    return m_executables;
}

const QList<ProjectDisk> &Project::disks() const
{
    return m_disks;
}

const QList<ProjectDeclaration> &Project::declarations() const
{
    return m_declarations;
}

void Project::setName(const QString &name)
{
    m_name = name;
}

void Project::setVersion(const QString &version)
{
    m_version = version;
}

void Project::setComments(const QStringList &comments)
{
    m_comments = comments;
}

bool Project::addSource(const ProjectSource &source)
{
    if (source.name().isEmpty() || this->source(source.name()) != nullptr)
    {
        return false;
    }

    m_sources.append(source);
    m_declarations.append(ProjectDeclaration(ProjectDeclarationType::Source, source.name()));

    return true;
}

bool Project::addExecutable(const ProjectExecutable &executable)
{
    if (executable.name().isEmpty() || this->executable(executable.name()) != nullptr)
    {
        return false;
    }

    m_executables.append(executable);
    m_declarations.append(ProjectDeclaration(ProjectDeclarationType::Executable, executable.name()));

    return true;
}

bool Project::addDisk(const ProjectDisk &disk)
{
    if (disk.name().isEmpty() || this->disk(disk.name()) != nullptr)
    {
        return false;
    }

    m_disks.append(disk);
    m_declarations.append(ProjectDeclaration(ProjectDeclarationType::Disk, disk.name()));

    return true;
}

const ProjectSource *Project::source(const QString &name) const
{
    for (int i = 0; i < m_sources.size(); ++i)
    {
        if (m_sources.at(i).name() == name)
        {
            return &m_sources.at(i);
        }
    }

    return nullptr;
}

const ProjectExecutable *Project::executable(const QString &name) const
{
    for (int i = 0; i < m_executables.size(); ++i)
    {
        if (m_executables.at(i).name() == name)
        {
            return &m_executables.at(i);
        }
    }

    return nullptr;
}

const ProjectDisk *Project::disk(const QString &name) const
{
    for (int i = 0; i < m_disks.size(); ++i)
    {
        if (m_disks.at(i).name() == name)
        {
            return &m_disks.at(i);
        }
    }

    return nullptr;
}


bool Project::renameSource(const QString &oldName, const QString &newName)
{
    if (oldName == newName)
    {
        return source(oldName) != nullptr;
    }

    if (newName.isEmpty() || source(newName) != nullptr)
    {
        return false;
    }

    int sourceIndex = -1;

    for (int i = 0; i < m_sources.size(); ++i)
    {
        if (m_sources.at(i).name() == oldName)
        {
            sourceIndex = i;
            break;
        }
    }

    if (sourceIndex < 0)
    {
        return false;
    }

    m_sources[sourceIndex].setName(newName);

    for (int i = 0; i < m_executables.size(); ++i)
    {
        QStringList sources = m_executables.at(i).sources();

        for (int j = 0; j < sources.size(); ++j)
        {
            if (sources.at(j) == oldName)
            {
                sources[j] = newName;
            }
        }

        m_executables[i].setSources(sources);
    }

    for (int i = 0; i < m_declarations.size(); ++i)
    {
        if (m_declarations.at(i).type() == ProjectDeclarationType::Source && m_declarations.at(i).name() == oldName)
        {
            m_declarations[i].setName(newName);
            break;
        }
    }

    return true;
}

bool Project::renameExecutable(const QString &oldName, const QString &newName)
{
    if (oldName == newName)
    {
        return executable(oldName) != nullptr;
    }

    if (newName.isEmpty() || executable(newName) != nullptr)
    {
        return false;
    }

    int executableIndex = -1;

    for (int i = 0; i < m_executables.size(); ++i)
    {
        if (m_executables.at(i).name() == oldName)
        {
            executableIndex = i;
            break;
        }
    }

    if (executableIndex < 0)
    {
        return false;
    }

    m_executables[executableIndex].setName(newName);

    for (int i = 0; i < m_disks.size(); ++i)
    {
        QStringList executables = m_disks.at(i).executables();

        for (int j = 0; j < executables.size(); ++j)
        {
            if (executables.at(j) == oldName)
            {
                executables[j] = newName;
            }
        }

        m_disks[i].setExecutables(executables);
    }

    for (int i = 0; i < m_declarations.size(); ++i)
    {
        if (m_declarations.at(i).type() == ProjectDeclarationType::Executable && m_declarations.at(i).name() == oldName)
        {
            m_declarations[i].setName(newName);
            break;
        }
    }

    return true;
}

bool Project::renameDisk(const QString &oldName, const QString &newName)
{
    if (oldName == newName)
    {
        return disk(oldName) != nullptr;
    }

    if (newName.isEmpty() || disk(newName) != nullptr)
    {
        return false;
    }

    int diskIndex = -1;

    for (int i = 0; i < m_disks.size(); ++i)
    {
        if (m_disks.at(i).name() == oldName)
        {
            diskIndex = i;
            break;
        }
    }

    if (diskIndex < 0)
    {
        return false;
    }

    m_disks[diskIndex].setName(newName);

    for (int i = 0; i < m_declarations.size(); ++i)
    {
        if (m_declarations.at(i).type() == ProjectDeclarationType::Disk && m_declarations.at(i).name() == oldName)
        {
            m_declarations[i].setName(newName);
            break;
        }
    }

    return true;
}


bool Project::removeSource(const QString &name, bool removeFromExecutables)
{
    int sourceIndex = -1;

    for (int i = 0; i < m_sources.size(); ++i)
    {
        if (m_sources.at(i).name() == name)
        {
            sourceIndex = i;
            break;
        }
    }

    if (sourceIndex < 0)
        return false;

    for (int i = 0; i < m_executables.size(); ++i)
    {
        if (!m_executables.at(i).sources().contains(name))
            continue;

        if (!removeFromExecutables)
            return false;

        QStringList sources = m_executables.at(i).sources();
        sources.removeAll(name);
        m_executables[i].setSources(sources);
    }

    m_sources.removeAt(sourceIndex);

    for (int i = 0; i < m_declarations.size(); ++i)
    {
        if (m_declarations.at(i).type() == ProjectDeclarationType::Source && m_declarations.at(i).name() == name)
        {
            m_declarations.removeAt(i);
            break;
        }
    }

    return true;
}

bool Project::removeExecutable(const QString &name)
{
    int executableIndex = -1;

    for (int i = 0; i < m_executables.size(); ++i)
    {
        if (m_executables.at(i).name() == name)
        {
            executableIndex = i;
            break;
        }
    }

    if (executableIndex < 0)
    {
        return false;
    }

    for (int i = 0; i < m_disks.size(); ++i)
    {
        if (m_disks.at(i).executables().contains(name))
        {
            return false;
        }
    }

    m_executables.removeAt(executableIndex);

    for (int i = 0; i < m_declarations.size(); ++i)
    {
        if (m_declarations.at(i).type() == ProjectDeclarationType::Executable && m_declarations.at(i).name() == name)
        {
            m_declarations.removeAt(i);
            break;
        }
    }

    return true;
}

bool Project::removeDisk(const QString &name)
{
    int diskIndex = -1;

    for (int i = 0; i < m_disks.size(); ++i)
    {
        if (m_disks.at(i).name() == name)
        {
            diskIndex = i;
            break;
        }
    }

    if (diskIndex < 0)
    {
        return false;
    }

    m_disks.removeAt(diskIndex);

    for (int i = 0; i < m_declarations.size(); ++i)
    {
        if (m_declarations.at(i).type() == ProjectDeclarationType::Disk && m_declarations.at(i).name() == name)
        {
            m_declarations.removeAt(i);
            break;
        }
    }

    return true;
}

QStringList Project::requiredLanguageIds() const
{
    QStringList languageIds;

    for (int i = 0; i < m_sources.size(); ++i)
    {
        if (!languageIds.contains(m_sources.at(i).languageId()))
        {
            languageIds.append(m_sources.at(i).languageId());
        }
    }

    return languageIds;
}

QStringList Project::requiredLanguageIds(const QString &executableName) const
{
    QStringList languageIds;
    const ProjectExecutable *projectExecutable = executable(executableName);

    if (projectExecutable == nullptr)
    {
        return languageIds;
    }

    for (int i = 0; i < projectExecutable->sources().size(); ++i)
    {
        const ProjectSource *projectSource = source(projectExecutable->sources().at(i));

        if (projectSource != nullptr && !languageIds.contains(projectSource->languageId()))
        {
            languageIds.append(projectSource->languageId());
        }
    }

    return languageIds;
}

bool Project::addSourceFile(const QString &sourceName, const QString &filePath)
{
    if (filePath.isEmpty())
        return false;

    int sourceIndex = -1;

    for (int i = 0; i < m_sources.size(); ++i)
    {
        if (m_sources.at(i).name() == sourceName)
        {
            sourceIndex = i;
            break;
        }
    }

    if (sourceIndex < 0)
        return false;

    if (m_sources.at(sourceIndex).files().contains(filePath))
        return false;

    QStringList files = m_sources.at(sourceIndex).files();
    files.append(filePath);

    m_sources[sourceIndex].setFiles(files);

    return true;
}


const QString &Project::defaultRun() const
{
    return m_defaultRun;
}

void Project::setDefaultRun(const QString &defaultRun)
{
    m_defaultRun = defaultRun;
}

const QList<ProjectRun> &Project::runs() const
{
    return m_runs;
}


bool Project::addRun(const ProjectRun &run)
{
    if (run.name().isEmpty() || this->run(run.name()) != nullptr)
        return false;

    m_runs.append(run);
    m_declarations.append(ProjectDeclaration(ProjectDeclarationType::Run, run.name()));

    return true;
}


const ProjectRun *Project::run(const QString &name) const
{
    for (int i = 0; i < m_runs.size(); ++i)
    {
        if (m_runs.at(i).name() == name)
            return &m_runs.at(i);
    }

    return nullptr;
}


bool Project::renameRun(const QString &oldName, const QString &newName)
{
    if (oldName == newName)
        return run(oldName) != nullptr;

    if (newName.isEmpty() || run(newName) != nullptr)
        return false;

    int runIndex = -1;

    for (int i = 0; i < m_runs.size(); ++i)
    {
        if (m_runs.at(i).name() == oldName)
        {
            runIndex = i;
            break;
        }
    }

    if (runIndex < 0)
        return false;

    m_runs[runIndex].setName(newName);

    if (m_defaultRun == oldName)
        m_defaultRun = newName;

    for (int i = 0; i < m_declarations.size(); ++i)
    {
        if (m_declarations.at(i).type() == ProjectDeclarationType::Run && m_declarations.at(i).name() == oldName)
        {
            m_declarations[i].setName(newName);
            break;
        }
    }

    return true;
}


bool Project::removeRun(const QString &name)
{
    int runIndex = -1;

    for (int i = 0; i < m_runs.size(); ++i)
    {
        if (m_runs.at(i).name() == name)
        {
            runIndex = i;
            break;
        }
    }

    if (runIndex < 0)
        return false;

    m_runs.removeAt(runIndex);

    if (m_defaultRun == name)
        m_defaultRun.clear();

    for (int i = 0; i < m_declarations.size(); ++i)
    {
        if (m_declarations.at(i).type() == ProjectDeclarationType::Run && m_declarations.at(i).name() == name)
        {
            m_declarations.removeAt(i);
            break;
        }
    }

    return true;
}


