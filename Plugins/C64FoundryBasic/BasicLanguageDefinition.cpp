#include "BasicLanguageDefinition.h"


bool BasicLanguageDefinition::supportsDialect(const QString &dialectId)
{
    return dialectId == QStringLiteral("V2") || dialectId == QStringLiteral("HARE");
}


const QStringList &BasicLanguageDefinition::keywords(const QString &dialectId)
{
    static const QStringList basicKeywords = {
        QStringLiteral("END"),
        QStringLiteral("FOR"),
        QStringLiteral("NEXT"),
        QStringLiteral("DATA"),
        QStringLiteral("INPUT"),
        QStringLiteral("DIM"),
        QStringLiteral("READ"),
        QStringLiteral("LET"),
        QStringLiteral("GOTO"),
        QStringLiteral("RUN"),
        QStringLiteral("IF"),
        QStringLiteral("RESTORE"),
        QStringLiteral("GOSUB"),
        QStringLiteral("RETURN"),
        QStringLiteral("REM"),
        QStringLiteral("STOP"),
        QStringLiteral("ON"),
        QStringLiteral("WAIT"),
        QStringLiteral("LOAD"),
        QStringLiteral("SAVE"),
        QStringLiteral("VERIFY"),
        QStringLiteral("DEF"),
        QStringLiteral("POKE"),
        QStringLiteral("PRINT"),
        QStringLiteral("CONT"),
        QStringLiteral("LIST"),
        QStringLiteral("CLR"),
        QStringLiteral("CMD"),
        QStringLiteral("SYS"),
        QStringLiteral("OPEN"),
        QStringLiteral("CLOSE"),
        QStringLiteral("GET"),
        QStringLiteral("NEW"),
        QStringLiteral("TO"),
        QStringLiteral("FN"),
        QStringLiteral("SPC"),
        QStringLiteral("TAB"),
        QStringLiteral("THEN"),
        QStringLiteral("NOT"),
        QStringLiteral("STEP"),
        QStringLiteral("AND"),
        QStringLiteral("OR")
    };

    static const QStringList emptyList;

    if (!supportsDialect(dialectId))
        return emptyList;

    return basicKeywords;
}


const QStringList &BasicLanguageDefinition::functions(const QString &dialectId)
{
    static const QStringList basicFunctions = {
        QStringLiteral("SGN"),
        QStringLiteral("INT"),
        QStringLiteral("ABS"),
        QStringLiteral("USR"),
        QStringLiteral("FRE"),
        QStringLiteral("POS"),
        QStringLiteral("SQR"),
        QStringLiteral("RND"),
        QStringLiteral("LOG"),
        QStringLiteral("EXP"),
        QStringLiteral("COS"),
        QStringLiteral("SIN"),
        QStringLiteral("TAN"),
        QStringLiteral("ATN"),
        QStringLiteral("PEEK"),
        QStringLiteral("LEN"),
        QStringLiteral("STR$"),
        QStringLiteral("VAL"),
        QStringLiteral("ASC"),
        QStringLiteral("CHR$"),
        QStringLiteral("LEFT$"),
        QStringLiteral("RIGHT$"),
        QStringLiteral("MID$")
    };

    static const QStringList emptyList;

    if (!supportsDialect(dialectId))
        return emptyList;

    return basicFunctions;
}


bool BasicLanguageDefinition::isKeyword(const QString &word, const QString &dialectId)
{
    const QStringList &availableKeywords = keywords(dialectId);

    for (const QString &keyword : availableKeywords)
    {
        if (keyword.compare(word, Qt::CaseInsensitive) == 0)
            return true;
    }

    return false;
}


bool BasicLanguageDefinition::isFunction(const QString &word, const QString &dialectId)
{
    const QStringList &availableFunctions = functions(dialectId);

    for (const QString &function : availableFunctions)
    {
        if (function.compare(word, Qt::CaseInsensitive) == 0)
            return true;
    }

    return false;
}


bool BasicLanguageDefinition::isKnownWord(const QString &word, const QString &dialectId)
{
    return isKeyword(word, dialectId) || isFunction(word, dialectId);
}


BasicLanguageElementType BasicLanguageDefinition::elementType(const QString &word, const QString &dialectId)
{
    if (isKeyword(word, dialectId))
        return BasicLanguageElementType::Keyword;

    if (isFunction(word, dialectId))
        return BasicLanguageElementType::Function;

    return BasicLanguageElementType::Unknown;
}


const QStringList &BasicLanguageDefinition::statementCommands(const QString &dialectId)
{
    static const QStringList basicStatementCommands = {
        QStringLiteral("END"),
        QStringLiteral("FOR"),
        QStringLiteral("NEXT"),
        QStringLiteral("DATA"),
        QStringLiteral("INPUT"),
        QStringLiteral("DIM"),
        QStringLiteral("READ"),
        QStringLiteral("LET"),
        QStringLiteral("GOTO"),
        QStringLiteral("RUN"),
        QStringLiteral("IF"),
        QStringLiteral("RESTORE"),
        QStringLiteral("GOSUB"),
        QStringLiteral("RETURN"),
        QStringLiteral("REM"),
        QStringLiteral("STOP"),
        QStringLiteral("ON"),
        QStringLiteral("WAIT"),
        QStringLiteral("LOAD"),
        QStringLiteral("SAVE"),
        QStringLiteral("VERIFY"),
        QStringLiteral("DEF"),
        QStringLiteral("POKE"),
        QStringLiteral("PRINT"),
        QStringLiteral("CONT"),
        QStringLiteral("LIST"),
        QStringLiteral("CLR"),
        QStringLiteral("CMD"),
        QStringLiteral("SYS"),
        QStringLiteral("OPEN"),
        QStringLiteral("CLOSE"),
        QStringLiteral("GET"),
        QStringLiteral("NEW")
    };

    static const QStringList emptyList;

    if (!supportsDialect(dialectId))
        return emptyList;

    return basicStatementCommands;
}


bool BasicLanguageDefinition::isStatementCommand(const QString &word, const QString &dialectId)
{
    const QStringList &availableCommands = statementCommands(dialectId);

    for (const QString &command : availableCommands)
    {
        if (command.compare(word, Qt::CaseInsensitive) == 0)
            return true;
    }

    return false;
}
