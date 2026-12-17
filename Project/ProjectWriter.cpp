#include "ProjectWriter.h"

#include "Project.h"

#include <QFile>
#include <QSaveFile>


ProjectWriter::ProjectWriter()
{
}

bool ProjectWriter::writeFile(const QString &fileName, const Project &project)
{
    m_errorMessage.clear();

    QString text = writeText(project);

    if (text.isEmpty())
    {
        return false;
    }

    QSaveFile file(fileName);

    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        setError(QString("Could not open project file '%1' for writing: %2").arg(fileName, file.errorString()));
        return false;
    }

    QByteArray data = text.toUtf8();

    if (file.write(data) != data.size())
    {
        setError(QString("Could not write project file '%1': %2").arg(fileName, file.errorString()));
        file.cancelWriting();
        return false;
    }

    if (!file.commit())
    {
        setError(QString("Could not finish writing project file '%1': %2").arg(fileName, file.errorString()));
        return false;
    }

    return true;
}

QString ProjectWriter::writeText(const Project &project)
{
    m_errorMessage.clear();

    QString text;

    if (!writeProject(text, project) || !m_errorMessage.isEmpty())
        return QString();

    QStringList definedSources;
    QStringList definedExecutables;
    int sourceCount = 0;
    int executableCount = 0;
    int diskCount = 0;
    int runCount = 0;

    for (int i = 0; i < project.declarations().size(); ++i)
    {
        const ProjectDeclaration &declaration = project.declarations().at(i);

        if (declaration.type() == ProjectDeclarationType::Source)
        {
            if (!writeSource(text, project, declaration.name()) || !m_errorMessage.isEmpty())
                return QString();

            definedSources.append(declaration.name());
            ++sourceCount;
        }
        else if (declaration.type() == ProjectDeclarationType::Executable)
        {
            if (!writeExecutable(text, project, declaration.name(), definedSources) || !m_errorMessage.isEmpty())
                return QString();

            definedExecutables.append(declaration.name());
            ++executableCount;
        }
        else if (declaration.type() == ProjectDeclarationType::Disk)
        {
            if (!writeDisk(text, project, declaration.name(), definedExecutables) || !m_errorMessage.isEmpty())
                return QString();

            ++diskCount;
        }
        else if (declaration.type() == ProjectDeclarationType::Run)
        {
            if (!writeRun(text, project, declaration.name()) || !m_errorMessage.isEmpty())
                return QString();

            ++runCount;
        }
        else
        {
            setError("The project contains an unknown declaration type.");
            return QString();
        }
    }

    if (sourceCount != project.sources().size())
    {
        setError("The project declaration order does not contain all source groups.");
        return QString();
    }

    if (executableCount != project.executables().size())
    {
        setError("The project declaration order does not contain all executables.");
        return QString();
    }

    if (diskCount != project.disks().size())
    {
        setError("The project declaration order does not contain all disks.");
        return QString();
    }

    if (runCount != project.runs().size())
    {
        setError("The project declaration order does not contain all Run configurations.");
        return QString();
    }

    if (!project.defaultRun().isEmpty() && project.run(project.defaultRun()) == nullptr)
    {
        setError(QString("DEFAULT_RUN references undefined Run configuration '%1'.").arg(project.defaultRun()));
        return QString();
    }

    return text;
}

const QString &ProjectWriter::errorMessage() const
{
    return m_errorMessage;
}


bool ProjectWriter::writeProject(QString &text, const Project &project)
{
    if (project.name().isEmpty())
    {
        setError("The project name must not be empty.");
        return false;
    }

    if (project.version().isEmpty())
    {
        setError("The project version must not be empty.");
        return false;
    }

    if (project.sourceDir().isEmpty())
    {
        setError("The project SOURCE_DIR must not be empty.");
        return false;
    }

    if (project.buildDir().isEmpty())
    {
        setError("The project BUILD_DIR must not be empty.");
        return false;
    }

    if (!project.defaultRun().isEmpty() && !isValidIdentifier(project.defaultRun()))
    {
        setError("The project DEFAULT_RUN value is not a valid identifier.");
        return false;
    }

    text.append(QString("project(%1\n").arg(quotedValue(project.name())));

    if (!appendComments(text, project.comments()))
        return false;

    text.append(QString("    VERSION %1\n").arg(quotedValue(project.version())));
    text.append(QString("    SOURCE_DIR %1\n").arg(quotedValue(project.sourceDir())));
    text.append(QString("    BUILD_DIR %1\n").arg(quotedValue(project.buildDir())));

    if (!project.defaultRun().isEmpty())
        text.append(QString("    DEFAULT_RUN %1\n").arg(project.defaultRun()));

    text.append(")\n");

    return true;
}


