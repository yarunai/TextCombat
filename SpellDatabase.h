#pragma once
#include <string>

struct MagicSpell
{
	std::string name;
	int mpCost;
	int basePower;
	SpellType type;
	TargetRange range;
	StatType targetStat;
	int buffLastTurn;
	bool empty() const
	{
		return name == "";
	}
};

namespace SpellDatabase
{
	MagicSpell Get(const std::string& spellName);
	void Reload();
}