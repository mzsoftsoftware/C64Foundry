
#include "BasicSyntaxChecker.h"

#include <QFile>
#include <QSet>

#include "Project/Project.h"
#include "BasicLanguageDefinition.h"


bool BasicSyntaxChecker::isBasicDigit(QChar character)
{
    return character >= QLatin1Char('0') && character <= QLatin1Char('9');
}


bool BasicSyntaxChecker::isBasicWordCharacter(QChar character)
{
    return character.isLetterOrNumber() || character == QLatin1Char('_');
}


void BasicSyntaxChecker::appendDiagnostic(LanguageBuildResult &result, const QString &message, const QString &filePath, int line, int column)
{
    LanguageDiagnostic diagnostic;
    diagnostic.severity = LanguageDiagnosticSeverity::Error;
    diagnostic.message = message;
    diagnostic.filePath = filePath;
    diagnostic.line = line;
    diagnostic.column = column;

    result.diagnostics.append(diagnostic);
}


int BasicSyntaxChecker::findBasicThenPosition(const QString &statement, int startPosition)
{
    int index = startPosition;

    while (index < statement.length())
    {
        if (statement.at(index) == QLatin1Char('"'))
        {
            ++index;

            while (index < statement.length())
            {
                if (statement.at(index) != QLatin1Char('"'))
                {
                    ++index;
                    continue;
                }

                if (index + 1 < statement.length() && statement.at(index + 1) == QLatin1Char('"'))
                {
                    index += 2;
                    continue;
                }

                ++index;
                break;
            }

            continue;
        }

        if (!statement.at(index).isLetter() && statement.at(index) != QLatin1Char('_'))
        {
            ++index;
            continue;
        }

        const int tokenStart = index;

        while (index < statement.length() && isBasicWordCharacter(statement.at(index)))
            ++index;

        if (index < statement.length() && (statement.at(index) == QLatin1Char('$') || statement.at(index) == QLatin1Char('%')))
            ++index;

        if (statement.mid(tokenStart, index - tokenStart).compare(QStringLiteral("THEN"), Qt::CaseInsensitive) == 0)
            return index;

        if (statement.mid(tokenStart, index - tokenStart).compare(QStringLiteral("REM"), Qt::CaseInsensitive) == 0)
            return -1;
    }

    return -1;
}


bool BasicSyntaxChecker::isBasicVariableAssignment(const QString &statement, int position)
{
    while (position < statement.length() && statement.at(position).isSpace())
        ++position;

    if (position < statement.length() && statement.at(position) == QLatin1Char('('))
    {
        int parenthesisLevel = 0;
        bool insideString = false;

        while (position < statement.length())
        {
            const QChar character = statement.at(position);

            if (character == QLatin1Char('"'))
            {
                if (insideString && position + 1 < statement.length() && statement.at(position + 1) == QLatin1Char('"'))
                {
                    position += 2;
                    continue;
                }

                insideString = !insideString;
            }
            else if (!insideString && character == QLatin1Char('('))
            {
                ++parenthesisLevel;
            }
            else if (!insideString && character == QLatin1Char(')'))
            {
                --parenthesisLevel;

                if (parenthesisLevel == 0)
                {
                    ++position;
                    break;
                }
            }

            ++position;
        }

        if (parenthesisLevel != 0)
            return false;

        while (position < statement.length() && statement.at(position).isSpace())
            ++position;
    }

    return position < statement.length() && statement.at(position) == QLatin1Char('=');
}



