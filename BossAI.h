#pragma once
#include "EnemyAI.h"

struct PlayerMemory
{
	bool isAlive = true;
	int maxObservedDamage = 0;
	int dealtDamage = 0;
	int healedAmount = 0;
};

class BossAI : public EnemyAI
{
public:
	ActionsInOnce DecideAction(Enemy& actor, std::vector<Character*>& playerList, std::vector<Character*>& enemyList) override;
	void OnBattleEvent(const BattleEvent& ev) override;

private:
	std::map<const Character*, PlayerMemory> memory;
};