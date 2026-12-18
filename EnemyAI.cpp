#include "EnemyAI.h"

ActionsInOnce EnemyAI::DecideAction(Enemy& actor, std::vector<Character*>& playerList, std::vector<Character*>& enemyList)
{
	return ActionsInOnce { .actor = &actor, .targets = { playerList[GetRand(playerList.size() - 1)] }, .action = Action::Attack };
}