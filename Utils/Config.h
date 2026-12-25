#pragma once

#include <string>

// Named SSConfig to avoid collision with AML's mod/config.h (class Config)
class SSConfig
{
public:
    static void MakePaths();
    static void Load();
    static void Save();

    static std::string GetConfigFolder();
};
