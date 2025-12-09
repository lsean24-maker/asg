#include "Game.h"

#include <iostream>
#include <fstream>
#include <string>

// ========================
// Constructors
// ========================

Game::Game() = default;

Game::Game(Team* home_team,
           Team* away_team,
           Scoreboard* scoreboard)
    : m_home_team(home_team),
      m_away_team(away_team),
      m_scoreboard(scoreboard)
{
}

// ========================
// Game methods
// ========================

void Game::simulatePregame(int seed)
{
    if (!m_home_team || !m_away_team || !m_scoreboard)
        return;

    std::cout << m_away_team->getName()
              << " @ "
              << m_home_team->getName()
              << std::endl;

    // Decide who starts (0 = home, 1 = away)
    int toss = observeUniformInt(0, 1, seed);

    if (toss == 0)
    {
        m_scoreboard->possession = "home";
        std::cout << m_home_team->getName()
                  << " starts the game."
                  << std::endl;
    }
    else
    {
        m_scoreboard->possession = "away";
        std::cout << m_away_team->getName()
                  << " starts the game."
                  << std::endl;
    }

    std::cout << "Pregame is over." << std::endl;
}

void Game::simulateHalftime()
{
    if (!m_home_team || !m_away_team || !m_scoreboard)
        return;

    std::cout << "First half is over." << std::endl;

    displayScoreboard(m_home_team->getName(),
                      m_away_team->getName(),
                      m_scoreboard);

    m_home_team->displayTeamStats();
    m_away_team->displayTeamStats();

    // Switch possession for second half
    if (m_scoreboard->possession == "home")
        m_scoreboard->possession = "away";
    else if (m_scoreboard->possession == "away")
        m_scoreboard->possession = "home";
}

void Game::simulateEndgame()
{
    if (!m_home_team || !m_away_team || !m_scoreboard)
        return;

    std::cout << "Game is over." << std::endl;

    displayScoreboard(m_home_team->getName(),
                      m_away_team->getName(),
                      m_scoreboard);

    m_home_team->displayTeamStats();
    m_away_team->displayTeamStats();

    if (m_scoreboard->home_score > m_scoreboard->away_score)
    {
        std::cout << m_home_team->getName()
                  << " wins the game."
                  << std::endl;
    }
    else if (m_scoreboard->home_score < m_scoreboard->away_score)
    {
        std::cout << m_away_team->getName()
                  << " wins the game."
                  << std::endl;
    }
    else
    {
        std::cout << "It is a draw." << std::endl;
    }
}

void Game::simulateGameDay(int seed)
{
    if (!m_home_team || !m_away_team || !m_scoreboard)
        return;

    // Initialize scoreboard
    m_scoreboard->home_score = 0;
    m_scoreboard->away_score = 0;
    m_scoreboard->current_down = 1;
    m_scoreboard->yards_to_go = 10;

    // PREGAME
    simulatePregame(seed);

    // First half
    if (m_scoreboard->possession == "home")
    {
        m_home_team->simulatePossession(m_scoreboard);
    }
    else
    {
        m_away_team->simulatePossession(m_scoreboard);
    }

    // HALFTIME
    simulateHalftime();

    // Second half (possession already switched in halftime)
    if (m_scoreboard->possession == "home")
    {
        m_home_team->simulatePossession(m_scoreboard);
    }
    else
    {
        m_away_team->simulatePossession(m_scoreboard);
    }

    // ENDGAME
    simulateEndgame();
}

void Game::saveGameStats()
{
    if (!m_home_team || !m_away_team)
        return;

    auto write_team_stats = [](Team* team,
                               Team* opponent,
                               bool is_home)
    {
        if (!team || !opponent) return;

        for (const auto& p : team->m_roster)
        {
            std::string filename =
                team->m_name + "_" +
                std::to_string(p.m_jersey_number) + ".csv";

            std::ofstream fout(filename, std::ios::app);
            if (!fout) continue;

            std::string opp_name = opponent->m_name;
            if (!is_home)
                opp_name = "@" + opp_name;

            fout << opp_name << ","
                 << p.m_game_stats.num_pass_attempts << ","
                 << p.m_game_stats.num_pass_completions << ","
                 << p.m_game_stats.num_rush_attempts << ","
                 << p.m_game_stats.num_touchdowns << ","
                 << p.m_game_stats.yards_passing << ","
                 << p.m_game_stats.yards_rushing
                 << "\n";
        }
    };

    write_team_stats(m_home_team, m_away_team, true);
    write_team_stats(m_away_team, m_home_team, false);
}

// ========================
// Free helper function
// ========================

void displayScoreboard(const std::string& home_name,
                       const std::string& away_name,
                       const Scoreboard* scoreboard)
{
    if (!scoreboard) return;

    std::cout << "Score" << std::endl;
    std::cout << home_name << ": " << scoreboard->home_score
              << " - "
              << away_name << ": " << scoreboard->away_score
              << std::endl;
}
