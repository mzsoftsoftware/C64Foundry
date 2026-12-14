#include "BasicLanguageDefinition.h"

#include <QHash>


bool BasicLanguageDefinition::supportsDialect(const QString &dialectId)
{
    return dialectId == QStringLiteral("V2") || dialectId == QStringLiteral("HARE");
}



const QStringList &BasicLanguageDefinition::keywords(const QString &dialectId)
{
    static const QStringList basicV2Keywords = {
        QStringLiteral("END"), QStringLiteral("FOR"), QStringLiteral("NEXT"), QStringLiteral("DATA"),
        QStringLiteral("INPUT"), QStringLiteral("DIM"), QStringLiteral("READ"), QStringLiteral("LET"),
        QStringLiteral("GOTO"), QStringLiteral("RUN"), QStringLiteral("IF"), QStringLiteral("RESTORE"),
        QStringLiteral("GOSUB"), QStringLiteral("RETURN"), QStringLiteral("REM"), QStringLiteral("STOP"),
        QStringLiteral("ON"), QStringLiteral("WAIT"), QStringLiteral("LOAD"), QStringLiteral("SAVE"),
        QStringLiteral("VERIFY"), QStringLiteral("DEF"), QStringLiteral("POKE"), QStringLiteral("PRINT"),
        QStringLiteral("CONT"), QStringLiteral("LIST"), QStringLiteral("CLR"), QStringLiteral("CMD"),
        QStringLiteral("SYS"), QStringLiteral("OPEN"), QStringLiteral("CLOSE"), QStringLiteral("GET"),
        QStringLiteral("NEW"), QStringLiteral("TO"), QStringLiteral("FN"), QStringLiteral("SPC"),
        QStringLiteral("TAB"), QStringLiteral("THEN"), QStringLiteral("NOT"), QStringLiteral("STEP"),
        QStringLiteral("AND"), QStringLiteral("OR")
    };

    static const QStringList hareKeywords = {
        QStringLiteral("END"), QStringLiteral("FOR"), QStringLiteral("NEXT"),
        QStringLiteral("INPUT"), QStringLiteral("GET"), QStringLiteral("POKE"),
        QStringLiteral("SYS"), QStringLiteral("GOTO"), QStringLiteral("CLR"),
        QStringLiteral("GOSUB"), QStringLiteral("RETURN"), QStringLiteral("IF"),
        QStringLiteral("THEN"), QStringLiteral("THENGOTO"), QStringLiteral("LOAD"),
        QStringLiteral("SAVE"), QStringLiteral("REM"), QStringLiteral("LET"),
        QStringLiteral("RND"), QStringLiteral("CMD"), QStringLiteral("CMD0"),
        QStringLiteral("CMD1"), QStringLiteral("PRINT"),
        QStringLiteral("GO0"), QStringLiteral("GO1"), QStringLiteral("GO2"),
        QStringLiteral("GO3"), QStringLiteral("GO4"), QStringLiteral("GO5"),
        QStringLiteral("GO6"), QStringLiteral("GO7"), QStringLiteral("GO8"),
        QStringLiteral("GO9"), QStringLiteral("GO10"), QStringLiteral("GO11"),
        QStringLiteral("GO12"), QStringLiteral("GO13"), QStringLiteral("GO14"),
        QStringLiteral("GO15")
    };

    static const QStringList emptyList;

    if (dialectId == QStringLiteral("V2"))
        return basicV2Keywords;

    if (dialectId == QStringLiteral("HARE"))
        return hareKeywords;

    return emptyList;
}