bool BasicSyntaxChecker::validateBasicStatement(const QString &statement, const QString &dialectId, const QString &filePath, int physicalLine, int column, bool allowLineNumber, LanguageBuildResult &result)
{
    int position = 0;

    while (position < statement.length() && statement.at(position).isSpace())
        ++position;

    if (position >= statement.length())
        return true;

    if (isBasicDigit(statement.at(position)))
    {
        const int numberStart = position;

        while (position < statement.length() && isBasicDigit(statement.at(position)))
            ++position;

        while (position < statement.length() && statement.at(position).isSpace())
            ++position;

        if (allowLineNumber && position == statement.length())
            return true;

        appendDiagnostic(result, QStringLiteral("A BASIC statement cannot begin with a number here."), filePath, physicalLine, column + numberStart);
        return false;
    }

    BasicSourceLine sourceLine;
    sourceLine.text = QStringLiteral("0 ") + statement;
    sourceLine.dialectId = dialectId;
    sourceLine.filePath = filePath;
    sourceLine.physicalLine = physicalLine;

    BasicTokenizer tokenizer;
    const BasicTokenizationResult tokenization = tokenizer.tokenize(sourceLine);

    if (!tokenization.success)
    {
        for (int diagnosticIndex = 0; diagnosticIndex < tokenization.diagnostics.size(); ++diagnosticIndex)
        {
            LanguageDiagnostic diagnostic = tokenization.diagnostics.at(diagnosticIndex);
            diagnostic.column = qMax(1, diagnostic.column - 2 + column - 1);
            result.diagnostics.append(diagnostic);
        }

        return false;
    }

    int firstTokenIndex = 0;

    while (firstTokenIndex < tokenization.tokens.size()
           && tokenization.tokens.at(firstTokenIndex).type == BasicTokenType::Whitespace)
    {
        ++firstTokenIndex;
    }

    if (firstTokenIndex >= tokenization.tokens.size())
        return true;

    const BasicToken &firstToken = tokenization.tokens.at(firstTokenIndex);

    if (firstToken.type != BasicTokenType::Word)
    {
        appendDiagnostic(result, QStringLiteral("Expected a BASIC statement command or variable assignment."), filePath, physicalLine, column + position);
        return false;
    }

    const QString token = firstToken.normalizedText;
    const int tokenStart = firstToken.start - 2;
    const int tokenEnd = tokenStart + firstToken.length;

    if (dialectId == QStringLiteral("HARE")
        && token.length() == 1
        && token.at(0) >= QLatin1Char('A')
        && token.at(0) <= QLatin1Char('Z')
        && tokenEnd < statement.length()
        && (statement.at(tokenEnd) == QLatin1Char('+') || statement.at(tokenEnd) == QLatin1Char('-')))
    {
        return true;
    }

    if (BasicLanguageDefinition::isStatementCommand(token, dialectId))
    {
        if (token == QStringLiteral("IF"))
        {
            const int thenPosition = findBasicThenPosition(statement, tokenEnd);

            if (thenPosition >= 0)
                return validateBasicStatement(statement.mid(thenPosition), dialectId, filePath, physicalLine, column + thenPosition, true, result);
        }

        return true;
    }

    if (isBasicVariableAssignment(statement, tokenEnd))
    {
        if (dialectId == QStringLiteral("HARE")
            && (token.length() != 1 || token.at(0) < QLatin1Char('A') || token.at(0) > QLatin1Char('Z')))
        {
            appendDiagnostic(result, QStringLiteral("HARE BASIC only supports the single-letter variables A to Z."), filePath, physicalLine, column + tokenStart);
            return false;
        }

        return true;
    }

    appendDiagnostic(result, QStringLiteral("Unknown BASIC statement command '%1'.").arg(token), filePath, physicalLine, column + tokenStart);
    return false;
}

void BasicSyntaxChecker::validateBasicLineStatements(const QString &statement, const QString &dialectId, const QString &filePath, int physicalLine, int column, LanguageBuildResult &result)
{
    int statementStart = 0;
    int index = 0;
    bool insideString = false;

    while (index <= statement.length())
    {
        if (index == statement.length() || (!insideString && statement.at(index) == QLatin1Char(':')))
        {
            const QString statementPart = statement.mid(statementStart, index - statementStart);

            validateBasicStatement(statementPart, dialectId, filePath, physicalLine, column + statementStart, false, result);

            const QString trimmedStatement = statementPart.trimmed();

            if (trimmedStatement.startsWith(QStringLiteral("REM"), Qt::CaseInsensitive)
                && (trimmedStatement.length() == 3 || !isBasicWordCharacter(trimmedStatement.at(3))))
            {
                return;
            }

            statementStart = index + 1;
            ++index;
            continue;
        }

        if (statement.at(index) == QLatin1Char('"'))
        {
            if (insideString && index + 1 < statement.length() && statement.at(index + 1) == QLatin1Char('"'))
            {
                index += 2;
                continue;
            }

            insideString = !insideString;
        }

        ++index;
    }
}


