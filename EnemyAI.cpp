#include "EnemyAI.h"

EnemyAI& EnemyAI::AddAction(const ActionsInOnce& action)
{
	m_action.push_back(action);
	return *this;
}

std::vector<std::string> EnemyAI::ExecuteAction()
{
	std::vector<std::string> result;
	for (ActionsInOnce& action : m_action)
	{
		switch (action.action)
		{
			case Action::Attack:
				for (const auto& target : action.targets)
				{
					//targetの中身はポインタ
					result.push_back(action.actor->GetName() + ActionToString(action.action) + target->GetName() + "に" + std::to_string((*action.actor).Attack(*target)) + "のダメージ！ ▼");
				}
				break;
			case Action::Magic:
			case Action::Defend:
			case Action::Item:
		}
	}
	m_action.clear();
	return result;
}