const QStringList &BasicLanguageDefinition::functions(const QString &dialectId)
{
    static const QStringList basicV2Functions = {
        QStringLiteral("SGN"), QStringLiteral("INT"), QStringLiteral("ABS"), QStringLiteral("USR"),
        QStringLiteral("FRE"), QStringLiteral("POS"), QStringLiteral("SQR"), QStringLiteral("RND"),
        QStringLiteral("LOG"), QStringLiteral("EXP"), QStringLiteral("COS"), QStringLiteral("SIN"),
        QStringLiteral("TAN"), QStringLiteral("ATN"), QStringLiteral("PEEK"), QStringLiteral("LEN"),
        QStringLiteral("STR$"), QStringLiteral("VAL"), QStringLiteral("ASC"), QStringLiteral("CHR$"),
        QStringLiteral("LEFT$"), QStringLiteral("RIGHT$"), QStringLiteral("MID$")
    };

    static const QStringList hareFunctions = {
        QStringLiteral("AND"), QStringLiteral("OR"), QStringLiteral("PEEK"),
        QStringLiteral("VAL"), QStringLiteral("LEN"), QStringLiteral("ASC"),
        QStringLiteral("CHR$"), QStringLiteral("STR$")
    };

    static const QStringList emptyList;

    if (dialectId == QStringLiteral("V2"))
        return basicV2Functions;

    if (dialectId == QStringLiteral("HARE"))
        return hareFunctions;

    return emptyList;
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
    static const QStringList basicV2StatementCommands = {
        QStringLiteral("END"), QStringLiteral("FOR"), QStringLiteral("NEXT"), QStringLiteral("DATA"),
        QStringLiteral("INPUT"), QStringLiteral("DIM"), QStringLiteral("READ"), QStringLiteral("LET"),
        QStringLiteral("GOTO"), QStringLiteral("RUN"), QStringLiteral("IF"), QStringLiteral("RESTORE"),
        QStringLiteral("GOSUB"), QStringLiteral("RETURN"), QStringLiteral("REM"), QStringLiteral("STOP"),
        QStringLiteral("ON"), QStringLiteral("WAIT"), QStringLiteral("LOAD"), QStringLiteral("SAVE"),
        QStringLiteral("VERIFY"), QStringLiteral("DEF"), QStringLiteral("POKE"), QStringLiteral("PRINT"),
        QStringLiteral("CONT"), QStringLiteral("LIST"), QStringLiteral("CLR"), QStringLiteral("CMD"),
        QStringLiteral("SYS"), QStringLiteral("OPEN"), QStringLiteral("CLOSE"), QStringLiteral("GET"),
        QStringLiteral("NEW")
    };

    static const QStringList hareStatementCommands = {
        QStringLiteral("END"), QStringLiteral("FOR"), QStringLiteral("NEXT"),
        QStringLiteral("INPUT"), QStringLiteral("GET"), QStringLiteral("POKE"),
        QStringLiteral("SYS"), QStringLiteral("GOTO"), QStringLiteral("CLR"),
        QStringLiteral("GOSUB"), QStringLiteral("RETURN"), QStringLiteral("IF"),
        QStringLiteral("LOAD"), QStringLiteral("SAVE"), QStringLiteral("REM"),
        QStringLiteral("LET"), QStringLiteral("RND"), QStringLiteral("CMD"),
        QStringLiteral("CMD0"), QStringLiteral("CMD1"), QStringLiteral("PRINT"),
        QStringLiteral("GO0"), QStringLiteral("GO1"), QStringLiteral("GO2"),
        QStringLiteral("GO3"), QStringLiteral("GO4"), QStringLiteral("GO5"),
        QStringLiteral("GO6"), QStringLiteral("GO7"), QStringLiteral("GO8"),
        QStringLiteral("GO9"), QStringLiteral("GO10"), QStringLiteral("GO11"),
        QStringLiteral("GO12"), QStringLiteral("GO13"), QStringLiteral("GO14"),
        QStringLiteral("GO15")
    };

    static const QStringList emptyList;

    if (dialectId == QStringLiteral("V2"))
        return basicV2StatementCommands;

    if (dialectId == QStringLiteral("HARE"))
        return hareStatementCommands;

    return emptyList;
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


int BasicLanguageDefinition::tokenValue(const QString &word, const QString &dialectId)
{
    if (!supportsDialect(dialectId))
        return -1;

    static const QHash<QString, int> tokenValues = {
        { QStringLiteral("END"), 0x80 },
        { QStringLiteral("FOR"), 0x81 },
        { QStringLiteral("NEXT"), 0x82 },
        { QStringLiteral("DATA"), 0x83 },
        { QStringLiteral("INPUT#"), 0x84 },
        { QStringLiteral("INPUT"), 0x85 },
        { QStringLiteral("DIM"), 0x86 },
        { QStringLiteral("READ"), 0x87 },
        { QStringLiteral("LET"), 0x88 },
        { QStringLiteral("GOTO"), 0x89 },
        { QStringLiteral("RUN"), 0x8A },
        { QStringLiteral("IF"), 0x8B },
        { QStringLiteral("RESTORE"), 0x8C },
        { QStringLiteral("GOSUB"), 0x8D },
        { QStringLiteral("RETURN"), 0x8E },
        { QStringLiteral("REM"), 0x8F },
        { QStringLiteral("STOP"), 0x90 },
        { QStringLiteral("ON"), 0x91 },
        { QStringLiteral("WAIT"), 0x92 },
        { QStringLiteral("LOAD"), 0x93 },
        { QStringLiteral("SAVE"), 0x94 },
        { QStringLiteral("VERIFY"), 0x95 },
        { QStringLiteral("DEF"), 0x96 },
        { QStringLiteral("POKE"), 0x97 },
        { QStringLiteral("PRINT#"), 0x98 },
        { QStringLiteral("PRINT"), 0x99 },
        { QStringLiteral("CONT"), 0x9A },
        { QStringLiteral("LIST"), 0x9B },
        { QStringLiteral("CLR"), 0x9C },
        { QStringLiteral("CMD"), 0x9D },
        { QStringLiteral("SYS"), 0x9E },
        { QStringLiteral("OPEN"), 0x9F },
        { QStringLiteral("CLOSE"), 0xA0 },
        { QStringLiteral("GET"), 0xA1 },
        { QStringLiteral("NEW"), 0xA2 },
        { QStringLiteral("TAB("), 0xA3 },
        { QStringLiteral("TO"), 0xA4 },
        { QStringLiteral("FN"), 0xA5 },
        { QStringLiteral("SPC("), 0xA6 },
        { QStringLiteral("THEN"), 0xA7 },
        { QStringLiteral("NOT"), 0xA8 },
        { QStringLiteral("STEP"), 0xA9 },
        { QStringLiteral("AND"), 0xAF },
        { QStringLiteral("OR"), 0xB0 },
        { QStringLiteral("SGN"), 0xB4 },
        { QStringLiteral("INT"), 0xB5 },
        { QStringLiteral("ABS"), 0xB6 },
        { QStringLiteral("USR"), 0xB7 },
        { QStringLiteral("FRE"), 0xB8 },
        { QStringLiteral("POS"), 0xB9 },
        { QStringLiteral("SQR"), 0xBA },
        { QStringLiteral("RND"), 0xBB },
        { QStringLiteral("LOG"), 0xBC },
        { QStringLiteral("EXP"), 0xBD },
        { QStringLiteral("COS"), 0xBE },
        { QStringLiteral("SIN"), 0xBF },
        { QStringLiteral("TAN"), 0xC0 },
        { QStringLiteral("ATN"), 0xC1 },
        { QStringLiteral("PEEK"), 0xC2 },
        { QStringLiteral("LEN"), 0xC3 },
        { QStringLiteral("STR$"), 0xC4 },
        { QStringLiteral("VAL"), 0xC5 },
        { QStringLiteral("ASC"), 0xC6 },
        { QStringLiteral("CHR$"), 0xC7 },
        { QStringLiteral("LEFT$"), 0xC8 },
        { QStringLiteral("RIGHT$"), 0xC9 },
        { QStringLiteral("MID$"), 0xCA },
        { QStringLiteral("GO TO"), 0xCB },
        { QStringLiteral("GO SUB"), 0xCC }
    };

    return tokenValues.value(word.toUpper(), -1);
}


int BasicLanguageDefinition::operatorTokenValue(QChar character, const QString &dialectId)
{
    if (!supportsDialect(dialectId))
        return -1;

    switch (character.unicode())
    {
    case '+': return 0xAA;
    case '-': return 0xAB;
    case '*': return 0xAC;
    case '/': return 0xAD;
    case '^': return 0xAE;
    case '>': return 0xB1;
    case '=': return 0xB2;
    case '<': return 0xB3;
    default: return -1;
    }
}
