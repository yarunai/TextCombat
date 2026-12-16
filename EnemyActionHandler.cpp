#include "EnemyActionHandler.h"

EnemyActionHandler& EnemyActionHandler::AddAction(const ActionsInOnce& action)
{
	m_action.push_back(action);
	return *this;
}

std::vector<std::string> EnemyActionHandler::ExecuteAction()
{
	std::vector<std::string> result;
	std::string msg;
	for (auto& action : m_action)
	{
		auto& actor = action.actor;
		switch (action.action)
		{
			case Action::Attack:
				for (const auto& target : action.targets)
				{
					//targetの中身はポインタ
					msg = actor->GetName() + "の" + ActionToString(action.action) + target->GetName() + "に" + std::to_string((*action.actor).Attack(*target)) + "のダメージ！";
					if (target->IsDead())
					{
						msg += "\n" + target->GetName() + "は死んでしまった！ ▼";
					}
					result.push_back(msg);
				}
				break;

			case Action::Magic:
				if (action.spell.empty() || actor->GetMP() < action.spell.mpCost)
				{
					msg = actor->GetName() + "は魔法の発動に失敗した！";
					result.push_back(msg);
				}
				else
				{
					bool isConsumeMP = true;
					for (const auto& target : action.targets)
					{
						int actualAmount = actor->CastMagic(*target, action.spell, isConsumeMP);
						std::string actorName = actor->GetName();
						std::string targetName = target->GetName();
						msg = actorName + "の" + action.spell.name + "！\n";
						switch (action.spell.type)
						{
							case SpellType::Attack:
								msg += targetName + "に" + std::to_string(actualAmount) + "のダメージ！";
								if (target->IsDead())
								{
									msg += "\n" + target->GetName() + "は死んでしまった！ ▼";
								}
								break;

							case SpellType::Heal:
								msg += targetName + "のHPが" + std::to_string(actualAmount) + "回復した！";
								break;

							case SpellType::Buff:
								msg += targetName + "の" + StatTypeToString(action.spell) + "が" + std::to_string(actualAmount) + "上昇した！";
								break;

							case SpellType::Debuff:
								msg += targetName + "の" + StatTypeToString(action.spell) + "が" + std::to_string(actualAmount) + "減少した！";
								break;
						}
						result.push_back(msg);
						isConsumeMP = false;
					}
				}
				break;

			case Action::Defend:
				action.actor->StartDefending();
				msg = action.actor->GetName() + "は防御の姿勢を取った！";
				result.push_back(msg);
				break;

			case Action::Item:
				break;
		}
	}
	m_action.clear();
	return result;
}