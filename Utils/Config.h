#pragma once

#include <string>

class SSConfig
{
public:
    static void MakePaths();
    static void Load();
    static void Save();

    static std::string GetConfigFolder();

    // 3D HQ logo model ID (vanilla SA or custom installed DFF)
    // Default 1226 = bollard (always exists). Set LogoModelId= in settings for custom seal.
    static int GetLogoModelId();
};