bool ProjectWriter::writeSource(QString &text, const Project &project, const QString &name)
{
    const ProjectSource *source = project.source(name);

    if (source == nullptr)
    {
        setError(QString("Source group '%1' is missing from the project model.").arg(name));
        return false;
    }

    if (!isValidIdentifier(source->name()))
    {
        setError(QString("Invalid source group identifier '%1'.").arg(source->name()));
        return false;
    }

    if (!isValidIdentifier(source->languageId()) || !isValidIdentifier(source->dialectId()))
    {
        setError(QString("Invalid language plugin or dialect identifier in source group '%1'.").arg(name));
        return false;
    }

    if (source->files().isEmpty())
    {
        setError(QString("Source group '%1' does not contain any files.").arg(name));
        return false;
    }

    text.append(QString("source(%1\n").arg(source->name()));

    if (!appendComments(text, source->comments()))
        return false;

    text.append(QString("    DIALECT %1 %2\n").arg(source->languageId(), source->dialectId()));

    if (!source->directory().isEmpty())
        text.append(QString("    DIR %1\n").arg(quotedValue(source->directory())));

    text.append("    FILES\n");

    for (int i = 0; i < source->files().size(); ++i)
    {
        if (source->files().at(i).isEmpty())
        {
            setError(QString("Source group '%1' contains an empty file path.").arg(name));
            return false;
        }

        text.append(QString("        %1\n").arg(quotedValue(source->files().at(i))));
    }

    text.append(")\n");

    return true;
}


bool ProjectWriter::writeExecutable(QString &text, const Project &project, const QString &name, QStringList &definedSources)
{
    const ProjectExecutable *executable = project.executable(name);

    if (executable == nullptr)
    {
        setError(QString("Executable '%1' is missing from the project model.").arg(name));
        return false;
    }

    if (!isValidIdentifier(executable->name()))
    {
        setError(QString("Invalid executable identifier '%1'.").arg(name));
        return false;
    }

    if (executable->output().isEmpty())
    {
        setError(QString("Executable '%1' has no output filename.").arg(name));
        return false;
    }

    if (executable->sources().isEmpty())
    {
        setError(QString("Executable '%1' does not reference any source groups.").arg(name));
        return false;
    }

    for (int i = 0; i < executable->sources().size(); ++i)
    {
        const QString &sourceName = executable->sources().at(i);

        if (!isValidIdentifier(sourceName))
        {
            setError(QString("Invalid source group reference '%1' in executable '%2'.").arg(sourceName, name));
            return false;
        }

        if (!definedSources.contains(sourceName))
        {
            setError(QString("Source group '%1' must be declared before executable '%2'.").arg(sourceName, name));
            return false;
        }
    }

    for (int i = 0; i < executable->replacementFiles().size(); ++i)
    {
        if (executable->replacementFiles().at(i).isEmpty())
        {
            setError(QString("Executable '%1' contains an empty replacement filename.").arg(name));
            return false;
        }
    }

    text.append(QString("executable(%1\n").arg(executable->name()));

    if (!appendComments(text, executable->comments()))
        return false;

    text.append(QString("    OUTPUT %1\n").arg(quotedValue(executable->output())));

    if (executable->removeRem())
        text.append("    REMOVE_REM\n");

    if (!executable->replacementFiles().isEmpty())
    {
        text.append("    REPLACEMENT_FILES\n");

        for (int i = 0; i < executable->replacementFiles().size(); ++i)
            text.append(QString("        %1\n").arg(quotedValue(executable->replacementFiles().at(i))));
    }

    text.append("    SOURCES\n");

    for (int i = 0; i < executable->sources().size(); ++i)
        text.append(QString("        %1\n").arg(executable->sources().at(i)));

    text.append(")\n");

    return true;
}

