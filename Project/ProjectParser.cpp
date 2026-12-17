#include "ProjectParser.h"

#include "Project.h"
#include "ProjectReplacementFileParser.h"

#include <QDir>
#include <QSet>
#include <QFile>
#include <QFileInfo>


ProjectParser::ProjectParser()
    : m_position(0),
    m_endLine(1),
    m_endColumn(1),
    m_errorLine(0),
    m_errorColumn(0)
{
}

bool ProjectParser::parseFile(const QString &fileName, Project *project)
{
    m_errorMessage.clear();
    m_errorLine = 0;
    m_errorColumn = 0;

    if (project == nullptr)
    {
        m_errorMessage = "No project object was provided.";
        return false;
    }

    const QString absoluteFilePath = QFileInfo(fileName).absoluteFilePath();

    QFile file(absoluteFilePath);

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        m_errorMessage = QString("Could not open project file '%1': %2").arg(absoluteFilePath, file.errorString());
        return false;
    }

    const QString text = QString::fromUtf8(file.readAll());

    if (file.error() != QFileDevice::NoError)
    {
        m_errorMessage = QString("Could not read project file '%1': %2").arg(absoluteFilePath, file.errorString());
        return false;
    }

    Project parsedProject;

    if (!parseText(text, &parsedProject))
        return false;

    parsedProject.setProjectFilePath(absoluteFilePath);

    if (!validateReplacementFiles(parsedProject))
        return false;

    *project = parsedProject;

    return true;
}


bool ProjectParser::parseText(const QString &text, Project *project)
{
    m_errorMessage.clear();
    m_errorLine = 0;
    m_errorColumn = 0;
    m_position = 0;

    if (project == nullptr)
    {
        m_errorMessage = "No project object was provided.";
        return false;
    }

    if (!tokenize(text))
        return false;

    Project parsedProject;
    QStringList ignoredComments;

    if (!skipComments(ignoredComments))
        return false;

    if (m_tokens.isEmpty() || currentToken().type != TokenType::Identifier || currentToken().value != "project")
    {
        setError("The first declaration must be project().", currentToken());
        return false;
    }

    if (!parseProject(parsedProject))
        return false;

    while (true)
    {
        if (!skipComments(ignoredComments))
            return false;

        if (currentToken().type == TokenType::End)
            break;

        Token token = currentToken();

        if (token.type != TokenType::Identifier)
        {
            setError("Expected a declaration name.", token);
            return false;
        }

        if (token.value == "project")
        {
            setError("Only one project() declaration is allowed.", token);
            return false;
        }

        if (token.value == "source")
        {
            if (!parseSource(parsedProject))
                return false;
        }
        else if (token.value == "executable")
        {
            if (!parseExecutable(parsedProject))
                return false;
        }
        else if (token.value == "disk")
        {
            if (!parseDisk(parsedProject))
                return false;
        }
        else if (token.value == "run")
        {
            if (!parseRun(parsedProject))
                return false;
        }
        else
        {
            setError(QString("Unknown declaration '%1'.").arg(token.value), token);
            return false;
        }
    }

    for (int runIndex = 0; runIndex < parsedProject.runs().size(); ++runIndex)
    {
        const ProjectRun &run = parsedProject.runs().at(runIndex);

        for (int stepIndex = 0; stepIndex < run.steps().size(); ++stepIndex)
        {
            const ProjectRunStep &step = run.steps().at(stepIndex);

            if (step.type() == ProjectRunStepType::WaitFor &&
                (step.timeoutSeconds() <= 0 || step.timeoutSeconds() > 1800))
            {
                Token token;
                token.type = TokenType::End;
                token.line = m_endLine;
                token.column = m_endColumn;

                setError(QString("WAIT timeout in Run configuration '%1' must be between 1 and 1800 seconds.")
                             .arg(run.name()), token);
                return false;
            }
        }
    }

    if (!parsedProject.defaultRun().isEmpty() && parsedProject.run(parsedProject.defaultRun()) == nullptr)
    {
        Token token;
        token.type = TokenType::End;
        token.line = m_endLine;
        token.column = m_endColumn;

        setError(QString("DEFAULT_RUN references undefined Run configuration '%1'.").arg(parsedProject.defaultRun()), token);
        return false;
    }

    *project = parsedProject;

    return true;
}

const QString &ProjectParser::errorMessage() const
{
    return m_errorMessage;
}

int ProjectParser::errorLine() const
{
    return m_errorLine;
}

