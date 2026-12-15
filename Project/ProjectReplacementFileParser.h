#pragma once

#include <QList>
#include <QString>

struct ProjectReplacement
{
    QString placeholder;
    QString value;
    QString filePath;
    int line = 0;
};

class ProjectReplacementFileParser
{
public:
    static bool parseFile(const QString &filePath, QList<ProjectReplacement> &replacements, QString &errorMessage, int &errorLine, int &errorColumn);
};
