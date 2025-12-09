#include "Team.h"

#include <iostream>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

// Helper: pick random player of a position
static Player* pickByPosition(std::vector<Player>& roster,
                              PlayerPosition pos,
                              int seed)
{
    std::vector<Player*> pool;
    for (auto& p : roster)
    {
        if (p.m_position == pos)
            pool.push_back(&p);
    }

    if (pool.empty())
        return nullptr;

    int idx = observeUniformInt(0,
                                static_cast<int>(pool.size()) - 1,
                                seed);
    return pool[idx];
}

// ========================
// Constructors
// ========================

Team::Team() = default;

Team::Team(std::string name)
    : m_name(std::move(name))
{
    std::ifstream fin("teams/" + m_name + ".csv");
    if (fin)
    {
        loadTeam(fin);
    }
}

// ========================
// Simple getters / setters
// ========================

std::string Team::getName()
{
    return m_name;
}

void Team::setName(std::string name)
{
    m_name = std::move(name);
}

// ========================
// Core logic
// ========================

double Team::calcPlayProb()
{
    // r_passing: average rating of players who can receive a pass (WR, TE)
    // r_rushing: average rating of players who can rush (QB, RB, TE)

    int pass_sum = 0, pass_count = 0;
    int rush_sum = 0, rush_count = 0;

    for (auto& p : m_roster)
    {
        if (p.m_position == PlayerPosition::WR ||
            p.m_position == PlayerPosition::TE)
        {
            pass_sum += p.m_rating;
            pass_count++;
        }

        if (p.m_position == PlayerPosition::QB ||
            p.m_position == PlayerPosition::RB ||
            p.m_position == PlayerPosition::TE)
        {
            rush_sum += p.m_rating;
            rush_count++;
        }
    }

    double r_passing =
        pass_count ? static_cast<double>(pass_sum) / pass_count : 0.0;
    double r_rushing =
        rush_count ? static_cast<double>(rush_sum) / rush_count : 0.0;

    if (r_passing == 0.0 && r_rushing == 0.0)
        return 0.5;

    return r_passing / (r_passing + r_rushing);
}

Player* Team::getQB()
{
    for (auto& p : m_roster)
    {
        if (p.m_position == PlayerPosition::QB)
            return &p;
    }
    return nullptr;
}

Player* Team::getPlayer(Play play, int seed)
{
    if (play == Play::PASSING)
    {
        // WR, TE
        std::vector<Player*> pool;
        for (auto& p : m_roster)
        {
            if (p.m_position == PlayerPosition::WR ||
                p.m_position == PlayerPosition::TE)
            {
                pool.push_back(&p);
            }
        }

        if (pool.empty())
            return getQB();

        int idx = observeUniformInt(0,
                                    static_cast<int>(pool.size()) - 1,
                                    seed);
        return pool[idx];
    }
    else
    {
        // RUSHING: RB, QB, TE
        std::vector<Player*> pool;
        for (auto& p : m_roster)
        {
            if (p.m_position == PlayerPosition::RB ||
                p.m_position == PlayerPosition::QB ||
                p.m_position == PlayerPosition::TE)
            {
                pool.push_back(&p);
            }
        }

        if (pool.empty())
            return getQB();

        int idx = observeUniformInt(0,
                                    static_cast<int>(pool.size()) - 1,
                                    seed);
        return pool[idx];
    }
}

void Team::simulatePossession(Scoreboard* scoreboard)
{
    if (scoreboard == nullptr)
        throw std::runtime_error("Negative value not allowed");

    Player* qb = getQB();
    if (!qb)
        return;

    // Start of possession: first down, 10 yards to go
    scoreboard->current_down = 1;
    scoreboard->yards_to_go = 10;

    for (int down = 1; down <= 4 && scoreboard->yards_to_go > 0; ++down)
    {
        scoreboard->current_down = down;

        double p_play = calcPlayProb();
        bool is_pass = observeBernoulli(p_play, 100 + down);

        bool td = false;

        if (is_pass)
        {
            Player* rec = getPlayer(Play::PASSING, 200 + down);
            if (!rec) rec = qb;

            td = qb->execPassingPlay(rec, scoreboard, 300 + down);
        }
        else
        {
            Player* runner = getPlayer(Play::RUSHING, 400 + down);
            if (!runner) runner = qb;

            td = qb->execRushingPlay(runner, scoreboard, 500 + down);
        }

        if (td)
        {
            // Touchdown ends possession
            return;
        }
    }
}

void Team::loadTeam(std::ifstream& fin)
{
    m_roster.clear();

    std::string line;
    while (std::getline(fin, line))
    {
        if (line.empty())
            continue;

        std::stringstream ss(line);
        std::string name;
        std::string pos_str;
        int number = 0;
        int rating = 0;

        std::getline(ss, name, ',');
        std::getline(ss, pos_str, ',');
        ss >> number;
        ss.ignore(1); // skip comma
        ss >> rating;

        PlayerPosition pos = PlayerPosition::NUM_POSITIONS;
        if (pos_str == "QB") pos = PlayerPosition::QB;
        else if (pos_str == "RB") pos = PlayerPosition::RB;
        else if (pos_str == "WR") pos = PlayerPosition::WR;
        else if (pos_str == "TE") pos = PlayerPosition::TE;

        m_roster.emplace_back(name, pos, m_name, number, rating);
    }
}

std::string Team::chooseOpponent(std::vector<std::string>& team_names,
                                 int seed)
{
    std::vector<std::string> options;
    for (auto& n : team_names)
    {
        if (n != m_name)
            options.push_back(n);
    }

    if (options.empty())
        return m_name;

    int idx = observeUniformInt(0,
                                static_cast<int>(options.size()) - 1,
                                seed);
    return options[idx];
}

Error Team::displayPlayers() const
{
    if (m_roster.empty())
        return Error::MISSING;

    for (const auto& p : m_roster)
    {
        std::cout << p.m_name << " "
                  << p.m_jersey_number << "\n";
    }

    return Error::SUCCESS;
}

Error Team::addPlayer(const std::string& name,
                      const std::string& str_position,
                      int jersey_number,
                      int rating)
{
    // Validate basic ranges
    if (jersey_number < 0 || rating < 0)
        return Error::INVALID;

    PlayerPosition pos;

    if (str_position == "QB") pos = PlayerPosition::QB;
    else if (str_position == "RB") pos = PlayerPosition::RB;
    else if (str_position == "WR") pos = PlayerPosition::WR;
    else if (str_position == "TE") pos = PlayerPosition::TE;
    else
        return Error::INVALID;

    // Check jersey uniqueness
    for (auto& p : m_roster)
    {
        if (p.m_jersey_number == jersey_number)
            return Error::UNAVAILABLE;
    }

    m_roster.emplace_back(name, pos, m_name, jersey_number, rating);

    // Also append to CSV
    std::ofstream fout("teams/" + m_name + ".csv", std::ios::app);
    if (fout)
    {
        fout << "\n" << name << ","
             << str_position << ","
             << jersey_number << ","
             << rating;
    }

    return Error::SUCCESS;
}

void Team::displayTeamStats() const
{
    for (const auto& p : m_roster)
    {
        std::cout << p.m_name
                  << " TD: " << p.m_game_stats.num_touchdowns
                  << " PassAtt: " << p.m_game_stats.num_pass_attempts
                  << " PassComp: " << p.m_game_stats.num_pass_completions
                  << " RushAtt: " << p.m_game_stats.num_rush_attempts
                  << " PassYds: " << p.m_game_stats.yards_passing
                  << " RushYds: " << p.m_game_stats.yards_rushing
                  << "\n";
    }
}
