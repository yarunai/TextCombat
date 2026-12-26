#include "RuleBasedAI.h"
#include <DxLib.h>

RuleBasedAI::RuleBasedAI(const AIProfile& aiProfile)
{
	defaultAttackWeight = aiProfile.atkWeight;
	defaultMagicWeight = aiProfile.magicWeight;
	defaultDefendWeight = aiProfile.defendWeight;
}

ActionsInOnce RuleBasedAI::DecideAction(Enemy& actor, std::vector<Character*>& playerList, std::vector<Character*>& enemyList)
{
	candidates.clear();

	//á@Å@çsìÆåÛï‚ÇcandidatesÇ…ãlÇﬂÇÈ
	//á@-1 í èÌçUåÇ
	for (const auto& p : playerList)
	{
		if (!p->IsDead())
		{
			candidates.push_back({ { .actor = &actor, .targets = { p }, .action = Action::Attack }, defaultAttackWeight });
		}
	}

	//á@-2 ñÇñ@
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

	//á@-3 ñhå‰
	candidates.push_back({ { .actor = &actor, .targets = { &actor }, .action = Action::Defend }, defaultDefendWeight });

	//áA ÉãÅ[ÉãÉxÅ[ÉXÇ≈èdÇ›í≤êÆ
	for (auto& c : candidates)
	{
		for (auto& e : c.action.targets)
		{
			switch (c.action.action)
			{
				//áA-1Å@çUåÇ
				case Action::Attack:
					if (e->GetHP() <= e->GetMaxHP() / 4)
					{
						c.weight += defaultAttackWeight;
					}
					break;

				//áA-2Å@ñÇñ@
				case Action::Magic:
					switch (c.action.spell.type)
					{
						case SpellType::Attack:
							if (e->GetHP() <= e->GetMaxHP() / 3)
							{
								c.weight += defaultMagicWeight;
							}
							break;

						case SpellType::Heal:
							if (e->GetHP() <= e->GetMaxHP() / 2)
							{
								c.weight += defaultMagicWeight;
							}

							if (e->GetHP() == e->GetMaxHP())
							{
								c.weight = 0;
							}
							break;

						case SpellType::Buff:
							break;

						case SpellType::Debuff:
							break;
					}
					break;

				//áA-3Å@ñhå‰
				case Action::Defend:
					break;
			}
		}

		//ÉEÉFÉCÉgÇ™0ñ¢ñûÇ»ÇÁ0Ç…í≤êÆ
		if (c.weight < 0) c.weight = 0;
	}
	
	//áBÅ@íäëIÇµÇƒçsìÆÇï‘Ç∑
	//Å@ó·äOÇÃèÍçáÇÕñhå‰Çï‘Ç∑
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