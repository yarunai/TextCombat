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
	Count
};

inline std::string ActionToString(const Action& action)
{
	switch(action)
	{
		case Action::Attack: return "攻撃！ \n";
		case Action::Defend: return "防御！ \n";
		case Action::Item:   return "アイテムを使った！ \n";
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


class EnemyActionHandler
{
public:
	EnemyActionHandler(){};
	EnemyActionHandler& AddAction(const ActionsInOnce& action);
	std::vector<std::string> ExecuteAction();
private:
	//一ターンでやる行動すべてが入ったもの
	std::vector<ActionsInOnce> m_action;
};