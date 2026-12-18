#pragma once

#include "EnemyActionHandler.h"

class EnemyAI
{
public:
	ActionsInOnce DecideAction(Enemy& actor, std::vector<Character*>& playerList, std::vector<Character*>& enemyList);
};