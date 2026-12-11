#pragma once

#include <QString>
#include <QStringList>


class ProjectSource
{
public:
    ProjectSource(const QString &name, const QString &languageId, const QString &dialectId);

    const QString &name() const;
    const QString &languageId() const;
    const QString &dialectId() const;
    const QString &directory() const;
    const QStringList &files() const;
    const QStringList &comments() const;

    void setName(const QString &name);
    void setLanguageId(const QString &languageId);
    void setDialectId(const QString &dialectId);
    void setDirectory(const QString &directory);
    void setFiles(const QStringList &files);
    void setComments(const QStringList &comments);

    void addFile(const QString &filePath);
    bool removeFile(int index);

    void addComment(const QString &comment);

private:
    QString m_name;
    QString m_languageId;
    QString m_dialectId;
    QString m_directory;
    QStringList m_files;
    QStringList m_comments;
};
