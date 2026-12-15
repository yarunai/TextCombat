#pragma once
#include <vector>
#include <map>
#include <string>
#include "SpellDatabase.h"
#include "ItemDatabase.h"
#include "Enemy.h"

enum class Action
{
	Attack,
	Magic,
	Item,
	Defend,
	None
};

inline std::string ActionToString(const Action& action)
{
	switch(action)
	{
		case Action::Attack: return "の攻撃！ \n";
		case Action::Defend: return "の防御！ \n";
		case Action::Item:   return "はアイテムを使った！ \n";
			default: return "";
	}
}

struct ActionsInOnce
{
	Enemy* actor;                     //行動する人
	std::vector<Character*> targets; //ターゲットたち
	Action action;                   //行動
	MagicSpell spell = {};           //もし魔法なら、使用する魔法
	ItemData item = {};              //もしアイテムなら、使用するアイテム
};


class EnemyAI
{
public:
	EnemyAI(){};
	EnemyAI& AddAction(const ActionsInOnce& action);
	std::vector<std::string> ExecuteAction();
private:
	std::vector<ActionsInOnce> m_action;
};