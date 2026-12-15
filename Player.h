#pragma once
#include "Character.h"
#include "Equips.h"
#include "ItemDatabase.h"
//プレイヤークラス
class Player : public Character {
public:
    Player(std::string name, int hp, int mp, int atk, int mgpw, int def, int spd,int pen, int res, int crit, int avd);
    Equipment currentWeapon;
    Equipment currentArmor;

    int GetStat(StatType type) const override;

    int GetEquipBonus(StatType type) const;

    int GetPredictedStat(StatType type, const Equipment& newEquip) const;
    void ChangeEquipment(int equipType, std::string newWeaponName, std::vector<std::string>& weaponInventory);
    std::vector<InventoryItem>& GetPersonalItems() { return personalItems; };
    void AddItem(std::string newItemName, int amount);
    bool IsSellItem(std::string sellItemName, int amount);
    void AddExp(int amount) { currentExp += amount; }
    void AddLevel() { currentLevel++; }
    int GetCurrentExp() { return currentExp; }
    int GetCurrentLevel() { return currentLevel; }
    void ResetExp() { currentExp = 0; }
    void ResetLv() { currentLevel = 1; }

    //装備とかのリセット関数
private:
    //そのキャラだけが持っている個人アイテムリスト
    std::vector<InventoryItem> personalItems;
    //経験値レベル
    int currentExp;
    int currentLevel;
};
