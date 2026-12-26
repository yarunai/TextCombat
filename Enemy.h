#pragma once
#include "Character.h" // 親クラスの設計図を読み込む

//敵AIの種類
enum class AIType
{
	Random,
	RuleBased,
	Boss,
	None,
};


// 敵クラス
class Enemy : public Character
{//publicはおやくそく　親が公開しているpublicとかの設定のまま使うよって感じ
private:
	int flashTimer; // 敵のみが持つ自分専用の点滅タイマー
	//ドロップ金
	int dropGold;
	//ドロップ経験値
	int dropExp;

	AIType aiType;

	std::string aiProfile;

public:
	// コンストラクタの宣言
	Enemy(std::string name, int dropGold, int dropExp, int hp, int mp, int atk, int mgpw, int def, int spd, int pen = 0, int res = 0, int crit = 5, int avd = 5, AIType aiType = AIType::None, std::string aiProfile = "normal");

	std::string GetAIProfileName() { return aiProfile; }
	// ゲッター関数とタイマー更新関数の宣言
	int GetFlashTimer() const;
	void UpdateFlashTimer();

	int GetDropGold() const { return dropGold; }
	int GetDropExp() const { return dropExp; }

	// 親クラスのダメージ処理を「上書き（override）」する宣言
	int TakeDamage(int damageValue) override;
	AIType GetAIType() { return aiType; }
};