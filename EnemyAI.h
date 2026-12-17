#pragma once

#include "EnemyActionHandler.h"

class EnemyAI
{
	ActionsInOnce DecideAction(Enemy& actor, std::vector<int>& playerIndices, std::vector<int>& enemyIndices);
};