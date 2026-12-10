#include "Project.h"


Project::Project()
{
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

ProjectSource *Project::source(const QString &name)
{
    for (int i = 0; i < m_sources.size(); ++i)
    {
        if (m_sources.at(i).name() == name)
        {
            return &m_sources[i];
        }
    }

    return nullptr;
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

ProjectExecutable *Project::executable(const QString &name)
{
    for (int i = 0; i < m_executables.size(); ++i)
    {
        if (m_executables.at(i).name() == name)
        {
            return &m_executables[i];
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

ProjectDisk *Project::disk(const QString &name)
{
    for (int i = 0; i < m_disks.size(); ++i)
    {
        if (m_disks.at(i).name() == name)
        {
            return &m_disks[i];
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
    if (newName.isEmpty() || source(newName) != nullptr)
    {
        return false;
    }

    ProjectSource *projectSource = source(oldName);

    if (projectSource == nullptr)
    {
        return false;
    }

    projectSource->setName(newName);

    for (int i = 0; i < m_declarations.size(); ++i)
    {
        if (m_declarations[i].type() == ProjectDeclarationType::Source && m_declarations[i].name() == oldName)
        {
            m_declarations[i].setName(newName);
            break;
        }
    }

    return true;
}

bool Project::renameExecutable(const QString &oldName, const QString &newName)
{
    if (newName.isEmpty() || executable(newName) != nullptr)
    {
        return false;
    }

    ProjectExecutable *projectExecutable = executable(oldName);

    if (projectExecutable == nullptr)
    {
        return false;
    }

    projectExecutable->setName(newName);

    for (int i = 0; i < m_declarations.size(); ++i)
    {
        if (m_declarations[i].type() == ProjectDeclarationType::Executable && m_declarations[i].name() == oldName)
        {
            m_declarations[i].setName(newName);
            break;
        }
    }

    return true;
}

bool Project::renameDisk(const QString &oldName, const QString &newName)
{
    if (newName.isEmpty() || disk(newName) != nullptr)
    {
        return false;
    }

    ProjectDisk *projectDisk = disk(oldName);

    if (projectDisk == nullptr)
    {
        return false;
    }

    projectDisk->setName(newName);

    for (int i = 0; i < m_declarations.size(); ++i)
    {
        if (m_declarations[i].type() == ProjectDeclarationType::Disk && m_declarations[i].name() == oldName)
        {
            m_declarations[i].setName(newName);
            break;
        }
    }

    return true;
}

bool Project::removeSource(const QString &name)
{
    for (int i = 0; i < m_sources.size(); ++i)
    {
        if (m_sources.at(i).name() == name)
        {
            m_sources.removeAt(i);

            for (int j = 0; j < m_executables.size(); ++j)
            {
                QStringList sources = m_executables[j].sources();
                sources.removeAll(name);
                m_executables[j].setSources(sources);
            }

            for (int j = 0; j < m_declarations.size(); ++j)
            {
                if (m_declarations.at(j).type() == ProjectDeclarationType::Source && m_declarations.at(j).name() == name)
                {
                    m_declarations.removeAt(j);
                    break;
                }
            }

            return true;
        }
    }

    return false;
}

bool Project::removeExecutable(const QString &name)
{
    for (int i = 0; i < m_executables.size(); ++i)
    {
        if (m_executables.at(i).name() == name)
        {
            m_executables.removeAt(i);

            for (int j = 0; j < m_disks.size(); ++j)
            {
                QStringList executables = m_disks[j].executables();
                executables.removeAll(name);
                m_disks[j].setExecutables(executables);
            }

            for (int j = 0; j < m_declarations.size(); ++j)
            {
                if (m_declarations.at(j).type() == ProjectDeclarationType::Executable && m_declarations.at(j).name() == name)
                {
                    m_declarations.removeAt(j);
                    break;
                }
            }

            return true;
        }
    }

    return false;
}

bool Project::removeDisk(const QString &name)
{
    for (int i = 0; i < m_disks.size(); ++i)
    {
        if (m_disks.at(i).name() == name)
        {
            m_disks.removeAt(i);

            for (int j = 0; j < m_declarations.size(); ++j)
            {
                if (m_declarations.at(j).type() == ProjectDeclarationType::Disk && m_declarations.at(j).name() == name)
                {
                    m_declarations.removeAt(j);
                    break;
                }
            }

            return true;
        }
    }

    return false;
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
