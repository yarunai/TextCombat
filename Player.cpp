#include "Player.h"
#include "EquipmentDatabase.h"
#include "ItemDatabase.h"
#include "GameData.h"
#include <algorithm>

Player::Player(std::string name, int hp, int mp, int atk, int mgpw, int def, int spd, int pen, int res, int crit, int avd)
	: Character(name, hp, mp, atk, mgpw, def, spd, pen, res, crit, avd)
{
	currentWeapon = EquipDatabase::Get(EquipType::Weapon, "ひのきのぼう");
	currentArmor = EquipDatabase::Get(EquipType::Armor, "きのよろい");
	currentExp = 0;
	currentLevel = 1;
} // コンストラクタ

//以下ステータスゲッター関数
int Player::GetStat(StatType type) const
{
	// 親(基礎値＋バフ) ＋ 自分の装備ボーナス を足して返すだけ！
	return (std::min)(999, Character::GetStat(type) + GetEquipBonus(type));
}

//装備ボーナスゲッター関数
int Player::GetEquipBonus(StatType type) const
{
	int equipBonus = 0;

	switch (type)
	{
		case StatType::Attack:
			equipBonus = currentWeapon.GetBonus(type) + currentArmor.GetBonus(type);
			break;
		case StatType::Defense:
			equipBonus = currentWeapon.raiseDefense + currentArmor.raiseDefense;
			break;
		case StatType::Speed:
			equipBonus = currentWeapon.raiseSpeed + currentArmor.raiseSpeed;
			break;
		case StatType::MagicPower:
			equipBonus = currentWeapon.raiseMagicPower + currentArmor.raiseMagicPower;
			break;
		case StatType::Critical:
			equipBonus = currentWeapon.raiseCritical + currentArmor.raiseCritical;
			break;
		case StatType::Penetration:
			equipBonus = currentWeapon.raisePenetration + currentArmor.raisePenetration;
			break;
		case StatType::Avoidance:
			equipBonus = currentWeapon.raiseAvoidance + currentArmor.raiseAvoidance;
			break;
		case StatType::Resistance:
			equipBonus = currentWeapon.raiseResistance + currentArmor.raiseResistance;
			break;
	}
	return equipBonus;
}

int Player::GetPredictedStat(StatType type, const Equipment& newEquip) const
{
	//基礎値+バフを取得
	int baseAndBuff = Character::GetStat(type);

	//各部位のボーナス取得(新しい装備の部位だけnewEquipの数値を使う
	int weaponBonus = (newEquip.type == EquipType::Weapon) ? newEquip.GetBonus(type) : currentWeapon.GetBonus(type);
	int armorBonus = (newEquip.type == EquipType::Armor) ? newEquip.GetBonus(type) : currentArmor.GetBonus(type);
	// int accessoryBonus = (newEquip.type == EquipType::Accessory) ? newEquip.GetBonus(type) : currentAccessory.GetBonus(type); // 将来はこれを入れるだけ！ 

	 //DxLib.hが古いもののせいで、std::minを改変するマクロがあるため、関数名を()で囲みマクロの対象外に
	return (std::min)(999, baseAndBuff + weaponBonus + armorBonus);
}

//引数はinfoCursor、新しい装備名、装備リスト
void Player::ChangeEquipment(int equipType, std::string newEquipName, std::vector<std::string>& inventory)
{
	//①今まで装備していた古い装備の名前をキープ
	std::string oldEquipName = "";

	//今装備している装備の名前を取得
	switch (equipType)
	{
		case 0://武器
		{
			oldEquipName = currentWeapon.name;
			currentWeapon = EquipDatabase::Get(EquipType::Weapon, newEquipName);
			break;
		}
		case 1://防具
		{
			oldEquipName = currentArmor.name;
			currentArmor = EquipDatabase::Get(EquipType::Armor, newEquipName);
			break;
		}

	}

	//②もし古い装備が「なし」以外ならアイテム袋に戻す（配列の最後に追加
	if (oldEquipName != "なし")
	{
		inventory.push_back(oldEquipName);
	}

	//④新しく装備した武器は袋から消滅させる必要がある
	//.end()は最後の要素の次を指すイテレータを取得
	//つまりit != .end()ということは、最初から最後までの要素のどこかにitがあるってこと
	auto it = std::find(inventory.begin(), inventory.end(), newEquipName);
	if (it != inventory.end())
	{
		inventory.erase(it);
	}
}

void Player::AddItem(std::string newItemName, int amount)
{
	for (InventoryItem& item : personalItems)
	{
		//find()は部分一致　==は完全一致
		if (item.name == newItemName)
		{
			item.quantity += amount;
			//breakはforとかのループを抜ける、returnは関数を終わらせる
			return;
		}
	}

	//既にあるアイテムなら追加するっていうif文を抜けてもreturnされてないという事は
	//新規追加するという事
	InventoryItem newItem = { newItemName,amount };
	personalItems.push_back(newItem);
}

bool Player::IsSellItem(std::string sellItemName, int amount)
{
	if (ItemDatabase::Get(sellItemName).sellPrice == -1)
	{
		return false;
	}

	for (InventoryItem& item : personalItems)
	{
		//find()は部分一致　==は完全一致
		if (item.name == sellItemName)
		{
			item.quantity -= amount;
			//breakはforとかのループを抜ける、returnは関数を終わらせる
			return true;
		}
	}
	return false;
}

