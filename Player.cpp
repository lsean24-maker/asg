#include "Player.h"

#include <random>
#include <stdexcept>

// ========================
// Helper RNG functions
// ========================

bool observeBernoulli(double p, int seed)
{
    // Validate probability in [0, 1]
    if (p < 0.0 || p > 1.0)
    {
        throw std::runtime_error("Negative value not allowed");
    }

    std::mt19937 gen(seed);
    std::bernoulli_distribution dist(p);
    return dist(gen);
}

int observeUniformInt(int min, int max, int seed)
{
    // Validate range
    if (min > max)
    {
        throw std::runtime_error("Negative value not allowed");
    }

    std::mt19937 gen(seed);
    std::uniform_int_distribution<int> dist(min, max);
    return dist(gen);
}

// ========================
// Player member functions
// ========================

Player::Player() = default;

Player::Player(std::string name,
               PlayerPosition position,
               std::string team_name,
               int jersey_number,
               int rating)
    : m_name(std::move(name)),
      m_position(position),
      m_team_name(std::move(team_name)),
      m_jersey_number(jersey_number),
      m_rating(rating)
{
    if (jersey_number < 0 || rating < 0)
    {
        throw std::runtime_error("Negative value not allowed");
    }
}

bool Player::execPassingPlay(Player* receiver,
                             Scoreboard* scoreboard,
                             int seed)
{
    if (receiver == nullptr || scoreboard == nullptr)
    {
        throw std::runtime_error("Negative value not allowed");
    }

    if (scoreboard->home_score < 0 ||
        scoreboard->away_score < 0 ||
        scoreboard->current_down < 0 ||
        scoreboard->yards_to_go < 0)
    {
        throw std::runtime_error("Negative value not allowed");
    }

    // Passing attempts for QB and receiver
    m_game_stats.num_pass_attempts++;
    receiver->m_game_stats.num_pass_attempts++;

    // p_pass = (rating_QB + rating_receiver) / 300
    double p_pass =
        static_cast<double>(m_rating + receiver->m_rating) / 300.0;

    if (p_pass < 0.0) p_pass = 0.0;
    if (p_pass > 1.0) p_pass = 1.0;

    bool success = observeBernoulli(p_pass, seed);

    if (!success)
    {
        // unsuccessful pass: no yards, no completions
        return false;
    }

    // Successful completion
    m_game_stats.num_pass_completions++;
    receiver->m_game_stats.num_pass_completions++;

    int yards = observeUniformInt(1, 10, seed + 17);

    m_game_stats.yards_passing += yards;
    receiver->m_game_stats.yards_passing += yards;

    scoreboard->yards_to_go -= yards;
    if (scoreboard->yards_to_go < 0)
        scoreboard->yards_to_go = 0;

    // Touchdown if we reached / crossed the goal line
    if (scoreboard->yards_to_go == 0)
    {
        m_game_stats.num_touchdowns++;
        receiver->m_game_stats.num_touchdowns++;

        // Score for the team in possession ("home" / "away")
        if (scoreboard->possession == "home")
        {
            scoreboard->home_score += 6;
        }
        else if (scoreboard->possession == "away")
        {
            scoreboard->away_score += 6;
        }

        return true;
    }

    return false;
}

bool Player::execRushingPlay(Player* back,
                             Scoreboard* scoreboard,
                             int seed)
{
    if (back == nullptr || scoreboard == nullptr)
    {
        throw std::runtime_error("Negative value not allowed");
    }

    if (scoreboard->home_score < 0 ||
        scoreboard->away_score < 0 ||
        scoreboard->current_down < 0 ||
        scoreboard->yards_to_go < 0)
    {
        throw std::runtime_error("Negative value not allowed");
    }

    back->m_game_stats.num_rush_attempts++;

    // p_run = (rating_QB + rating_runner) / 300
    double p_run =
        static_cast<double>(m_rating + back->m_rating) / 300.0;

    if (p_run < 0.0) p_run = 0.0;
    if (p_run > 1.0) p_run = 1.0;

    bool success = observeBernoulli(p_run, seed);

    if (!success)
    {
        // unsuccessful rush: no yards
        return false;
    }

    int yards = observeUniformInt(1, 5, seed + 9);

    back->m_game_stats.yards_rushing += yards;
    scoreboard->yards_to_go -= yards;
    if (scoreboard->yards_to_go < 0)
        scoreboard->yards_to_go = 0;

    if (scoreboard->yards_to_go == 0)
    {
        back->m_game_stats.num_touchdowns++;

        if (scoreboard->possession == "home")
        {
            scoreboard->home_score += 6;
        }
        else if (scoreboard->possession == "away")
        {
            scoreboard->away_score += 6;
        }

        return true;
    }

    return false;
}
