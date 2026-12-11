#include "ProjectSource.h"


ProjectSource::ProjectSource(const QString &name, const QString &languageId, const QString &dialectId)
    : m_name(name),
    m_languageId(languageId),
    m_dialectId(dialectId)
{
}

const QString &ProjectSource::name() const
{
    return m_name;
}

const QString &ProjectSource::languageId() const
{
    return m_languageId;
}

const QString &ProjectSource::dialectId() const
{
    return m_dialectId;
}

const QStringList &ProjectSource::files() const
{
    return m_files;
}

const QStringList &ProjectSource::comments() const
{
    return m_comments;
}

void ProjectSource::setName(const QString &name)
{
    m_name = name;
}

void ProjectSource::setLanguageId(const QString &languageId)
{
    m_languageId = languageId;
}

void ProjectSource::setDialectId(const QString &dialectId)
{
    m_dialectId = dialectId;
}

void ProjectSource::setFiles(const QStringList &files)
{
    m_files = files;
}

void ProjectSource::setComments(const QStringList &comments)
{
    m_comments = comments;
}

void ProjectSource::addFile(const QString &filePath)
{
    m_files.append(filePath);
}

bool ProjectSource::removeFile(int index)
{
    if (index < 0 || index >= m_files.size())
    {
        return false;
    }

    m_files.removeAt(index);

    return true;
}

void ProjectSource::addComment(const QString &comment)
{
    m_comments.append(comment);
}

const QString &ProjectSource::directory() const
{
    return m_directory;
}
void ProjectSource::setDirectory(const QString &directory)
{
    m_directory = directory;
}
