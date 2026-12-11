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
    bool removeRem() const;
    const QString &replacements() const;

    void setName(const QString &name);
    void setOutput(const QString &output);
    void setSources(const QStringList &sources);
    void setComments(const QStringList &comments);
    void setRemoveRem(bool removeRem);
    void setReplacements(const QString &replacements);

    void addSource(const QString &sourceName);
    bool removeSource(int index);

    void addComment(const QString &comment);

private:
    QString m_name;
    QString m_output;
    QStringList m_sources;
    QStringList m_comments;
    bool m_removeRem = false;
    QString m_replacements;
};
