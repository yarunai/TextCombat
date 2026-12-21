#pragma once
#include "EnemyAI.h"

class RandomAI : public EnemyAI
{
public:
	ActionsInOnce DecideAction(Enemy& actor, std::vector<Character*>& playerList, std::vector<Character*>& enemyList) override;
};