int ProjectParser::errorColumn() const
{
    return m_errorColumn;
}

bool ProjectParser::tokenize(const QString &text)
{
    m_tokens.clear();
    m_position = 0;

    int position = 0;
    int line = 1;
    int column = 1;

    while (position < text.size())
    {
        QChar character = text.at(position);

        if (character.isSpace())
        {
            if (character == '\n')
            {
                ++line;
                column = 1;
            }
            else
            {
                ++column;
            }

            ++position;
            continue;
        }

        Token token;
        token.value.clear();
        token.line = line;
        token.column = column;

        if (character == '#')
        {
            token.type = TokenType::Comment;
            ++position;
            ++column;

            while (position < text.size() && text.at(position) != '\n')
            {
                token.value.append(text.at(position));
                ++position;
                ++column;
            }

            m_tokens.append(token);
            continue;
        }

        if (character == '(')
        {
            token.type = TokenType::LeftParenthesis;
            token.value = character;
            m_tokens.append(token);
            ++position;
            ++column;
            continue;
        }

        if (character == ')')
        {
            token.type = TokenType::RightParenthesis;
            token.value = character;
            m_tokens.append(token);
            ++position;
            ++column;
            continue;
        }

        if (character == '`')
        {
            token.type = TokenType::String;
            ++position;
            ++column;

            bool closed = false;

            while (position < text.size())
            {
                character = text.at(position);

                if (character == '`')
                {
                    ++position;
                    ++column;
                    closed = true;
                    break;
                }

                if (character == '\n' || character == '\r')
                {
                    setError("A backtick string cannot contain a line break.", token);
                    return false;
                }

                token.value.append(character);
                ++position;
                ++column;
            }

            if (!closed)
            {
                setError("Unterminated backtick string.", token);
                return false;
            }

            m_tokens.append(token);
            continue;
        }

        token.type = TokenType::Identifier;

        while (position < text.size())
        {
            character = text.at(position);

            if (character.isSpace() || character == '(' || character == ')' || character == '`' || character == '"' || character == '#')
                break;

            token.value.append(character);
            ++position;
            ++column;
        }

        if (token.value.isEmpty())
        {
            setError("Invalid character in project file.", token);
            return false;
        }

        m_tokens.append(token);
    }

    m_endLine = line;
    m_endColumn = column;

    Token endToken;
    endToken.type = TokenType::End;
    endToken.line = m_endLine;
    endToken.column = m_endColumn;

    m_tokens.append(endToken);

    return true;
}

bool ProjectParser::parseProject(Project &project)
{
    Token declarationToken = currentToken();
    ++m_position;

    if (!expectToken(TokenType::LeftParenthesis, "'('"))
        return false;

    QStringList comments;

    if (!skipComments(comments))
        return false;

    QString projectName;

    if (!readValue(projectName) || projectName.isEmpty())
    {
        if (m_errorMessage.isEmpty())
            setError("The project name is missing.", currentToken());

        return false;
    }

    QString version;
    QString sourceDir = QStringLiteral(".");
    QString buildDir = QStringLiteral("Build");
    QString defaultRun;

    bool versionDefined = false;
    bool sourceDirDefined = false;
    bool buildDirDefined = false;
    bool defaultRunDefined = false;

    while (true)
    {
        if (!skipComments(comments))
            return false;

        if (currentToken().type == TokenType::RightParenthesis)
            break;

        if (currentToken().type != TokenType::Identifier)
        {
            setError("Expected VERSION, SOURCE_DIR, BUILD_DIR or DEFAULT_RUN in project declaration.", currentToken());
            return false;
        }

        const Token keywordToken = currentToken();
        const QString keyword = currentToken().value;
        ++m_position;

        if (keyword == "VERSION")
        {
            if (versionDefined)
            {
                setError("The VERSION option may only be specified once.", keywordToken);
                return false;
            }

            if (!readValue(version) || version.isEmpty())
            {
                if (m_errorMessage.isEmpty())
                    setError("The project version is missing.", currentToken());

                return false;
            }

            versionDefined = true;
        }
        else if (keyword == "SOURCE_DIR")
        {
            if (sourceDirDefined)
            {
                setError("The SOURCE_DIR option may only be specified once.", keywordToken);
                return false;
            }

            if (!readValue(sourceDir) || sourceDir.isEmpty())
            {
                if (m_errorMessage.isEmpty())
                    setError("The SOURCE_DIR directory is missing.", currentToken());

                return false;
            }

            sourceDirDefined = true;
        }
        else if (keyword == "BUILD_DIR")
        {
            if (buildDirDefined)
            {
                setError("The BUILD_DIR option may only be specified once.", keywordToken);
                return false;
            }

            if (!readValue(buildDir) || buildDir.isEmpty())
            {
                if (m_errorMessage.isEmpty())
                    setError("The BUILD_DIR directory is missing.", currentToken());

                return false;
            }

            buildDirDefined = true;
        }
        else if (keyword == "DEFAULT_RUN")
        {
            if (defaultRunDefined)
            {
                setError("The DEFAULT_RUN option may only be specified once.", keywordToken);
                return false;
            }

            if (!readValue(defaultRun) || defaultRun.isEmpty())
            {
                if (m_errorMessage.isEmpty())
                    setError("The DEFAULT_RUN name is missing.", currentToken());

                return false;
            }

            defaultRunDefined = true;
        }
        else
        {
            setError(QString("Unknown keyword '%1' in project declaration.").arg(keyword), keywordToken);
            return false;
        }
    }

    if (!versionDefined)
    {
        setError("The VERSION option is missing in project declaration.", currentToken());
        return false;
    }

    if (!expectToken(TokenType::RightParenthesis, "')'"))
        return false;

    project.setName(projectName);
    project.setVersion(version);
    project.setSourceDir(sourceDir);
    project.setBuildDir(buildDir);
    project.setDefaultRun(defaultRun);
    project.setComments(comments);

    Q_UNUSED(declarationToken)

    return true;
}

