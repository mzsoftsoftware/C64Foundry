#include "ProjectExecutable.h"

ProjectExecutable::ProjectExecutable(const QString &name, const QString &output)
    : m_name(name),
    m_output(output)
{
}

const QString &ProjectExecutable::name() const
{
    return m_name;
}

const QString &ProjectExecutable::output() const
{
    return m_output;
}

const QStringList &ProjectExecutable::sources() const
{
    return m_sources;
}

const QStringList &ProjectExecutable::comments() const
{
    return m_comments;
}

bool ProjectExecutable::removeRem() const
{
    return m_removeRem;
}

const QStringList &ProjectExecutable::replacementFiles() const
{
    return m_replacementFiles;
}

void ProjectExecutable::setName(const QString &name)
{
    m_name = name;
}

void ProjectExecutable::setOutput(const QString &output)
{
    m_output = output;
}

void ProjectExecutable::setSources(const QStringList &sources)
{
    m_sources = sources;
}

void ProjectExecutable::setComments(const QStringList &comments)
{
    m_comments = comments;
}

void ProjectExecutable::setRemoveRem(bool removeRem)
{
    m_removeRem = removeRem;
}

void ProjectExecutable::setReplacementFiles(const QStringList &replacementFiles)
{
    m_replacementFiles = replacementFiles;
}

void ProjectExecutable::addSource(const QString &sourceName)
{
    m_sources.append(sourceName);
}

bool ProjectExecutable::removeSource(int index)
{
    if (index < 0 || index >= m_sources.size())
        return false;

    m_sources.removeAt(index);
    return true;
}

void ProjectExecutable::addComment(const QString &comment)
{
    m_comments.append(comment);
}
