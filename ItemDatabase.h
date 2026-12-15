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