bool ProjectParser::parseSource(Project &project)
{
    Token declarationToken = currentToken();
    ++m_position;

    if (!expectToken(TokenType::LeftParenthesis, "'('"))
        return false;

    QStringList comments;

    if (!skipComments(comments))
        return false;

    QString sourceName;

    if (!readValue(sourceName) || sourceName.isEmpty())
    {
        if (m_errorMessage.isEmpty())
            setError("The source group name is missing.", currentToken());

        return false;
    }

    if (!skipComments(comments) || !expectIdentifier("DIALECT"))
        return false;

    QString languageId;
    QString dialectId;

    if (!readValue(languageId) || languageId.isEmpty())
    {
        if (m_errorMessage.isEmpty())
            setError("The language plugin ID is missing after DIALECT.", currentToken());

        return false;
    }

    if (!readValue(dialectId) || dialectId.isEmpty())
    {
        if (m_errorMessage.isEmpty())
            setError("The dialect ID is missing after the language plugin ID.", currentToken());

        return false;
    }

    if (!skipComments(comments))
        return false;

    QString directory;

    if (currentToken().type == TokenType::Identifier && currentToken().value == "DIR")
    {
        ++m_position;

        if (!readValue(directory) || directory.isEmpty())
        {
            if (m_errorMessage.isEmpty())
                setError("The source DIR directory is missing.", currentToken());

            return false;
        }

        if (!skipComments(comments))
            return false;
    }

    if (!expectIdentifier("FILES"))
        return false;

    QStringList files;

    while (true)
    {
        if (!skipComments(comments))
            return false;

        if (currentToken().type == TokenType::RightParenthesis)
            break;

        QString filePath;

        if (!readValue(filePath) || filePath.isEmpty())
        {
            if (m_errorMessage.isEmpty())
                setError("Invalid file entry in FILES list.", currentToken());

            return false;
        }

        files.append(filePath);
    }

    if (files.isEmpty())
    {
        setError("The FILES list must contain at least one file.", currentToken());
        return false;
    }

    if (!expectToken(TokenType::RightParenthesis, "')'"))
        return false;

    ProjectSource source(sourceName, languageId, dialectId);
    source.setDirectory(directory);
    source.setFiles(files);
    source.setComments(comments);

    if (!project.addSource(source))
    {
        setError(QString("Duplicate or invalid source group '%1'.").arg(sourceName), declarationToken);
        return false;
    }

    return true;
}

