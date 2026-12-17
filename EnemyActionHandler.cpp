#include "EnemyActionHandler.h"

EnemyActionHandler& EnemyActionHandler::AddAction(const ActionsInOnce& action)
{
	m_action.push_back(action);
	return *this;
}

std::vector<std::string> EnemyActionHandler::ExecuteAction()
{
	std::vector<std::string> msgs;

	for (auto& action : m_action)
	{
		auto& actor = action.actor;
		switch (action.action)
		{
			case Action::Attack:
				for (const auto& target : action.targets)
				{
					//targetの中身はポインタ
					msgs.push_back(actor->GetName() + "の" + ActionToString(action.action) + target->GetName() + "に" + std::to_string((*action.actor).Attack(*target)) + "のダメージ！");
					if (target->IsDead())
					{
						msgs.push_back(target->GetName() + "は死んでしまった！ ▼");
					}
				}
				break;

			case Action::Magic:
				if (action.spell.empty() || actor->GetMP() < action.spell.mpCost)
				{
					msgs.push_back(actor->GetName() + "は魔法の発動に失敗した！");
				}
				else
				{
					bool isConsumeMP = true;
					msgs.push_back(actor->GetName() + "の" + action.spell.name + "！");
					for (const auto& target : action.targets)
					{
						int actualAmount = actor->CastMagic(*target, action.spell, isConsumeMP);
						std::string actorName = actor->GetName();
						std::string targetName = target->GetName();
						switch (action.spell.type)
						{
							case SpellType::Attack:
								msgs.push_back(targetName + "に" + std::to_string(actualAmount) + "のダメージ！");
								if (target->IsDead())
								{
									msgs.push_back(target->GetName() + "は死んでしまった！ ▼");
								}
								break;

							case SpellType::Heal:
								msgs.push_back(targetName + "のHPが" + std::to_string(actualAmount) + "回復した！");
								break;

							case SpellType::Buff:
								msgs.push_back(targetName + "の" + StatTypeToString(action.spell) + "が" + std::to_string(actualAmount) + "上昇した！");
								break;

							case SpellType::Debuff:
								msgs.push_back(targetName + "の" + StatTypeToString(action.spell) + "が" + std::to_string(actualAmount) + "減少した！");
								break;
						}
						isConsumeMP = false;
					}
				}
				break;

			case Action::Defend:
				action.actor->StartDefending();
				msgs.push_back(action.actor->GetName() + "は防御の姿勢を取った！");
				break;

			case Action::Item:
				auto useResult = actor->GetResultUseItem(action.item, action.targets);
				msgs.push_back(action.actor->GetName() + "は" + action.item.name + "を使った！");
				for(const auto& msg : useResult.effectText)
				{
					msgs.push_back(msg);
				}
				break;
		}
	}
	m_action.clear();
	return msgs;
}