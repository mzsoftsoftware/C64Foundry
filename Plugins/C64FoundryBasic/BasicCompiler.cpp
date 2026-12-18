#include "BasicCompiler.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

#include "Project/Project.h"
#include "Project/ProjectExecutable.h"
#include "BasicLanguageDefinition.h"
#include "BasicTokenizer.h"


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
    BasicTokenizer tokenizer;
    const BasicTokenizationResult tokenization = tokenizer.tokenize(sourceLine);

    result.diagnostics.append(tokenization.diagnostics);

    if (!tokenization.success)
        return false;

    lineNumber = tokenization.lineNumber;

    for (int tokenIndex = 0; tokenIndex < tokenization.tokens.size(); ++tokenIndex)
    {
        const BasicToken &token = tokenization.tokens.at(tokenIndex);

        if (token.type == BasicTokenType::Whitespace)
        {
            if (token.start == tokenization.lineNumberLength)
                continue;

            if (!appendText(tokens, token.text, result, sourceLine, token.start + 1))
                return false;

            continue;
        }

        if (token.type == BasicTokenType::Word)
        {
            if (token.normalizedText == QStringLiteral("GO") && tokenIndex + 2 < tokenization.tokens.size())
            {
                const BasicToken &separator = tokenization.tokens.at(tokenIndex + 1);
                const BasicToken &nextWord = tokenization.tokens.at(tokenIndex + 2);

                if (separator.type == BasicTokenType::Whitespace && nextWord.type == BasicTokenType::Word)
                {
                    if (nextWord.normalizedText == QStringLiteral("TO") || nextWord.normalizedText == QStringLiteral("SUB"))
                    {
                        const QString combinedWord = nextWord.normalizedText == QStringLiteral("TO")
                        ? QStringLiteral("GO TO")
                        : QStringLiteral("GO SUB");
                        const int combinedToken = BasicLanguageDefinition::tokenValue(combinedWord, sourceLine.dialectId);

                        if (combinedToken < 0)
                        {
                            appendDiagnostic(result, QStringLiteral("The BASIC command '%1' has no token value.").arg(combinedWord), sourceLine.filePath, sourceLine.physicalLine, token.start + 1);
                            return false;
                        }

                        appendWordToken(tokens, combinedToken);
                        tokenIndex += 2;
                        continue;
                    }
                }
            }

            const int tokenValue = BasicLanguageDefinition::tokenValue(token.normalizedText, sourceLine.dialectId);

            if (tokenValue >= 0)
            {
                appendWordToken(tokens, tokenValue);
                continue;
            }

            if (!appendText(tokens, token.text, result, sourceLine, token.start + 1))
                return false;

            continue;
        }

        if (token.type == BasicTokenType::Number
            || token.type == BasicTokenType::String
            || token.type == BasicTokenType::Comment
            || token.type == BasicTokenType::Data)
        {
            if (!appendText(tokens, token.text, result, sourceLine, token.start + 1))
                return false;

            continue;
        }

        if (token.type == BasicTokenType::Symbol)
        {
            const int operatorToken = BasicLanguageDefinition::operatorTokenValue(token.text.at(0), sourceLine.dialectId);

            if (operatorToken >= 0)
                appendWordToken(tokens, operatorToken);
            else if (!appendCharacter(tokens, token.text.at(0), result, sourceLine, token.start + 1))
                return false;
        }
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