bool ProjectParser::parseExecutable(Project &project)
{
    Token declarationToken = currentToken();
    ++m_position;

    if (!expectToken(TokenType::LeftParenthesis, "'('"))
        return false;

    QStringList comments;

    if (!skipComments(comments))
        return false;

    QString executableName;

    if (!readValue(executableName) || executableName.isEmpty())
    {
        if (m_errorMessage.isEmpty())
            setError("The executable name is missing.", currentToken());

        return false;
    }

    if (!skipComments(comments) || !expectIdentifier("OUTPUT"))
        return false;

    QString output;

    if (!readValue(output) || output.isEmpty())
    {
        if (m_errorMessage.isEmpty())
            setError("The executable OUTPUT filename is missing.", currentToken());

        return false;
    }

    bool removeRem = false;
    bool removeRemDefined = false;
    bool replacementFilesDefined = false;
    QStringList replacementFiles;

    while (true)
    {
        if (!skipComments(comments))
            return false;

        if (currentToken().type != TokenType::Identifier)
        {
            setError("Expected REMOVE_REM, REPLACEMENT_FILES or SOURCES in executable declaration.", currentToken());
            return false;
        }

        if (currentToken().value == "SOURCES")
        {
            ++m_position;
            break;
        }

        if (currentToken().value == "REMOVE_REM")
        {
            const Token optionToken = currentToken();
            ++m_position;

            if (removeRemDefined)
            {
                setError("The REMOVE_REM option may only be specified once.", optionToken);
                return false;
            }

            removeRem = true;
            removeRemDefined = true;
            continue;
        }

        if (currentToken().value == "REPLACEMENT_FILES")
        {
            const Token optionToken = currentToken();
            ++m_position;

            if (replacementFilesDefined)
            {
                setError("The REPLACEMENT_FILES option may only be specified once.", optionToken);
                return false;
            }

            replacementFilesDefined = true;

            while (true)
            {
                if (!skipComments(comments))
                    return false;

                if (currentToken().type == TokenType::Identifier
                    && (currentToken().value == "SOURCES"
                        || currentToken().value == "REMOVE_REM"
                        || currentToken().value == "REPLACEMENT_FILES"))
                {
                    break;
                }

                if (currentToken().type == TokenType::RightParenthesis || currentToken().type == TokenType::End)
                {
                    setError("The REPLACEMENT_FILES list must be followed by SOURCES.", currentToken());
                    return false;
                }

                QString replacementFile;

                if (!readValue(replacementFile) || replacementFile.isEmpty())
                {
                    if (m_errorMessage.isEmpty())
                        setError("Invalid filename in REPLACEMENT_FILES list.", currentToken());

                    return false;
                }

                replacementFiles.append(replacementFile);
            }

            if (replacementFiles.isEmpty())
            {
                setError("The REPLACEMENT_FILES list must contain at least one file.", optionToken);
                return false;
            }

            continue;
        }

        setError("Expected REMOVE_REM, REPLACEMENT_FILES or SOURCES in executable declaration.", currentToken());
        return false;
    }

    QStringList sources;

    while (true)
    {
        if (!skipComments(comments))
            return false;

        if (currentToken().type == TokenType::RightParenthesis)
            break;

        if (currentToken().type != TokenType::Identifier)
        {
            setError("Expected a source group name in SOURCES list.", currentToken());
            return false;
        }

        const QString sourceName = currentToken().value;
        const Token sourceToken = currentToken();
        ++m_position;

        if (project.source(sourceName) == nullptr)
        {
            setError(QString("Source group '%1' has not been defined before this executable.").arg(sourceName), sourceToken);
            return false;
        }

        sources.append(sourceName);
    }

    if (sources.isEmpty())
    {
        setError("The SOURCES list must contain at least one source group.", currentToken());
        return false;
    }

    if (!expectToken(TokenType::RightParenthesis, "')'"))
        return false;

    ProjectExecutable executable(executableName, output);
    executable.setRemoveRem(removeRem);
    executable.setReplacementFiles(replacementFiles);
    executable.setSources(sources);
    executable.setComments(comments);

    if (!project.addExecutable(executable))
    {
        setError(QString("Duplicate or invalid executable '%1'.").arg(executableName), declarationToken);
        return false;
    }

    return true;
}

