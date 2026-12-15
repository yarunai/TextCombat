#pragma once
#include <string>
#include <map>
#include "Enemy.h"
#include "SpellDatabase.h"

//敵の名前を入れると完成品（ステ+魔法）のEnemyを返してくれる関数
namespace EnemyDatabase
{
	Enemy Get(const std::string& enemyName);
	void Reload();
}
