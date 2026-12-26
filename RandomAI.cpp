#include "RandomAI.h"
#include <DxLib.h>

ActionsInOnce RandomAI::DecideAction(Enemy& actor, std::vector<Character*>& playerList, std::vector<Character*>& enemyList)
{
	ActionsInOnce result;
	result.actor = &actor;
	do
	{
		result.action = static_cast<Action>(GetRand(static_cast<size_t>(Action::Count) - 1));
	} while (result.action == Action::Item || (result.action == Action::Magic && actor.GetSpells().empty()));

	switch (result.action)
	{
		case Action::Attack:
			result.targets = { playerList[GetRand(playerList.size() - 1)] };
			break;

		case Action::Magic:
		{
			MagicSpell useSpell = actor.GetSpells()[GetRand(actor.GetSpells().size() - 1)];
			result.spell = useSpell;
			switch (useSpell.type)
			{
				case SpellType::Attack:
				case SpellType::Debuff:
					switch (useSpell.range)
					{
						case TargetRange::Single:
							result.targets = { playerList[GetRand(playerList.size() - 1)] };
							break;

						case TargetRange::All:
							result.targets = { playerList };
							break;
					}
					break;

				case SpellType::Heal:
				case SpellType::Buff:
					switch (useSpell.range)
					{
						case TargetRange::Single:
							result.targets = { enemyList[GetRand(enemyList.size() - 1)] };
							break;

						case TargetRange::All:
							result.targets = { enemyList };
							break;
					}
					break;
			}
			break;
		}

		case Action::Defend:
			result.targets = { &actor };
			break;
		/*
		case Action::Item:
		{
			ItemData useItem = ItemDatabase::Get(actor.GetPersonalItems()[GetRand(actor.GetPersonalItems().size() - 1)].name);
			result.item = useItem;
			switch (useItem.type)
			{
				case ItemType::Heal:
					switch (useItem.range)
					{
						case ItemRange::Single:
							result.targets = { enemyList[GetRand(enemyList.size() - 1)] };
							break;

						case ItemRange::All:
							result.targets = { enemyList };
							break;
					}
					break;

				case ItemType::Revive:
					break;

				case ItemType::RuleHacking:
					break;
			}
			break;
		}
		*/
	}
	
	return result;
}