bool ProjectWriter::writeDisk(QString &text, const Project &project, const QString &name, const QStringList &definedExecutables)
{
    const ProjectDisk *disk = project.disk(name);

    if (disk == nullptr)
    {
        setError(QString("Disk '%1' is missing from the project model.").arg(name));
        return false;
    }

    if (!isValidIdentifier(disk->name()))
    {
        setError(QString("Invalid disk identifier '%1'.").arg(name));
        return false;
    }

    if (disk->output().isEmpty())
    {
        setError(QString("Disk '%1' has no output filename.").arg(name));
        return false;
    }

    if (disk->executables().isEmpty() && disk->files().isEmpty())
    {
        setError(QString("Disk '%1' does not contain any executables or ordinary files.").arg(name));
        return false;
    }

    for (int i = 0; i < disk->executables().size(); ++i)
    {
        const QString &executableName = disk->executables().at(i);

        if (!isValidIdentifier(executableName))
        {
            setError(QString("Invalid executable reference '%1' in disk '%2'.").arg(executableName, name));
            return false;
        }

        if (!definedExecutables.contains(executableName))
        {
            setError(QString("Executable '%1' must be declared before disk '%2'.").arg(executableName, name));
            return false;
        }
    }

    text.append(QString("disk(%1\n").arg(disk->name()));

    if (!appendComments(text, disk->comments()))
        return false;

    text.append(QString("    OUTPUT %1\n").arg(quotedValue(disk->output())));

    if (!disk->executables().isEmpty())
    {
        text.append("    EXECUTABLES\n");

        for (int i = 0; i < disk->executables().size(); ++i)
            text.append(QString("        %1\n").arg(disk->executables().at(i)));
    }

    if (!disk->files().isEmpty())
    {
        text.append("    FILES\n");

        for (int i = 0; i < disk->files().size(); ++i)
        {
            if (disk->files().at(i).isEmpty())
            {
                setError(QString("Disk '%1' contains an empty file path.").arg(name));
                return false;
            }

            text.append(QString("        %1\n").arg(quotedValue(disk->files().at(i))));
        }
    }

    text.append(")\n");

    return true;
}

bool ProjectWriter::appendComments(QString &text, const QStringList &comments)
{
    for (int i = 0; i < comments.size(); ++i)
    {
        const QString &comment = comments.at(i);

        if (comment.contains('\n') || comment.contains('\r'))
        {
            setError("A project comment must not contain line breaks.");
            return false;
        }

        text.append(QString("    #%1\n").arg(comment));
    }

    return true;
}

bool ProjectWriter::isValidIdentifier(const QString &value) const
{
    if (value.isEmpty())
        return false;

    for (int i = 0; i < value.size(); ++i)
    {
        const QChar character = value.at(i);

        if (character.isSpace() ||
            character == '(' ||
            character == ')' ||
            character == '"' ||
            character == '`' ||
            character == '#')
        {
            return false;
        }
    }

    return true;
}

QString ProjectWriter::quotedValue(const QString &value)
{
    if (value.contains('`') || value.contains('\n') || value.contains('\r'))
    {
        setError("A project string must not contain a backtick or line break.");
        return QString();
    }

    return QString("`%1`").arg(value);
}

void ProjectWriter::setError(const QString &message)
{
    if (m_errorMessage.isEmpty())
    {
        m_errorMessage = message;
    }
}

