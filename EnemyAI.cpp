#include "EnemyAI.h"

ActionsInOnce EnemyAI::DecideAction(Enemy& actor, std::vector<int>& playerIndices, std::vector<int>& enemyIndices)
{
	return ActionsInOnce { .actor=&actor, .targets = playerIndices[GetRand(playerIndices.size() - 1)], .action = Action::Attack};
}