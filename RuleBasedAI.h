#pragma once
#include "EnemyAI.h"

struct ActionCandidate
{
	ActionsInOnce action;
	int weight;
};

class RuleBasedAI : public EnemyAI
{
public:
	ActionsInOnce DecideAction(Enemy& actor, std::vector<Character*>& playerList, std::vector<Character*>& enemyList) override;

private:
	std::vector<ActionCandidate> candidates;
	int defaultAttackWeight = 20;
	int defaultMagicWeight = 20;
	int defaultDefendWeight = 20;

};