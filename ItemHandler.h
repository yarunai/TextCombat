#pragma once
#include "ItemDatabase.h"
#include "Character.h"

//3つめに戦闘参加キャラ全員のリストを引数、デフォルトで空にしておくことでFieldでも使えるように
ItemUseResult ExecuteItemEffect(std::vector<Character*>& targets, const ItemData& item);
ItemUseResult UseItem(std::vector<Character*>& targets, std::vector<InventoryItem>& items, int itemIndex);