bool ProjectParser::parseDisk(Project &project)
{
    Token declarationToken = currentToken();
    ++m_position;

    if (!expectToken(TokenType::LeftParenthesis, "'('"))
    {
        return false;
    }

    QStringList comments;

    if (!skipComments(comments))
    {
        return false;
    }

    QString diskName;

    if (!readValue(diskName) || diskName.isEmpty())
    {
        if (m_errorMessage.isEmpty())
        {
            setError("The disk name is missing.", currentToken());
        }

        return false;
    }

    if (!skipComments(comments) || !expectIdentifier("OUTPUT"))
    {
        return false;
    }

    QString output;

    if (!readValue(output) || output.isEmpty())
    {
        if (m_errorMessage.isEmpty())
        {
            setError("The disk OUTPUT filename is missing.", currentToken());
        }

        return false;
    }

    QStringList executables;
    QStringList files;
    bool executablesDefined = false;
    bool filesDefined = false;

    while (true)
    {
        if (!skipComments(comments))
        {
            return false;
        }

        if (currentToken().type == TokenType::RightParenthesis)
        {
            break;
        }

        if (currentToken().type != TokenType::Identifier)
        {
            setError("Expected EXECUTABLES or FILES in disk declaration.", currentToken());
            return false;
        }

        QString keyword = currentToken().value;
        Token keywordToken = currentToken();
        ++m_position;

        if (keyword == "EXECUTABLES")
        {
            if (executablesDefined)
            {
                setError("The EXECUTABLES list may only be specified once.", keywordToken);
                return false;
            }

            executablesDefined = true;

            while (true)
            {
                if (!skipComments(comments))
                {
                    return false;
                }

                if (currentToken().type == TokenType::RightParenthesis ||
                    (currentToken().type == TokenType::Identifier && currentToken().value == "FILES"))
                {
                    break;
                }

                if (currentToken().type != TokenType::Identifier)
                {
                    setError("Expected an executable name in EXECUTABLES list.", currentToken());
                    return false;
                }

                QString executableName = currentToken().value;
                Token executableToken = currentToken();
                ++m_position;

                if (project.executable(executableName) == nullptr)
                {
                    setError(QString("Executable '%1' has not been defined before this disk.").arg(executableName), executableToken);
                    return false;
                }

                executables.append(executableName);
            }
        }
        else if (keyword == "FILES")
        {
            if (filesDefined)
            {
                setError("The FILES list may only be specified once.", keywordToken);
                return false;
            }

            filesDefined = true;

            while (true)
            {
                if (!skipComments(comments))
                {
                    return false;
                }

                if (currentToken().type == TokenType::RightParenthesis ||
                    (currentToken().type == TokenType::Identifier && currentToken().value == "EXECUTABLES"))
                {
                    break;
                }

                QString filePath;

                if (!readValue(filePath) || filePath.isEmpty())
                {
                    if (m_errorMessage.isEmpty())
                    {
                        setError("Invalid file entry in disk FILES list.", currentToken());
                    }

                    return false;
                }

                files.append(filePath);
            }
        }
        else
        {
            setError(QString("Unknown keyword '%1' in disk declaration.").arg(keyword), keywordToken);
            return false;
        }
    }

    if (executables.isEmpty() && files.isEmpty())
    {
        setError("A disk must contain at least one executable or ordinary file.", currentToken());
        return false;
    }

    if (!expectToken(TokenType::RightParenthesis, "')'"))
    {
        return false;
    }

    ProjectDisk disk(diskName, output);
    disk.setExecutables(executables);
    disk.setFiles(files);
    disk.setComments(comments);

    if (!project.addDisk(disk))
    {
        setError(QString("Duplicate or invalid disk '%1'.").arg(diskName), declarationToken);
        return false;
    }

    return true;
}

bool ProjectParser::skipComments(QStringList &comments)
{
    while (currentToken().type == TokenType::Comment)
    {
        comments.append(currentToken().value);
        ++m_position;
    }

    return true;
}

bool ProjectParser::readValue(QString &value)
{
    Token token = currentToken();

    if (token.type != TokenType::Identifier && token.type != TokenType::String)
    {
        setError("Expected a value.", token);
        return false;
    }

    value = token.value;
    ++m_position;

    return true;
}

bool ProjectParser::expectIdentifier(const QString &value)
{
    Token token = currentToken();

    if (token.type != TokenType::Identifier || token.value != value)
    {
        setError(QString("Expected '%1'.").arg(value), token);
        return false;
    }

    ++m_position;

    return true;
}

bool ProjectParser::expectToken(TokenType type, const QString &description)
{
    Token token = currentToken();

    if (token.type != type)
    {
        setError(QString("Expected %1.").arg(description), token);
        return false;
    }

    ++m_position;

    return true;
}

ProjectParser::Token ProjectParser::currentToken() const
{
    if (m_position >= 0 && m_position < m_tokens.size())
    {
        return m_tokens.at(m_position);
    }

    Token token;
    token.type = TokenType::End;
    token.line = m_endLine;
    token.column = m_endColumn;

    return token;
}

