#include "BasicCompiler.h"

#include "Project/Project.h"


LanguageBuildResult BasicCompiler::compile(const Project &project, const QString &executableName) const
{
    Q_UNUSED(project);
    Q_UNUSED(executableName);

    LanguageBuildResult result;

    LanguageDiagnostic diagnostic;
    diagnostic.severity = LanguageDiagnosticSeverity::Error;
    diagnostic.message = QStringLiteral("The BASIC compiler has not been implemented yet.");

    result.diagnostics.append(diagnostic);

    return result;
}
