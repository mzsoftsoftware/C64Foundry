#pragma once

#include <QString>
#include <QStringList>


class ProjectDisk
{
public:
    ProjectDisk(const QString &name, const QString &output);

    const QString &name() const;
    const QString &output() const;
    const QStringList &executables() const;
    const QStringList &files() const;
    const QStringList &comments() const;

    void setName(const QString &name);
    void setOutput(const QString &output);
    void setExecutables(const QStringList &executables);
    void setFiles(const QStringList &files);
    void setComments(const QStringList &comments);

    void addExecutable(const QString &executableName);
    bool removeExecutable(int index);

    void addFile(const QString &filePath);
    bool removeFile(int index);

    void addComment(const QString &comment);

private:
    QString m_name;
    QString m_output;
    QStringList m_executables;
    QStringList m_files;
    QStringList m_comments;
};
