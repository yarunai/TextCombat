#include "RuleBasedAI.h"

ActionsInOnce RuleBasedAI::DecideAction(Enemy& actor, std::vector<Character*>& playerList, std::vector<Character*>& enemyList)
{
	candidates.clear();

	//‡@@s“®Œó•â‚ğcandidates‚É‹l‚ß‚é
	//‡@-1 ’ÊíUŒ‚
	for (const auto& p : playerList)
	{
		if (!p->IsDead())
		{
			candidates.push_back({ { .actor = &actor, .targets = { p }, .action = Action::Attack }, defaultAttackWeight });
		}
	}

	//‡@-2 –‚–@
	for (const auto& s : actor.GetSpells())
	{
		if (actor.GetMP() >= s.mpCost)
		{
			std::vector<Character*> targets;
			switch (s.type)
			{
				case SpellType::Attack:
				case SpellType::Debuff:
				if (s.range == TargetRange::Single)
				{
					for (const auto& p : playerList)
					{
						if (!p->IsDead())
						{
							candidates.push_back({ { .actor = &actor, .targets = { p }, .action = Action::Magic, .spell = { s } }, defaultMagicWeight });
						}
					}
				}
				else
				{
					for (const auto& p : playerList)
					{
						if (!p->IsDead())
						{
							targets.push_back(p);
						}
					}
					candidates.push_back({ { .actor = &actor, .targets = targets, .action = Action::Magic, .spell = { s } }, defaultMagicWeight });
				}
				break;

				case SpellType::Heal:
				case SpellType::Buff:
					if (s.range == TargetRange::Single)
					{
						for (const auto& e : enemyList)
						{
							if (!e->IsDead())
							{
								candidates.push_back({ { .actor = &actor, .targets = { e }, .action = Action::Magic, .spell = { s } }, defaultMagicWeight });
							}
						}
					}
					else
					{
						for (const auto& e : enemyList)
						{
							if (!e->IsDead())
							{
								targets.push_back(e);
							}
						}
						candidates.push_back({ { .actor = &actor, .targets = targets, .action = Action::Magic, .spell = { s } }, defaultMagicWeight });
					}
					break;
			}
		}
	}

	//‡@-3 –hŒä
	candidates.push_back({ { .actor = &actor, .targets = { &actor }, .action = Action::Defend }, defaultDefendWeight });

	//‡A ƒ‹[ƒ‹ƒx[ƒX‚Åd‚İ’²®
	 
	
	//‡B@’Š‘I‚µ‚Äs“®‚ğ•Ô‚·
	//@—áŠO‚Ìê‡‚Í–hŒä‚ğ•Ô‚·
	int totalWeight = 0;
	for (const auto& c : candidates)
	{
		totalWeight += c.weight;
	}
	if (totalWeight <= 0) return ActionsInOnce {.actor = &actor, .action = Action::Defend };

	int r = GetRand(totalWeight - 1);
	for (const auto& c : candidates)
	{
		r -= c.weight;
		if (r < 0)
		{
			return c.action;
		}
	}
	return ActionsInOnce { .actor = &actor, .action = Action::Defend };
}