#include "ProjectDisk.h"


ProjectDisk::ProjectDisk(const QString &name, const QString &output)
    : m_name(name),
    m_output(output)
{
}

const QString &ProjectDisk::name() const
{
    return m_name;
}

const QString &ProjectDisk::output() const
{
    return m_output;
}

const QStringList &ProjectDisk::executables() const
{
    return m_executables;
}

const QStringList &ProjectDisk::files() const
{
    return m_files;
}

const QStringList &ProjectDisk::comments() const
{
    return m_comments;
}

void ProjectDisk::setName(const QString &name)
{
    m_name = name;
}

void ProjectDisk::setOutput(const QString &output)
{
    m_output = output;
}

void ProjectDisk::setExecutables(const QStringList &executables)
{
    m_executables = executables;
}

void ProjectDisk::setFiles(const QStringList &files)
{
    m_files = files;
}

void ProjectDisk::setComments(const QStringList &comments)
{
    m_comments = comments;
}

void ProjectDisk::addExecutable(const QString &executableName)
{
    m_executables.append(executableName);
}

bool ProjectDisk::removeExecutable(int index)
{
    if (index < 0 || index >= m_executables.size())
    {
        return false;
    }

    m_executables.removeAt(index);

    return true;
}

void ProjectDisk::addFile(const QString &filePath)
{
    m_files.append(filePath);
}

bool ProjectDisk::removeFile(int index)
{
    if (index < 0 || index >= m_files.size())
    {
        return false;
    }

    m_files.removeAt(index);

    return true;
}

void ProjectDisk::addComment(const QString &comment)
{
    m_comments.append(comment);
}
