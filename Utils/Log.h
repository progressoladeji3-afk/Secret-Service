#pragma once

#include <string>

class Log
{
public:
    static void Open(const char* path, const char* name);
    static void Info(const std::string& msg);
    static void Error(const std::string& msg);
    static void Debug(const std::string& msg);
};
