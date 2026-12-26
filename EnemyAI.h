#pragma once
#include "EnemyActionHandler.h"
#include <memory>

class EnemyAI
{
public:
	EnemyAI() = default;
	virtual ~EnemyAI() = default;
	virtual ActionsInOnce DecideAction(Enemy& actor, std::vector<Character*>& playerList, std::vector<Character*>& enemyList);
};

std::unique_ptr<EnemyAI> CreateEnemyAI(Enemy& enemy);