void BasicSyntaxChecker::collectJumpTargets(const QString &statement, const QString &filePath, int physicalLine, QList<BasicJumpTarget> &jumpTargets)
{
    int index = 0;
    bool dataMode = false;
    bool onStatement = false;

    while (index < statement.length())
    {
        const QChar character = statement.at(index);

        if (character == QLatin1Char('"'))
        {
            ++index;

            while (index < statement.length())
            {
                if (statement.at(index) != QLatin1Char('"'))
                {
                    ++index;
                    continue;
                }

                if (index + 1 < statement.length() && statement.at(index + 1) == QLatin1Char('"'))
                {
                    index += 2;
                    continue;
                }

                ++index;
                break;
            }

            continue;
        }

        if (character == QLatin1Char(':'))
        {
            dataMode = false;
            onStatement = false;
            ++index;
            continue;
        }

        if (dataMode)
        {
            ++index;
            continue;
        }

        if (!isBasicWordCharacter(character))
        {
            ++index;
            continue;
        }

        const int tokenStart = index;

        while (index < statement.length() && isBasicWordCharacter(statement.at(index)))
            ++index;

        if (index < statement.length() && (statement.at(index) == QLatin1Char('$') || statement.at(index) == QLatin1Char('%')))
            ++index;

        const QString token = statement.mid(tokenStart, index - tokenStart).toUpper();

        if (token == QStringLiteral("REM"))
            return;

        if (token == QStringLiteral("DATA"))
        {
            dataMode = true;
            continue;
        }

        if (token == QStringLiteral("ON"))
        {
            onStatement = true;
            continue;
        }

        if (token != QStringLiteral("GOTO") && token != QStringLiteral("GOSUB"))
            continue;

        int targetPosition = index;

        while (targetPosition < statement.length() && statement.at(targetPosition).isSpace())
            ++targetPosition;

        while (targetPosition < statement.length() && isBasicDigit(statement.at(targetPosition)))
        {
            const int numberStart = targetPosition;

            while (targetPosition < statement.length() && isBasicDigit(statement.at(targetPosition)))
                ++targetPosition;

            bool conversionOk = false;
            const int target = statement.mid(numberStart, targetPosition - numberStart).toInt(&conversionOk);

            int delimiterPosition = targetPosition;

            while (delimiterPosition < statement.length() && statement.at(delimiterPosition).isSpace())
                ++delimiterPosition;

            const bool validDelimiter = delimiterPosition == statement.length()
                                        || statement.at(delimiterPosition) == QLatin1Char(':')
                                        || (onStatement && statement.at(delimiterPosition) == QLatin1Char(','));

            if (conversionOk && validDelimiter)
            {
                BasicJumpTarget jumpTarget;
                jumpTarget.target = target;
                jumpTarget.filePath = filePath;
                jumpTarget.line = physicalLine;
                jumpTarget.column = numberStart + 1;

                jumpTargets.append(jumpTarget);
            }

            if (!onStatement || delimiterPosition >= statement.length() || statement.at(delimiterPosition) != QLatin1Char(','))
                break;

            targetPosition = delimiterPosition + 1;

            while (targetPosition < statement.length() && statement.at(targetPosition).isSpace())
                ++targetPosition;
        }

        index = targetPosition;
        onStatement = false;
    }
}


