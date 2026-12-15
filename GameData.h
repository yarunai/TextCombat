// --- GameData.h ---
#pragma once
#include <vector>
#include <string>
#include "GameDefines.h"
#include "Player.h"        // Player を使うために必要
#include "ItemDatabase.h"  // InventoryItem を使うために必要（ここに引っ越したので）
//ゲーム全体で共有する情報を記録する箱、シーンを跨いで変化する可能性のある変数たち ≒セーブデータとしてファイルに書き出して保存しなければいけないもの
struct GameData
{
	std::vector<Player> party; //ゲーム全体で共有する唯一の実体パーティーデータ
	LocationState currentMap;
	bool isBossBattle;
	int gold = 100;//所持金 　宣言と同時に初期値を設定できる

	std::vector<std::string> ownedWeapons;
	std::vector<std::string> ownedArmors;
	std::vector<InventoryItem> ownedItems;

	std::vector<std::string> msgQueue;
};

