#include "BasicCompiler.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

#include "Project/Project.h"
#include "Project/ProjectExecutable.h"
#include "BasicLanguageDefinition.h"


void BasicCompiler::appendDiagnostic(LanguageBuildResult &result, const QString &message, const QString &filePath, int line, int column)
{
    LanguageDiagnostic diagnostic;
    diagnostic.severity = LanguageDiagnosticSeverity::Error;
    diagnostic.message = message;
    diagnostic.filePath = filePath;
    diagnostic.line = line;
    diagnostic.column = column;

    result.diagnostics.append(diagnostic);
}



bool BasicCompiler::appendCharacter(QByteArray &output, QChar character, LanguageBuildResult &result, const BasicSourceLine &sourceLine, int column)
{
    ushort characterValue = character.unicode();

    if (characterValue > 0xFF)
    {
        appendDiagnostic(result, QStringLiteral("The character '%1' cannot be represented in a C64 BASIC source line.").arg(character), sourceLine.filePath, sourceLine.physicalLine, column);
        return false;
    }

    if (characterValue >= 'a' && characterValue <= 'z')
        characterValue ^= 0x20;
    else if (characterValue >= 'A' && characterValue <= 'Z')
        characterValue |= 0x80;

    output.append(static_cast<char>(characterValue));

    return true;
}


bool BasicCompiler::appendText(QByteArray &output, const QString &text, LanguageBuildResult &result, const BasicSourceLine &sourceLine, int column)
{
    for (int index = 0; index < text.length(); ++index)
    {
        if (!appendCharacter(output, text.at(index), result, sourceLine, column + index))
            return false;
    }

    return true;
}


void BasicCompiler::appendWordToken(QByteArray &tokens, int tokenValue)
{
    tokens.append(static_cast<char>(tokenValue));
}