bool ProjectWriter::writeRun(QString &text, const Project &project, const QString &name)
{
    const ProjectRun *run = project.run(name);

    if (run == nullptr)
    {
        setError(QString("Run configuration '%1' is missing from the project model.").arg(name));
        return false;
    }

    if (!isValidIdentifier(run->name()))
    {
        setError(QString("Invalid Run configuration identifier '%1'.").arg(name));
        return false;
    }

    if (run->steps().isEmpty())
    {
        setError(QString("Run configuration '%1' does not contain any operations.").arg(name));
        return false;
    }

    text.append(QString("run(%1\n").arg(run->name()));

    if (!appendComments(text, run->comments()))
        return false;

    for (int i = 0; i < run->steps().size(); ++i)
    {
        const ProjectRunStep &step = run->steps().at(i);

        switch (step.type())
        {
        case ProjectRunStepType::ResetHard:
            text.append("    RESET HARD\n");
            break;

        case ProjectRunStepType::ResetSoft:
            text.append("    RESET SOFT\n");
            break;

        case ProjectRunStepType::LoadDisk:
            if (step.deviceNumber() < 4 || step.deviceNumber() > 30 || step.value().isEmpty())
            {
                setError(QString("Run configuration '%1' contains an invalid LOAD_DISK operation.").arg(name));
                return false;
            }

            if (!isValidIdentifier(step.value()))
            {
                setError(QString("Run configuration '%1' contains an invalid Disk name '%2'.").arg(name, step.value()));
                return false;
            }

            if (project.disk(step.value()) == nullptr)
            {
                setError(QString("Run configuration '%1' references undefined Disk '%2'.").arg(name, step.value()));
                return false;
            }

            text.append(QString("    LOAD_DISK %1 %2\n").arg(step.deviceNumber()).arg(step.value()));
            break;

        case ProjectRunStepType::EjectDisk:
            if (step.deviceNumber() < 4 || step.deviceNumber() > 30)
            {
                setError(QString("Run configuration '%1' contains an invalid EJECT IEC device number.").arg(name));
                return false;
            }

            text.append(QString("    EJECT %1\n").arg(step.deviceNumber()));
            break;

        case ProjectRunStepType::ExtractDisk:
            if (step.value().isEmpty() ||
                !isValidIdentifier(step.value()) ||
                project.disk(step.value()) == nullptr ||
                step.fileName().isEmpty() ||
                step.path().isEmpty() ||
                step.fileName().contains('/') ||
                step.fileName().contains('\\') ||
                step.fileName().contains('\n') ||
                step.fileName().contains('\r') ||
                step.path().contains('\n') ||
                step.path().contains('\r') ||
                step.fileName().contains('`') ||
                step.path().contains('`'))
            {
                setError(QString("Run configuration '%1' contains an invalid EXTRACT_DISK operation.").arg(name));
                return false;
            }

            text.append(QString("    EXTRACT_DISK %1 %2 %3\n")
                            .arg(step.value(), quotedValue(step.fileName()), quotedValue(step.path())));
            break;

        case ProjectRunStepType::LoadPRG:
            if (step.value().isEmpty() || !isValidIdentifier(step.value()))
            {
                setError(QString("Run configuration '%1' contains an invalid LOAD_PRG Executable name.").arg(name));
                return false;
            }

            if (project.executable(step.value()) == nullptr)
            {
                setError(QString("Run configuration '%1' references undefined Executable '%2'.").arg(name, step.value()));
                return false;
            }

            text.append(QString("    LOAD_PRG %1\n").arg(step.value()));
            break;

        case ProjectRunStepType::Type:
            if (step.value().isEmpty())
            {
                setError(QString("Run configuration '%1' contains an empty TYPE operation.").arg(name));
                return false;
            }

            for (int characterIndex = 0; characterIndex < step.value().size(); ++characterIndex)
            {
                const QChar character = step.value().at(characterIndex);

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
                    setError(QString("Run configuration '%1' contains an unsupported TYPE character.").arg(name));
                    return false;
                }
            }

            text.append(QString("    TYPE %1").arg(quotedValue(step.value())));

            if (step.enter())
                text.append(" ENTER");

            text.append('\n');
            break;

        case ProjectRunStepType::WaitFor:
            if (step.value() != "READY" &&
                step.value() != "RUNNING" &&
                step.value() != "DONE" &&
                step.value() != "ERROR" &&
                step.value() != "USER_EVENT_1" &&
                step.value() != "USER_EVENT_2" &&
                step.value() != "USER_EVENT_3" &&
                step.value() != "USER_EVENT_4" &&
                step.value() != "USER_EVENT_5")
            {
                setError(QString("Run configuration '%1' contains an invalid WAIT FOR status.").arg(name));
                return false;
            }

            if (step.timeoutSeconds() <= 0 || step.timeoutSeconds() > 1800)
            {
                setError(QString("Run configuration '%1' contains an invalid WAIT timeout.").arg(name));
                return false;
            }

            text.append(QString("    WAIT FOR %1 TIMEOUT %2\n")
                            .arg(step.value())
                            .arg(step.timeoutSeconds()));
            break;

        case ProjectRunStepType::Emulator:
            if (step.value() != "PAUSE" &&
                step.value() != "RESUME" &&
                step.value() != "SPEED HALF" &&
                step.value() != "SPEED NORMAL" &&
                step.value() != "SPEED 2X" &&
                step.value() != "SPEED 3X" &&
                step.value() != "SPEED 4X" &&
                step.value() != "SPEED 5X" &&
                step.value() != "SPEED 6X" &&
                step.value() != "SPEED 7X" &&
                step.value() != "SPEED 8X" &&
                step.value() != "SPEED WARP")
            {
                setError(QString("Run configuration '%1' contains an invalid EMULATOR operation.").arg(name));
                return false;
            }

            text.append(QString("    EMULATOR %1\n").arg(step.value()));
            break;

        default:
            setError(QString("Run configuration '%1' contains an unknown operation.").arg(name));
            return false;
        }
    }

    text.append(")\n");

    return true;
}