void ProjectParser::setError(const QString &message, const Token &token)
{
    if (!m_errorMessage.isEmpty())
    {
        return;
    }

    m_errorMessage = message;
    m_errorLine = token.line;
    m_errorColumn = token.column;
}

bool ProjectParser::parseRun(Project &project)
{
    Token declarationToken = currentToken();
    ++m_position;

    if (!expectToken(TokenType::LeftParenthesis, "'('"))
        return false;

    QStringList comments;

    if (!skipComments(comments))
        return false;

    QString runName;

    if (!readValue(runName) || runName.isEmpty())
    {
        if (m_errorMessage.isEmpty())
            setError("The Run configuration name is missing.", currentToken());

        return false;
    }

    ProjectRun run(runName);
    run.setComments(comments);

    while (true)
    {
        if (!skipComments(comments))
            return false;

        if (currentToken().type == TokenType::RightParenthesis)
            break;

        if (currentToken().type != TokenType::Identifier)
        {
            setError("Expected a Run operation.", currentToken());
            return false;
        }

        const Token stepToken = currentToken();
        const QString stepName = currentToken().value;
        ++m_position;

        if (stepName == "RESET")
        {
            if (currentToken().type != TokenType::Identifier)
            {
                setError("Expected HARD or SOFT after RESET.", currentToken());
                return false;
            }

            const Token resetToken = currentToken();
            const QString resetType = currentToken().value;
            ++m_position;

            if (resetType == "HARD")
                run.addStep(ProjectRunStep(ProjectRunStepType::ResetHard));
            else if (resetType == "SOFT")
                run.addStep(ProjectRunStep(ProjectRunStepType::ResetSoft));
            else
            {
                setError("Expected HARD or SOFT after RESET.", resetToken);
                return false;
            }
        }
        else if (stepName == "LOAD_DISK")
        {
            QString deviceNumberText;

            if (!readValue(deviceNumberText))
            {
                if (m_errorMessage.isEmpty())
                    setError("The LOAD_DISK IEC device number is missing.", currentToken());

                return false;
            }

            bool conversionOk = false;
            const uint deviceNumber = deviceNumberText.toUInt(&conversionOk, 10);

            if (!conversionOk || deviceNumber < 4 || deviceNumber > 30)
            {
                setError("The LOAD_DISK IEC device number must be between 4 and 30.", stepToken);
                return false;
            }

            if (currentToken().type != TokenType::Identifier)
            {
                setError("Expected a Disk name after the LOAD_DISK device number.", currentToken());
                return false;
            }

            QString diskName;

            if (!readValue(diskName) || diskName.isEmpty())
            {
                if (m_errorMessage.isEmpty())
                    setError("The LOAD_DISK Disk name is missing.", currentToken());

                return false;
            }

            if (project.disk(diskName) == nullptr)
            {
                setError(QString("LOAD_DISK references undefined Disk '%1'.").arg(diskName), stepToken);
                return false;
            }

            run.addStep(ProjectRunStep(ProjectRunStepType::LoadDisk, diskName, static_cast<quint8>(deviceNumber)));
        }
        else if (stepName == "EJECT")
        {
            QString deviceNumberText;

            if (!readValue(deviceNumberText))
            {
                if (m_errorMessage.isEmpty())
                    setError("The EJECT IEC device number is missing.", currentToken());

                return false;
            }

            bool conversionOk = false;
            const uint deviceNumber = deviceNumberText.toUInt(&conversionOk, 10);

            if (!conversionOk || deviceNumber < 4 || deviceNumber > 30)
            {
                setError("The EJECT IEC device number must be between 4 and 30.", stepToken);
                return false;
            }

            run.addStep(ProjectRunStep(ProjectRunStepType::EjectDisk, QString(), static_cast<quint8>(deviceNumber)));
        }
        else if (stepName == "EXTRACT_DISK")
        {
            if (currentToken().type != TokenType::Identifier)
            {
                setError("Expected a Disk name after EXTRACT_DISK.", currentToken());
                return false;
            }

            QString diskName;

            if (!readValue(diskName) || diskName.isEmpty())
            {
                if (m_errorMessage.isEmpty())
                    setError("The EXTRACT_DISK Disk name is missing.", currentToken());

                return false;
            }

            if (project.disk(diskName) == nullptr)
            {
                setError(QString("EXTRACT_DISK references undefined Disk '%1'.").arg(diskName), stepToken);
                return false;
            }

            if (currentToken().type != TokenType::String)
            {
                setError("Expected a backtick filename after the EXTRACT_DISK Disk name.", currentToken());
                return false;
            }

            QString fileName;

            if (!readValue(fileName) || fileName.isEmpty())
            {
                if (m_errorMessage.isEmpty())
                    setError("The EXTRACT_DISK filename is missing.", currentToken());

                return false;
            }

            if (currentToken().type != TokenType::String)
            {
                setError("Expected a backtick destination path after the EXTRACT_DISK filename.", currentToken());
                return false;
            }

            QString path;

            if (!readValue(path) || path.isEmpty())
            {
                if (m_errorMessage.isEmpty())
                    setError("The EXTRACT_DISK destination path is missing.", currentToken());

                return false;
            }

            run.addStep(ProjectRunStep(ProjectRunStepType::ExtractDisk, diskName, 0, fileName, path));
        }
        else if (stepName == "LOAD_PRG")
        {
            if (currentToken().type != TokenType::Identifier)
            {
                setError("Expected an Executable name after LOAD_PRG.", currentToken());
                return false;
            }

            QString executableName;

            if (!readValue(executableName) || executableName.isEmpty())
            {
                if (m_errorMessage.isEmpty())
                    setError("The LOAD_PRG Executable name is missing.", currentToken());

                return false;
            }

            if (project.executable(executableName) == nullptr)
            {
                setError(QString("LOAD_PRG references undefined Executable '%1'.").arg(executableName), stepToken);
                return false;
            }

            run.addStep(ProjectRunStep(ProjectRunStepType::LoadPRG, executableName));
        }
        else if (stepName == "TYPE")
        {
            if (currentToken().type != TokenType::String)
            {
                setError("Expected a backtick string after TYPE.", currentToken());
                return false;
            }

            QString typeText;

            if (!readValue(typeText) || typeText.isEmpty())
            {
                if (m_errorMessage.isEmpty())
                    setError("The TYPE text must not be empty.", currentToken());

                return false;
            }

            for (int i = 0; i < typeText.size(); ++i)
            {
                const QChar character = typeText.at(i);

                const bool validCharacter =
                    (character >= QLatin1Char('A') && character <= QLatin1Char('Z')) ||
                    (character >= QLatin1Char('0') && character <= QLatin1Char('9')) ||
                    character == QLatin1Char(' ') ||
                    character == QLatin1Char(':') ||
                    character == QLatin1Char('@') ||
                    character == QLatin1Char('"') ||
                    character == QLatin1Char(',') ||
                    character == QLatin1Char('.');

                if (!validCharacter)
                {
                    setError("TYPE supports only A-Z, 0-9, space, colon, @, double quote, comma and period.", stepToken);
                    return false;
                }
            }

            bool enter = false;

            if (currentToken().type == TokenType::Identifier && currentToken().value == "ENTER")
            {
                enter = true;
                ++m_position;
            }

            run.addStep(ProjectRunStep(ProjectRunStepType::Type, typeText, 0, QString(), QString(), enter));
        }
        else if (stepName == "WAIT")
        {
            if (!expectIdentifier("FOR"))
                return false;

            if (currentToken().type != TokenType::Identifier)
            {
                setError("Expected a status name after WAIT FOR.", currentToken());
                return false;
            }

            const QString expectedStatus = currentToken().value;
            const Token statusToken = currentToken();
            ++m_position;

            if (expectedStatus != "READY" &&
                expectedStatus != "RUNNING" &&
                expectedStatus != "DONE" &&
                expectedStatus != "ERROR" &&
                expectedStatus != "USER_EVENT_1" &&
                expectedStatus != "USER_EVENT_2" &&
                expectedStatus != "USER_EVENT_3" &&
                expectedStatus != "USER_EVENT_4" &&
                expectedStatus != "USER_EVENT_5")
            {
                setError("WAIT FOR supports READY, RUNNING, DONE, ERROR and USER_EVENT_1 through USER_EVENT_5.", statusToken);
                return false;
            }

            if (!expectIdentifier("TIMEOUT"))
                return false;

            QString timeoutText;

            if (!readValue(timeoutText))
            {
                if (m_errorMessage.isEmpty())
                    setError("The WAIT timeout in seconds is missing.", currentToken());

                return false;
            }

            bool conversionOk = false;
            const int timeoutSeconds = timeoutText.toInt(&conversionOk, 10);

            if (!conversionOk || timeoutSeconds <= 0 || timeoutSeconds > 1800)
            {
                setError("The WAIT timeout must be between 1 and 1800 seconds.", stepToken);
                return false;
            }

            run.addStep(ProjectRunStep(ProjectRunStepType::WaitFor, expectedStatus, 0, QString(), QString(), false, timeoutSeconds));
        }
        else if (stepName == "EMULATOR")
        {
            if (currentToken().type != TokenType::Identifier)
            {
                setError("Expected SPEED, PAUSE or RESUME after EMULATOR.", currentToken());
                return false;
            }

            const QString command = currentToken().value;
            const Token commandToken = currentToken();
            ++m_position;

            if (command == "PAUSE" || command == "RESUME")
            {
                run.addStep(ProjectRunStep(ProjectRunStepType::Emulator, command));
            }
            else if (command == "SPEED")
            {
                if (currentToken().type != TokenType::Identifier)
                {
                    setError("Expected a speed mode after EMULATOR SPEED.", currentToken());
                    return false;
                }

                const QString speedMode = currentToken().value;
                const Token speedToken = currentToken();
                ++m_position;

                if (speedMode != "HALF" &&
                    speedMode != "NORMAL" &&
                    speedMode != "2X" &&
                    speedMode != "3X" &&
                    speedMode != "4X" &&
                    speedMode != "5X" &&
                    speedMode != "6X" &&
                    speedMode != "7X" &&
                    speedMode != "8X" &&
                    speedMode != "WARP")
                {
                    setError("Unsupported speed mode. Use HALF, NORMAL, 2X through 8X or WARP.", speedToken);
                    return false;
                }

                run.addStep(ProjectRunStep(ProjectRunStepType::Emulator, QString("SPEED %1").arg(speedMode)));
            }
            else
            {
                setError("Expected SPEED, PAUSE or RESUME after EMULATOR.", commandToken);
                return false;
            }
        }
        else
        {
            setError(QString("Unknown Run operation '%1'.").arg(stepName), stepToken);
            return false;
        }
    }

    if (run.steps().isEmpty())
    {
        setError("A Run configuration must contain at least one operation.", currentToken());
        return false;
    }

    if (!expectToken(TokenType::RightParenthesis, "')'"))
        return false;

    run.setComments(comments);

    if (!project.addRun(run))
    {
        setError(QString("Duplicate or invalid Run configuration '%1'.").arg(runName), declarationToken);
        return false;
    }

    return true;
}


