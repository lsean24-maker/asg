#pragma once

#include "Player.h"
#include "Team.h"
#include "Game.h"

#include <string>
#include <vector>

Error playGame(std::vector<std::string>& team_names);
void help();
Error processRosterCommands();