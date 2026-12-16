#pragma once
#include <string>
#include <map>
#include <DxLib.h>
#include "Items.h"
#include "CsvLoader.h"

//アイテムを使用した結果を返す領収書
struct ItemUseResult
{
	bool isConsumed = false; //アイテムを消費したか？
	bool isRuleHacked = false;//ルールハックしたか？
	int value1 = 0;          //回復量やステータス上昇量などのメイン数値
	int value2 = 0;          //MP回復量などのサブ数値
	std::vector<std::string> effectText;  //変化メッセージ
};

namespace ItemDatabase
{
	ItemData Get(const std::string& itemName);

	void Reload();
}

inline std::string StatTypeToString(const ItemData& s)
{
	auto ss = s.targetStat;
	switch (ss)
	{
		case StatType::MaxHP:       return "最大HP";
		case StatType::MaxMP:       return "最大MP";
		case StatType::Attack:      return "こうげき力";
		case StatType::Defense:     return "ぼうぎょ力";
		case StatType::Speed:       return "すばやさ";
		case StatType::MagicPower:  return "まりょく";
		case StatType::Critical:    return "かいしん率";
		case StatType::Avoidance:   return "かいひ率";
		case StatType::Penetration: return "かんつう";
		case StatType::Resistance:  return "ていこう";
		default:                    return ""; // ← どれにも当てはまらない時の保険！
	}
}