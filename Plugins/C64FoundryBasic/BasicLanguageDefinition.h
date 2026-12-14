#pragma once

#include <QChar>
#include <QString>
#include <QStringList>


enum class BasicLanguageElementType
{
    Unknown,
    Keyword,
    Function
};


class BasicLanguageDefinition
{
public:
    static bool supportsDialect(const QString &dialectId);

    static const QStringList &keywords(const QString &dialectId);
    static const QStringList &functions(const QString &dialectId);
    static const QStringList &statementCommands(const QString &dialectId);

    static bool isKeyword(const QString &word, const QString &dialectId);
    static bool isFunction(const QString &word, const QString &dialectId);
    static bool isKnownWord(const QString &word, const QString &dialectId);
    static bool isStatementCommand(const QString &word, const QString &dialectId);

    static BasicLanguageElementType elementType(const QString &word, const QString &dialectId);

    static int tokenValue(const QString &word, const QString &dialectId);
    static int operatorTokenValue(QChar character, const QString &dialectId);
};
