#include "Log.h"

#include <fstream>
#include <android/log.h>

static std::ofstream g_LogFile;
static bool g_Opened = false;

void Log::Open(const char* path, const char* name)
{
    std::string full = std::string(path) + name + ".log";
    g_LogFile.open(full, std::ios::out | std::ios::app);
    g_Opened = g_LogFile.is_open();

    if (g_Opened)
        g_LogFile << "==== SECRET SERVICE LOG START ====\n";
}

void Log::Info(const std::string& msg)
{
    __android_log_print(ANDROID_LOG_INFO, "SecretService", "%s", msg.c_str());
    if (g_Opened)
        g_LogFile << "[INFO] " << msg << std::endl;
}

void Log::Error(const std::string& msg)
{
    __android_log_print(ANDROID_LOG_ERROR, "SecretService", "%s", msg.c_str());
    if (g_Opened)
        g_LogFile << "[ERROR] " << msg << std::endl;
}

void Log::Debug(const std::string& msg)
{
    __android_log_print(ANDROID_LOG_DEBUG, "SecretService", "%s", msg.c_str());
    if (g_Opened)
        g_LogFile << "[DEBUG] " << msg << std::endl;
}
