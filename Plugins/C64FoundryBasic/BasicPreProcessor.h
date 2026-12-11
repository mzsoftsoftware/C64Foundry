#pragma once

#include "Language/LanguagePlugin.h"


class Project;


class BasicPreProcessor
{
public:
    LanguageBuildResult process(const Project &project, const QString &executableName) const;
};
