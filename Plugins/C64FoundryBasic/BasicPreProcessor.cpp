#include "BasicPreProcessor.h"

#include "Project/Project.h"


LanguageBuildResult BasicPreProcessor::process(const Project &project, const QString &executableName) const
{
    Q_UNUSED(project);
    Q_UNUSED(executableName);

    LanguageBuildResult result;
    result.success = true;

    return result;
}
