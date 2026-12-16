#pragma once
#include <vector>
#include <string>

//フィールドのステートを定義
enum class FieldState
{
	Normal,
	Menu
};

//マップの種類を表す
enum class MapType
{
	Town,     //街
	Overworld,//外
	Castle    //ラスダン
};

//マップの施設の状態を表す
enum class FacilityType
{
	None, //施設外
	INN,
	ItemShop,
	EquipShop
};

// 現在の場所をひとまとまりにする構造体
struct LocationState
{
	MapType map = MapType::Town;
	FacilityType facility = FacilityType::None;
};

// ゲーム全体のステートを定義
enum class GameState
{
	MainMenu,
	FieldMap,
	Battle,
	Result
};

//ステータス定義
enum class StatType
{//ステータス判別
	None,
	MaxHP,
	MaxMP,
	Attack,
	Defense,
	Speed,
	MagicPower,
	Critical,
	Penetration,
	Avoidance,
	Resistance,
	Count
	//将来的に他のステータスも追加出来る
};

//StatTypeの中身をリストにして返す
inline std::vector<StatType>GetAllBattleStats()
{
	std::vector<StatType> list;
	//enumの内部要素は実質的に1,2などの数字なのでforで回せる
	for (int i = 1; i < static_cast<int>(StatType::Count);i++)
	{
		list.push_back(static_cast<StatType>(i));
	}
	return list;
}

