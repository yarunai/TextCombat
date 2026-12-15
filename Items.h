#pragma once
#include <string>
#include "GameDefines.h"
enum class ItemType {
	None,
	Heal,
	Revive,
	StatUp,
	RuleHacking
};

//ルールハッキングの具体例
enum class RuleHackType {
	None,
	ReverseHealDamage,  //回復ダメージ反転
 	StatShuffleOnly,    //8ステータスシャッフル
	TotalChaosShuffle   //HP/MP含む全シャッフル
};

enum class ItemRange {
	None,
	Single,
	Range,
	All
};

struct ItemData {
	std::string name;   
	std::string description;

	ItemType type;//アイテムの大分類
	ItemRange range;

	int healHP; //heal用
	int healMP; //同上

	int shopPrice = -1;//店売りの値段
	int sellPrice = -1;//店に売る値段

	//StatUp/Maxup用 
	StatType targetStat;//何を上げるか
	int StatUpMin;
	int StatUpMax;

	RuleHackType hackType;//ルールハッキング用
	int hackDuration;//ハッキング継続ターン数
	//コンストラクタを無くし、指定初期化子でやるように
};

//名前と個数
struct InventoryItem {
	std::string name; //名前
	int quantity;     //個数
};