bool BasicCompiler::tokenizeLine(const BasicSourceLine &sourceLine, QByteArray &tokens, int &lineNumber, LanguageBuildResult &result)
{
    int position = 0;

    while (position < sourceLine.text.length() && sourceLine.text.at(position) >= QLatin1Char('0') && sourceLine.text.at(position) <= QLatin1Char('9'))
        ++position;

    if (position == 0)
    {
        appendDiagnostic(result, QStringLiteral("The BASIC line does not begin with a line number."), sourceLine.filePath, sourceLine.physicalLine, 1);
        return false;
    }

    bool conversionOk = false;
    lineNumber = sourceLine.text.left(position).toInt(&conversionOk);

    if (!conversionOk || lineNumber < 0 || lineNumber > 63999)
    {
        appendDiagnostic(result, QStringLiteral("The BASIC line number must be between 0 and 63999."), sourceLine.filePath, sourceLine.physicalLine, 1);
        return false;
    }

    while (position < sourceLine.text.length() && sourceLine.text.at(position).isSpace())
        ++position;

    bool insideString = false;
    bool dataMode = false;

    while (position < sourceLine.text.length())
    {
        const QChar character = sourceLine.text.at(position);

        if (character == QLatin1Char('"'))
        {
            if (!appendCharacter(tokens, character, result, sourceLine, position + 1))
                return false;

            if (insideString && position + 1 < sourceLine.text.length() && sourceLine.text.at(position + 1) == QLatin1Char('"'))
            {
                if (!appendCharacter(tokens, sourceLine.text.at(position + 1), result, sourceLine, position + 2))
                    return false;

                position += 2;
                continue;
            }

            insideString = !insideString;
            ++position;
            continue;
        }

        if (insideString)
        {
            if (!appendCharacter(tokens, character, result, sourceLine, position + 1))
                return false;

            ++position;
            continue;
        }

        if (dataMode)
        {
            if (character == QLatin1Char(':'))
                dataMode = false;

            if (!appendCharacter(tokens, character, result, sourceLine, position + 1))
                return false;

            ++position;
            continue;
        }

        if (character.isLetter() || character == QLatin1Char('_'))
        {
            const int wordStart = position;

            while (position < sourceLine.text.length()
                   && (sourceLine.text.at(position).isLetterOrNumber() || sourceLine.text.at(position) == QLatin1Char('_')))
            {
                ++position;
            }

            if (position < sourceLine.text.length() && (sourceLine.text.at(position) == QLatin1Char('$') || sourceLine.text.at(position) == QLatin1Char('%')))
                ++position;

            const QString word = sourceLine.text.mid(wordStart, position - wordStart).toUpper();

            if (sourceLine.dialectId == QStringLiteral("HARE") && word.startsWith(QStringLiteral("GO")) && word.length() > 2)
            {
                bool goNumberOk = false;
                const int goNumber = word.mid(2).toInt(&goNumberOk);

                if (goNumberOk && goNumber >= 0 && goNumber <= 15 && word == QStringLiteral("GO%1").arg(goNumber))
                {
                    const int goToToken = BasicLanguageDefinition::tokenValue(QStringLiteral("GO TO"), sourceLine.dialectId);

                    if (goToToken < 0)
                    {
                        appendDiagnostic(result, QStringLiteral("The HARE GO command token is not available."), sourceLine.filePath, sourceLine.physicalLine, wordStart + 1);
                        return false;
                    }

                    appendWordToken(tokens, goToToken);

                    if (!appendText(tokens, word.mid(2), result, sourceLine, wordStart + 3))
                        return false;

                    continue;
                }
            }

            if (word == QStringLiteral("GO"))
            {
                int nextWordPosition = position;

                while (nextWordPosition < sourceLine.text.length() && sourceLine.text.at(nextWordPosition).isSpace())
                    ++nextWordPosition;

                int nextWordEnd = nextWordPosition;

                while (nextWordEnd < sourceLine.text.length() && sourceLine.text.at(nextWordEnd).isLetter())
                    ++nextWordEnd;

                const QString nextWord = sourceLine.text.mid(nextWordPosition, nextWordEnd - nextWordPosition).toUpper();

                if (nextWord == QStringLiteral("TO") || nextWord == QStringLiteral("SUB"))
                {
                    appendWordToken(tokens, BasicLanguageDefinition::tokenValue(nextWord == QStringLiteral("TO") ? QStringLiteral("GO TO") : QStringLiteral("GO SUB"), sourceLine.dialectId));
                    position = nextWordEnd;
                    continue;
                }
            }

            QString tokenWord = word;

            if ((word == QStringLiteral("PRINT") || word == QStringLiteral("INPUT"))
                && position < sourceLine.text.length()
                && sourceLine.text.at(position) == QLatin1Char('#'))
            {
                tokenWord.append(QLatin1Char('#'));
                ++position;
            }
            else if (word == QStringLiteral("TAB") || word == QStringLiteral("SPC"))
            {
                int openingParenthesis = position;

                while (openingParenthesis < sourceLine.text.length() && sourceLine.text.at(openingParenthesis).isSpace())
                    ++openingParenthesis;

                if (openingParenthesis < sourceLine.text.length() && sourceLine.text.at(openingParenthesis) == QLatin1Char('('))
                {
                    tokenWord.append(QLatin1Char('('));
                    position = openingParenthesis + 1;
                }
            }

            const int tokenValue = BasicLanguageDefinition::tokenValue(tokenWord, sourceLine.dialectId);

            if (tokenValue >= 0)
            {
                appendWordToken(tokens, tokenValue);

                if (word == QStringLiteral("DATA"))
                    dataMode = true;
                else if (word == QStringLiteral("REM"))
                {
                    if (!appendText(tokens, sourceLine.text.mid(position), result, sourceLine, position + 1))
                        return false;

                    return true;
                }

                continue;
            }

            if (!appendText(tokens, sourceLine.text.mid(wordStart, position - wordStart), result, sourceLine, wordStart + 1))
                return false;

            continue;
        }

        const int operatorToken = BasicLanguageDefinition::operatorTokenValue(character, sourceLine.dialectId);

        if (operatorToken >= 0)
        {
            appendWordToken(tokens, operatorToken);
            ++position;
            continue;
        }

        if (!appendCharacter(tokens, character, result, sourceLine, position + 1))
            return false;

        ++position;
    }

    return true;
}


