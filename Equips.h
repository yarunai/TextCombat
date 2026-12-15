#pragma once
#include<string>
#include"GameDefines.h"

enum class EquipType
{
	Weapon,
	Armor,
	Count,  //装備の種類数
	None    //
};
//structとclassはほぼ同じもの
//違いは何も書かなかったときにprivateになるかpublicになるか
//ただのデータを置く箱なら、勝手にpublicになるstructの方がいい
struct Equipment
{
	std::string name;
	EquipType type;//装備タイプ

	//装備時に上がるステータスたち
	int raiseAttack;
	int raiseDefense;
	int raiseSpeed;
	int raiseMagicPower;
	int raiseCritical;
	int raisePenetration;
	int raiseAvoidance;
	int raiseResistance;

	// ★追加：指定されたステータスの上昇値を返す便利関数
	int GetBonus(StatType type) const
	{
		switch (type)
		{
			case StatType::Attack:      return raiseAttack;
			case StatType::Defense:     return raiseDefense;
			case StatType::Speed:       return raiseSpeed;
			case StatType::MagicPower:  return raiseMagicPower;
			case StatType::Critical:    return raiseCritical;
			case StatType::Penetration: return raisePenetration;
			case StatType::Avoidance:   return raiseAvoidance;
			case StatType::Resistance:  return raiseResistance;
			default:                    return 0;
		}
	}
};