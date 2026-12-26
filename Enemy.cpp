#include "Enemy.h"

// コンストラクタの実装（flashTimerを0で初期化）
//引数で受け取ったchDropGoldを自分のメンバ変数dropGoldに入れる
//※コンストラクタの引数と、Enemy構造体が持っているメンバ変数は別物
Enemy::Enemy(std::string name, int chDropGold, int chDropExp, int hp, int mp, int atk, int mgpw, int def, int spd, int pen, int res, int crit, int avd, AIType aiType, std::string aiProfile)
	: Character(name, hp, mp, atk, mgpw, def, spd, pen, res, crit, avd), flashTimer(0), dropGold(chDropGold), dropExp(chDropExp), aiType(aiType), aiProfile(aiProfile)
{
}

// flashTimerのゲッター関数
int Enemy::GetFlashTimer() const
{
	return flashTimer;
}

// タイマーを減らす処理
void Enemy::UpdateFlashTimer()
{
	if (flashTimer > 0)
	{
		flashTimer--;
	}
}

// ダメージを受ける処理（上書き版）
int Enemy::TakeDamage(int damageValue)
{
	// 敵独自の追加処理：点滅タイマーをセット
	flashTimer = 100;
	// 親クラスの基本処理をそのまま呼び出す
	return Character::TakeDamage(damageValue);
}