LanguageBuildResult BasicCompiler::compile(const Project &project, const QString &executableName) const
{
    LanguageBuildResult result;

    const ProjectExecutable *projectExecutable = project.executable(executableName);

    if (projectExecutable == nullptr)
    {
        appendDiagnostic(result, QStringLiteral("The executable '%1' does not exist in the project.").arg(executableName), project.projectFilePath(), 0, 0);
        return result;
    }

    BasicPreProcessor preProcessor;
    const BasicPreProcessorResult preProcessorResult = preProcessor.process(project, executableName);

    result.diagnostics.append(preProcessorResult.diagnostics);

    if (!preProcessorResult.success)
        return result;

    QList<QByteArray> tokenizedLines;
    QList<int> lineNumbers;
    QList<BasicSourceLine> tokenizedSourceLines;

    for (int lineIndex = 0; lineIndex < preProcessorResult.lines.size(); ++lineIndex)
    {
        const BasicSourceLine &sourceLine = preProcessorResult.lines.at(lineIndex);

        if (sourceLine.text.trimmed().isEmpty())
            continue;

        QByteArray tokens;
        int lineNumber = 0;

        if (!tokenizeLine(sourceLine, tokens, lineNumber, result))
            return result;

        tokenizedLines.append(tokens);
        lineNumbers.append(lineNumber);
        tokenizedSourceLines.append(sourceLine);
    }

    const int loadAddress = 0x0801;
    int programSize = 2;

    for (int lineIndex = 0; lineIndex < tokenizedLines.size(); ++lineIndex)
    {
        const int lineLength = 2 + 2 + tokenizedLines.at(lineIndex).size() + 1;

        programSize += lineLength;

        if (loadAddress + programSize > 0xFFFF)
        {
            const BasicSourceLine &sourceLine = tokenizedSourceLines.at(lineIndex);
            appendDiagnostic(result, QStringLiteral("The compiled BASIC program exceeds the available C64 memory address range."), sourceLine.filePath, sourceLine.physicalLine, 1);
            return result;
        }
    }

    QByteArray prg;
    prg.append(static_cast<char>(loadAddress & 0xFF));
    prg.append(static_cast<char>((loadAddress >> 8) & 0xFF));

    int currentAddress = loadAddress;

    for (int lineIndex = 0; lineIndex < tokenizedLines.size(); ++lineIndex)
    {
        const QByteArray &tokens = tokenizedLines.at(lineIndex);
        const int lineLength = 2 + 2 + tokens.size() + 1;
        const int nextAddress = currentAddress + lineLength;

        prg.append(static_cast<char>(nextAddress & 0xFF));
        prg.append(static_cast<char>((nextAddress >> 8) & 0xFF));

        const int lineNumber = lineNumbers.at(lineIndex);

        prg.append(static_cast<char>(lineNumber & 0xFF));
        prg.append(static_cast<char>((lineNumber >> 8) & 0xFF));

        prg.append(tokens);
        prg.append(static_cast<char>(0x00));

        currentAddress = nextAddress;
    }

    prg.append(static_cast<char>(0x00));
    prg.append(static_cast<char>(0x00));

    const QString outputPath = project.buildOutputPath(projectExecutable->output());

    if (outputPath.isEmpty())
    {
        appendDiagnostic(result, QStringLiteral("Could not resolve the output path for executable '%1'.").arg(executableName), project.projectFilePath(), 0, 0);
        return result;
    }

    const QFileInfo outputInfo(outputPath);

    if (!QDir().mkpath(outputInfo.absolutePath()))
    {
        appendDiagnostic(result, QStringLiteral("Could not create the output directory '%1'.").arg(outputInfo.absolutePath()), outputPath, 0, 0);
        return result;
    }

    QFile outputFile(outputPath);

    if (!outputFile.open(QIODevice::WriteOnly | QIODevice::Truncate))
    {
        appendDiagnostic(result, QStringLiteral("Could not create PRG file '%1': %2").arg(outputPath, outputFile.errorString()), outputPath, 0, 0);
        return result;
    }

    if (outputFile.write(prg) != prg.size())
    {
        appendDiagnostic(result, QStringLiteral("Could not write PRG file '%1': %2").arg(outputPath, outputFile.errorString()), outputPath, 0, 0);
        outputFile.close();
        return result;
    }

    outputFile.close();

    result.outputFiles.append(outputPath);
    result.success = true;

    return result;
}
