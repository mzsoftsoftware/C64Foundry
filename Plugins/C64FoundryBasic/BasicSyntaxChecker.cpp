#include "BasicSyntaxChecker.h"

#include "Project/Project.h"


LanguageBuildResult BasicSyntaxChecker::check(const Project &project, const QString &executableName) const
{
    Q_UNUSED(project);
    Q_UNUSED(executableName);

    LanguageBuildResult result;
    result.success = true;

    return result;
}