bool ProjectParser::validateReplacementFiles(const Project &project)
{
    QSet<QString> validatedFiles;
    QSet<QString> definedPlaceholders;

    for (int executableIndex = 0; executableIndex < project.executables().size(); ++executableIndex)
    {
        const ProjectExecutable &executable = project.executables().at(executableIndex);

        for (int fileIndex = 0; fileIndex < executable.replacementFiles().size(); ++fileIndex)
        {
            const QString replacementFileName = executable.replacementFiles().at(fileIndex);
            const QString replacementFilePath = QDir(project.projectDirectory()).absoluteFilePath(replacementFileName);

            QFileInfo fileInfo(replacementFilePath);
            QString normalizedFilePath = fileInfo.canonicalFilePath();

            if (normalizedFilePath.isEmpty())
                normalizedFilePath = QDir::cleanPath(fileInfo.absoluteFilePath());

            if (validatedFiles.contains(normalizedFilePath))
                continue;

            QList<ProjectReplacement> replacements;
            QString errorMessage;
            int errorLine = 0;
            int errorColumn = 0;

            if (!ProjectReplacementFileParser::parseFile(replacementFilePath, replacements, errorMessage, errorLine, errorColumn))
            {
                m_errorMessage = QString("%1\nReplacement file: %2\nLine: %3\nColumn: %4")
                .arg(errorMessage, replacementFilePath)
                    .arg(errorLine)
                    .arg(errorColumn);
                m_errorLine = 0;
                m_errorColumn = 0;
                return false;
            }

            validatedFiles.insert(normalizedFilePath);

            for (int replacementIndex = 0; replacementIndex < replacements.size(); ++replacementIndex)
            {
                const ProjectReplacement &replacement = replacements.at(replacementIndex);

                if (definedPlaceholders.contains(replacement.placeholder))
                {
                    m_errorMessage = QString("Duplicate replacement placeholder '%1'.\nReplacement file: %2\nLine: %3")
                    .arg(replacement.placeholder, replacement.filePath)
                        .arg(replacement.line);
                    m_errorLine = 0;
                    m_errorColumn = 0;
                    return false;
                }

                definedPlaceholders.insert(replacement.placeholder);
            }
        }
    }

    return true;
}
