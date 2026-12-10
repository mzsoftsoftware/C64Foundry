#pragma once

#include <QString>
#include <QStringList>


class ProjectExecutable
{
public:
    ProjectExecutable(const QString &name, const QString &output);

    const QString &name() const;
    const QString &output() const;
    const QStringList &sources() const;
    const QStringList &comments() const;

    void setName(const QString &name);
    void setOutput(const QString &output);
    void setSources(const QStringList &sources);
    void setComments(const QStringList &comments);

    void addSource(const QString &sourceName);
    bool removeSource(int index);

    void addComment(const QString &comment);

private:
    QString m_name;
    QString m_output;
    QStringList m_sources;
    QStringList m_comments;
};
