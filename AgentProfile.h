#pragma once

#include <string>

enum class AgentRank
{
    JuniorAgent = 0,
    SpecialAgent,
    SeniorSpecialAgent,
    SupervisorySpecialAgent,
    AssistantDirector,
    DeputyDirector,
    Director,
    DirectorGeneral
};

class AgentProfile
{
public:
    static bool m_HasProfile;
    static AgentRank m_Rank;
    static int m_Reputation;
    static int m_SuccessfulProtections;
    static int m_FailedProtections;
    static int m_TotalAssignments;
    static std::string m_AgentName;

    static void Load();
    static bool Save();
    static bool CreateNewProfile();
    static bool HasProfile();

    static std::string GetRankName();
    static void AddReputation(int amount);
    static void PromoteIfEligible();
};
