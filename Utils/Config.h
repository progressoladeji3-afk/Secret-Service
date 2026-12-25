#pragma once

#include <string>

class Config
{
public:
    static void MakePaths();
    static void Load();
    static void Save();

    static std::string GetConfigFolder();
};
