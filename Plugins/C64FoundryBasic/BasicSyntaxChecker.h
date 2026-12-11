#pragma once

#include "Language/LanguagePlugin.h"


class Project;


class BasicSyntaxChecker
{
public:
    LanguageBuildResult check(const Project &project, const QString &executableName) const;
};
