
#include "BasicTokenizer.h"

#include "BasicLanguageDefinition.h"
#include "BasicPreProcessor.h"


bool BasicTokenizer::isDigit(QChar character)
{
    return character >= QLatin1Char('0') && character <= QLatin1Char('9');
}


bool BasicTokenizer::isWordStart(QChar character)
{
    return character.isLetter() || character == QLatin1Char('_');
}


bool BasicTokenizer::isWordCharacter(QChar character)
{
    return character.isLetterOrNumber() || character == QLatin1Char('_');
}


bool BasicTokenizer::isKnownWord(const QString &word, const QString &dialectId)
{
    return BasicLanguageDefinition::isKnownWord(word, dialectId)
    || BasicLanguageDefinition::isStatementCommand(word, dialectId);
}


bool BasicTokenizer::splitCommandAndNumber(const QString &word, const QString &dialectId, QString &command, QString &number)
{
    for (int splitPosition = word.length() - 1; splitPosition > 0; --splitPosition)
    {
        const QString candidateCommand = word.left(splitPosition).toUpper();
        const QString candidateNumber = word.mid(splitPosition);

        if (candidateNumber.isEmpty())
            continue;

        bool allDigits = true;

        for (int index = 0; index < candidateNumber.length(); ++index)
        {
            if (!isDigit(candidateNumber.at(index)))
            {
                allDigits = false;
                break;
            }
        }

        if (!allDigits || !isKnownWord(candidateCommand, dialectId))
            continue;

        if (dialectId == QStringLiteral("HARE"))
        {
            if (candidateCommand == QStringLiteral("GO"))
            {
                bool conversionOk = false;
                const int goNumber = candidateNumber.toInt(&conversionOk);

                if (!conversionOk || goNumber < 0 || goNumber > 15)
                    continue;

                command = candidateCommand;
                number = candidateNumber;
                return true;
            }

            if (candidateCommand == QStringLiteral("POKE")
                || candidateCommand == QStringLiteral("SYS")
                || candidateCommand == QStringLiteral("GOTO")
                || candidateCommand == QStringLiteral("GOSUB")
                || candidateCommand == QStringLiteral("PRINT")
                || candidateCommand == QStringLiteral("INPUT")
                || candidateCommand == QStringLiteral("LOAD")
                || candidateCommand == QStringLiteral("SAVE")
                || candidateCommand == QStringLiteral("CMD"))
            {
                command = candidateCommand;
                number = candidateNumber;
                return true;
            }
        }
        else if (dialectId == QStringLiteral("V2"))
        {
            if (candidateCommand == QStringLiteral("POKE")
                || candidateCommand == QStringLiteral("SYS")
                || candidateCommand == QStringLiteral("GOTO")
                || candidateCommand == QStringLiteral("GOSUB")
                || candidateCommand == QStringLiteral("THEN"))
            {
                command = candidateCommand;
                number = candidateNumber;
                return true;
            }
        }
    }

    return false;
}


void BasicTokenizer::appendToken(BasicTokenizationResult &result, BasicTokenType type, const QString &text, int start)
{
    BasicToken token;
    token.type = type;
    token.text = text;
    token.normalizedText = text.toUpper();
    token.start = start;
    token.length = text.length();

    result.tokens.append(token);
}


void BasicTokenizer::appendDiagnostic(BasicTokenizationResult &result, const QString &message, const BasicSourceLine &sourceLine, int column)
{
    LanguageDiagnostic diagnostic;
    diagnostic.severity = LanguageDiagnosticSeverity::Error;
    diagnostic.message = message;
    diagnostic.filePath = sourceLine.filePath;
    diagnostic.line = sourceLine.physicalLine;
    diagnostic.column = column;

    result.diagnostics.append(diagnostic);
}


