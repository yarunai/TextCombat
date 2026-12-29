#pragma once
#include "EnemyActionHandler.h"
#include <memory>

struct ObservedSpell
{
    std::string name;
    SpellType type = SpellType::None;
    TargetRange range = TargetRange::None;
    StatType targetStat = StatType::None;
};

struct BattleEvent
{
    Character* actor = nullptr;
    Action action = Action::Attack;
    ObservedSpell spell;
    std::vector<std::pair<Character*, int>> targetsAndAmounts;
};

class EnemyAI
{
public:
	EnemyAI() = default;
	virtual ~EnemyAI() = default;
	virtual ActionsInOnce DecideAction(Enemy& actor, std::vector<Character*>& playerList, std::vector<Character*>& enemyList);
	virtual void OnBattleEvent(const BattleEvent& ev) {}
};

std::unique_ptr<EnemyAI> CreateEnemyAI(Enemy& enemy);