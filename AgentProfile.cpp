#include "AgentProfile.h"
#include "Utils/Log.h"
#include "Utils/Config.h"

#include <fstream>
#include <sstream>

bool AgentProfile::m_HasProfile = false;
AgentRank AgentProfile::m_Rank = AgentRank::JuniorAgent;
int AgentProfile::m_Reputation = 0;
int AgentProfile::m_SuccessfulProtections = 0;
int AgentProfile::m_FailedProtections = 0;
int AgentProfile::m_TotalAssignments = 0;
std::string AgentProfile::m_AgentName = "Agent";

static const char* RankNames[] = {
    "Junior Agent",
    "Special Agent",
    "Senior Special Agent",
    "Supervisory Special Agent",
    "Assistant Director",
    "Deputy Director",
    "Director",
    "Director General"
};

void AgentProfile::Load()
{
    std::string path = SSConfig::GetConfigFolder() + "/agent_profile.ini";

    std::ifstream file(path);
    if (!file.is_open())
    {
        m_HasProfile = false;
        Log::Info("No agent profile found.");
        return;
    }

    std::string line;
    while (std::getline(file, line))
    {
        if (line.find("HasProfile=") == 0)
            m_HasProfile = (line.substr(10) == "1");
        else if (line.find("Rank=") == 0)
            m_Rank = static_cast<AgentRank>(std::stoi(line.substr(5)));
        else if (line.find("Reputation=") == 0)
            m_Reputation = std::stoi(line.substr(11));
        else if (line.find("Successful=") == 0)
            m_SuccessfulProtections = std::stoi(line.substr(11));
        else if (line.find("Failed=") == 0)
            m_FailedProtections = std::stoi(line.substr(7));
        else if (line.find("TotalAssignments=") == 0)
            m_TotalAssignments = std::stoi(line.substr(17));
        else if (line.find("Name=") == 0)
            m_AgentName = line.substr(5);
    }

    file.close();
    Log::Info("Agent profile loaded. Rank: " + GetRankName());
}

void AgentProfile::Save()
{
    std::string path = SSConfig::GetConfigFolder() + "/agent_profile.ini";

    std::ofstream file(path);
    if (!file.is_open())
    {
        Log::Error("Failed to save agent profile!");
        return;
    }

    file << "HasProfile=" << (m_HasProfile ? "1" : "0") << "\n";
    file << "Rank=" << static_cast<int>(m_Rank) << "\n";
    file << "Reputation=" << m_Reputation << "\n";
    file << "Successful=" << m_SuccessfulProtections << "\n";
    file << "Failed=" << m_FailedProtections << "\n";
    file << "TotalAssignments=" << m_TotalAssignments << "\n";
    file << "Name=" << m_AgentName << "\n";

    file.close();
    Log::Info("Agent profile saved.");
}

void AgentProfile::CreateNewProfile()
{
    m_HasProfile = true;
    m_Rank = AgentRank::JuniorAgent;
    m_Reputation = 0;
    m_SuccessfulProtections = 0;
    m_FailedProtections = 0;
    m_TotalAssignments = 0;
    m_AgentName = "Agent";

    Save();
    Log::Info("New agent profile created (Junior Agent)");
}

bool AgentProfile::HasProfile()
{
    return m_HasProfile;
}

std::string AgentProfile::GetRankName()
{
    int idx = static_cast<int>(m_Rank);
    if (idx < 0 || idx > 7) return "Unknown";
    return RankNames[idx];
}

void AgentProfile::AddReputation(int amount)
{
    m_Reputation += amount;
    if (m_Reputation < 0) m_Reputation = 0;
    PromoteIfEligible();
    Save();
}

void AgentProfile::PromoteIfEligible()
{
    // Simple thresholds for now (will be refined later)
    int thresholds[] = { 0, 50, 150, 300, 500, 800, 1200, 2000 };

    int current = static_cast<int>(m_Rank);
    for (int i = 7; i > current; i--)
    {
        if (m_Reputation >= thresholds[i])
        {
            m_Rank = static_cast<AgentRank>(i);
            Log::Info("PROMOTED to " + GetRankName());
            break;
        }
    }
}
