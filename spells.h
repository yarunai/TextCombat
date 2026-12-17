#pragma once
#include <string>
#include"GameDefines.h"

enum class SpellType
{//魔法のタイプ
	Attack,
	Heal,
	Buff,
	Debuff,
	None
};

enum class TargetRange
{
	Single,
	All,
	None
};

struct MagicSpell
{
	std::string name;
	int mpCost;
	int basePower;
	SpellType type;
	TargetRange range;
	StatType targetStat;
	int buffLastTurn;

	bool empty() const { return name.empty(); }
};