void BasicSyntaxChecker::collectLineJumpTargets(const QString &statement, const QString &filePath, int physicalLine, QList<BasicJumpTarget> &jumpTargets)
{
    int statementStart = 0;
    bool insideString = false;

    while (statementStart < statement.length())
    {
        int statementEnd = statementStart;

        while (statementEnd < statement.length())
        {
            const QChar character = statement.at(statementEnd);

            if (character == QLatin1Char('"'))
            {
                if (insideString && statementEnd + 1 < statement.length() && statement.at(statementEnd + 1) == QLatin1Char('"'))
                {
                    statementEnd += 2;
                    continue;
                }

                insideString = !insideString;
            }
            else if (!insideString && character == QLatin1Char(':'))
            {
                break;
            }

            ++statementEnd;
        }

        const QString statementPart = statement.mid(statementStart, statementEnd - statementStart);

        collectJumpTargets(statementPart, filePath, physicalLine, jumpTargets);

        statementStart = statementEnd + 1;
    }
}



LanguageBuildResult BasicSyntaxChecker::check(const BasicPreProcessorResult &source) const
{
    LanguageBuildResult result;

    result.diagnostics.append(source.diagnostics);

    QSet<int> basicLineNumbers;
    QList<BasicJumpTarget> jumpTargets;

    int previousGlobalLineNumber = -1;
    QString previousGlobalFilePath;
    int previousGlobalPhysicalLine = 0;

    int previousFileLineNumber = -1;
    QString previousFilePath;
    QString previousSourceName;

    BasicTokenizer tokenizer;

    for (int lineIndex = 0; lineIndex < source.lines.size(); ++lineIndex)
    {
        const BasicSourceLine &sourceLine = source.lines.at(lineIndex);

        if (sourceLine.filePath != previousFilePath || sourceLine.sourceName != previousSourceName)
        {
            previousFileLineNumber = -1;
            previousFilePath = sourceLine.filePath;
            previousSourceName = sourceLine.sourceName;
        }

        if (sourceLine.text.length() > 79)
        {
            appendDiagnostic(result, QStringLiteral("The source line exceeds the maximum length of 79 characters."), sourceLine.filePath, sourceLine.physicalLine, 80);
            continue;
        }

        if (sourceLine.text.trimmed().isEmpty())
            continue;

        int numberEnd = 0;

        while (numberEnd < sourceLine.text.length() && isBasicDigit(sourceLine.text.at(numberEnd)))
            ++numberEnd;

        if (numberEnd == 0)
        {
            appendDiagnostic(result, QStringLiteral("A BASIC source line must begin with a line number."), sourceLine.filePath, sourceLine.physicalLine, 1);
            continue;
        }

        bool conversionOk = false;
        const int basicLineNumber = sourceLine.text.left(numberEnd).toInt(&conversionOk);

        if (!conversionOk || basicLineNumber < 0 || basicLineNumber > 63999)
        {
            appendDiagnostic(result, QStringLiteral("The BASIC line number is invalid."), sourceLine.filePath, sourceLine.physicalLine, 1);
            continue;
        }

        if (basicLineNumber <= previousFileLineNumber)
        {
            appendDiagnostic(result, QStringLiteral("BASIC line numbers must be strictly ascending within a source file."), sourceLine.filePath, sourceLine.physicalLine, 1);
        }

        if (previousGlobalLineNumber >= 0 && basicLineNumber <= previousGlobalLineNumber)
        {
            appendDiagnostic(result, QStringLiteral("BASIC line numbers must be strictly ascending across all source files of an executable. The previous line is in '%1' at physical line %2.").arg(previousGlobalFilePath).arg(previousGlobalPhysicalLine), sourceLine.filePath, sourceLine.physicalLine, 1);
        }

        previousFileLineNumber = basicLineNumber;
        previousGlobalLineNumber = basicLineNumber;
        previousGlobalFilePath = sourceLine.filePath;
        previousGlobalPhysicalLine = sourceLine.physicalLine;

        basicLineNumbers.insert(basicLineNumber);

        const BasicTokenizationResult tokenization = tokenizer.tokenize(sourceLine);

        if (!tokenization.success)
        {
            result.diagnostics.append(tokenization.diagnostics);
            continue;
        }

        bool firstStatementWhitespace = true;

        for (int tokenIndex = 0; tokenIndex < tokenization.tokens.size(); ++tokenIndex)
        {
            const BasicToken &token = tokenization.tokens.at(tokenIndex);

            if (token.type == BasicTokenType::Whitespace)
            {
                if (firstStatementWhitespace && token.start == numberEnd)
                {
                    firstStatementWhitespace = false;

                    if (sourceLine.dialectId == QStringLiteral("HARE") && token.text != QStringLiteral(" "))
                    {
                        appendDiagnostic(result, QStringLiteral("HARE BASIC requires exactly one space between the line number and the first statement."), sourceLine.filePath, sourceLine.physicalLine, numberEnd + 1);
                    }

                    continue;
                }

                if (sourceLine.dialectId == QStringLiteral("HARE"))
                {
                    appendDiagnostic(result, QStringLiteral("Whitespace is not supported in HARE BASIC outside strings and REM comments."), sourceLine.filePath, sourceLine.physicalLine, token.start + 1);
                }

                continue;
            }

            if (sourceLine.dialectId == QStringLiteral("HARE") && token.type == BasicTokenType::Word)
            {
                const QString word = token.normalizedText;

                const bool isSingleLetterVariable = word.length() == 1
                                                    && word.at(0) >= QLatin1Char('A')
                                                    && word.at(0) <= QLatin1Char('Z');

                if (!isSingleLetterVariable && !BasicLanguageDefinition::isKnownWord(word, sourceLine.dialectId)
                    && !BasicLanguageDefinition::isStatementCommand(word, sourceLine.dialectId))
                {
                    appendDiagnostic(result, QStringLiteral("Unknown HARE BASIC command, function or variable '%1'.").arg(word), sourceLine.filePath, sourceLine.physicalLine, token.start + 1);
                }

                if (isSingleLetterVariable)
                {
                    int nextTokenIndex = tokenIndex + 1;

                    while (nextTokenIndex < tokenization.tokens.size()
                           && tokenization.tokens.at(nextTokenIndex).type == BasicTokenType::Whitespace)
                    {
                        ++nextTokenIndex;
                    }

                    if (nextTokenIndex < tokenization.tokens.size()
                        && tokenization.tokens.at(nextTokenIndex).type == BasicTokenType::Symbol
                        && tokenization.tokens.at(nextTokenIndex).text == QStringLiteral("("))
                    {
                        appendDiagnostic(result, QStringLiteral("Arrays are not supported in HARE BASIC."), sourceLine.filePath, sourceLine.physicalLine, token.start + 1);
                    }
                }
            }

            if (sourceLine.dialectId == QStringLiteral("V2")
                && token.type == BasicTokenType::Word
                && tokenIndex + 1 < tokenization.tokens.size())
            {
                const BasicToken &nextToken = tokenization.tokens.at(tokenIndex + 1);

                if (nextToken.type == BasicTokenType::Number
                    && token.start + token.length == nextToken.start
                    && BasicLanguageDefinition::isStatementCommand(token.normalizedText, sourceLine.dialectId))
                {
                    appendDiagnostic(result, QStringLiteral("A space is required between the BASIC command '%1' and its numeric parameter.").arg(token.normalizedText), sourceLine.filePath, sourceLine.physicalLine, nextToken.start + 1);
                }
            }
        }

        const QString statement = sourceLine.text.mid(numberEnd);
        validateBasicLineStatements(statement, sourceLine.dialectId, sourceLine.filePath, sourceLine.physicalLine, numberEnd + 1, result);
        collectLineJumpTargets(statement, sourceLine.filePath, sourceLine.physicalLine, jumpTargets);
    }

    for (int jumpIndex = 0; jumpIndex < jumpTargets.size(); ++jumpIndex)
    {
        const BasicJumpTarget &jumpTarget = jumpTargets.at(jumpIndex);

        if (!basicLineNumbers.contains(jumpTarget.target))
        {
            appendDiagnostic(result, QStringLiteral("The jump target BASIC line %1 does not exist in this executable.").arg(jumpTarget.target), jumpTarget.filePath, jumpTarget.line, jumpTarget.column);
        }
    }

    result.success = result.diagnostics.isEmpty();

    return result;
}
