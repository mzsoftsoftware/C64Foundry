#pragma once

#include <QChar>
#include <QList>
#include <QString>

#include "Language/LanguagePlugin.h"
#include "BasicPreProcessor.h"
#include "BasicTokenizer.h"


class BasicSyntaxChecker
{
public:
    LanguageBuildResult check(const BasicPreProcessorResult &source) const;

private:
    struct BasicJumpTarget
    {
        int target = 0;
        QString filePath;
        int line = 0;
        int column = 0;
    };

    static bool isBasicDigit(QChar character);
    static bool isBasicWordCharacter(QChar character);

    static void appendDiagnostic(LanguageBuildResult &result, const QString &message, const QString &filePath, int line, int column);

    static int findBasicThenPosition(const QString &statement, int startPosition);
    static bool isBasicVariableAssignment(const QString &statement, int position);

    static bool validateBasicStatement(const QString &statement, const QString &dialectId, const QString &filePath, int physicalLine, int column, bool allowLineNumber, LanguageBuildResult &result);
    static void validateBasicLineStatements(const QString &statement, const QString &dialectId, const QString &filePath, int physicalLine, int column, LanguageBuildResult &result);

    static void collectJumpTargets(const QString &statement, const QString &filePath, int physicalLine, QList<BasicJumpTarget> &jumpTargets);
    static void collectLineJumpTargets(const QString &statement, const QString &filePath, int physicalLine, QList<BasicJumpTarget> &jumpTargets);
};