BasicTokenizationResult BasicTokenizer::tokenize(const BasicSourceLine &sourceLine) const
{
    BasicTokenizationResult result;

    const QString &source = sourceLine.text;
    int position = 0;

    while (position < source.length() && isDigit(source.at(position)))
        ++position;

    if (position == 0)
    {
        appendDiagnostic(result, QStringLiteral("The BASIC line does not begin with a line number."), sourceLine, 1);
        return result;
    }

    bool lineNumberOk = false;
    result.lineNumber = source.left(position).toInt(&lineNumberOk);
    result.lineNumberLength = position;

    if (!lineNumberOk || result.lineNumber < 0 || result.lineNumber > 63999)
    {
        appendDiagnostic(result, QStringLiteral("The BASIC line number must be between 0 and 63999."), sourceLine, 1);
        return result;
    }

    if (position >= source.length() || !source.at(position).isSpace())
    {
        appendDiagnostic(result, QStringLiteral("A space is required between the BASIC line number and its statement."), sourceLine, position + 1);
        return result;
    }

    const int initialWhitespaceStart = position;

    while (position < source.length() && source.at(position).isSpace())
        ++position;

    appendToken(result, BasicTokenType::Whitespace, source.mid(initialWhitespaceStart, position - initialWhitespaceStart), initialWhitespaceStart);

    bool dataMode = false;

    while (position < source.length())
    {
        const QChar character = source.at(position);

        if (character.isSpace())
        {
            const int whitespaceStart = position;

            while (position < source.length() && source.at(position).isSpace())
                ++position;

            appendToken(result, BasicTokenType::Whitespace, source.mid(whitespaceStart, position - whitespaceStart), whitespaceStart);
            continue;
        }

        if (character == QLatin1Char('"'))
        {
            const int stringStart = position;
            ++position;
            bool terminated = false;

            while (position < source.length())
            {
                if (source.at(position) != QLatin1Char('"'))
                {
                    ++position;
                    continue;
                }

                if (position + 1 < source.length() && source.at(position + 1) == QLatin1Char('"'))
                {
                    position += 2;
                    continue;
                }

                ++position;
                terminated = true;
                break;
            }

            appendToken(result, BasicTokenType::String, source.mid(stringStart, position - stringStart), stringStart);

            if (!terminated)
            {
                appendDiagnostic(result, QStringLiteral("The string literal is not terminated."), sourceLine, stringStart + 1);
                return result;
            }

            continue;
        }

        if (dataMode)
        {
            const int dataStart = position;

            while (position < source.length() && source.at(position) != QLatin1Char(':'))
                ++position;

            if (position > dataStart)
                appendToken(result, BasicTokenType::Data, source.mid(dataStart, position - dataStart), dataStart);

            dataMode = false;
            continue;
        }

        if (isWordStart(character))
        {
            const int wordStart = position;

            while (position < source.length() && isWordCharacter(source.at(position)))
                ++position;

            if (position < source.length() && (source.at(position) == QLatin1Char('$') || source.at(position) == QLatin1Char('%')))
                ++position;

            QString word = source.mid(wordStart, position - wordStart);
            const QString normalizedWord = word.toUpper();

            if ((normalizedWord == QStringLiteral("PRINT") || normalizedWord == QStringLiteral("INPUT"))
                && position < source.length()
                && source.at(position) == QLatin1Char('#'))
            {
                word.append(QLatin1Char('#'));
                ++position;
            }
            else if (normalizedWord == QStringLiteral("TAB") || normalizedWord == QStringLiteral("SPC"))
            {
                int openingParenthesis = position;

                while (openingParenthesis < source.length() && source.at(openingParenthesis).isSpace())
                    ++openingParenthesis;

                if (openingParenthesis < source.length() && source.at(openingParenthesis) == QLatin1Char('('))
                {
                    word.append(QLatin1Char('('));
                    position = openingParenthesis + 1;
                }
            }

            QString command;
            QString number;

            if (splitCommandAndNumber(word.toUpper(), sourceLine.dialectId, command, number))
            {
                appendToken(result, BasicTokenType::Word, command, wordStart);
                appendToken(result, BasicTokenType::Number, number, wordStart + command.length());
                continue;
            }

            appendToken(result, BasicTokenType::Word, word, wordStart);

            if (normalizedWord == QStringLiteral("REM"))
            {
                if (position < source.length())
                    appendToken(result, BasicTokenType::Comment, source.mid(position), position);

                result.success = true;
                return result;
            }

            if (normalizedWord == QStringLiteral("DATA") && sourceLine.dialectId == QStringLiteral("V2"))
                dataMode = true;

            continue;
        }

        if (isDigit(character))
        {
            const int numberStart = position;

            while (position < source.length() && isDigit(source.at(position)))
                ++position;

            appendToken(result, BasicTokenType::Number, source.mid(numberStart, position - numberStart), numberStart);
            continue;
        }

        appendToken(result, BasicTokenType::Symbol, source.mid(position, 1), position);
        ++position;
    }

    result.success = result.diagnostics.isEmpty();

    return result;
}
