#include "EnemyAI.h"
#include "RandomAI.h"
#include <memory>
#include "RuleBasedAI.h"
#include <DxLib.h>
#include "AIProfileDatabase.h"

ActionsInOnce EnemyAI::DecideAction(Enemy& actor, std::vector<Character*>& playerList, std::vector<Character*>& enemyList)
{
	return ActionsInOnce { .actor = &actor, .targets = { playerList[GetRand(playerList.size() - 1)] }, .action = Action::Attack };
}

std::unique_ptr<EnemyAI> CreateEnemyAI(Enemy& enemy)
{
	switch (enemy.GetAIType())
	{
		case AIType::Random: return std::make_unique<RandomAI>();
		case AIType::RuleBased: return std::make_unique<RuleBasedAI>(AIProfileDatabase::Get(enemy.GetAIProfileName()));
	}
	return std::make_unique<EnemyAI>();
}