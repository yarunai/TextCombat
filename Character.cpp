#include "Character.h"
#include "Items.h"
#include "ItemHandler.h"
#include <algorithm>

// コンストラクタの実装
// （:の後に書くと生まれた瞬間処理が行なわれる）
Character::Character(std::string chName, int chHp, int chMp, int chAttack, int chmgPower, int chDef, int chSpeed, int chPen, int chRes, int chCrit, int chAvd)
	: name(chName), hp(chHp), mp(chMp), IsDefend(false)
{
	this->baseName = this->name;

	//ここでstd::mapに全ステータスの初期値を一気に入れる
	stats =
	{
		{ StatType::MaxHP, chHp },
		{ StatType::MaxMP, chMp },
		{ StatType::Attack, chAttack },
		{ StatType::MagicPower, chmgPower },
		{ StatType::Defense, chDef },
		{ StatType::Speed, chSpeed },
		{ StatType::Penetration, chPen },
		{ StatType::Resistance, chRes },
		{ StatType::Critical, chCrit },
		{ StatType::Avoidance, chAvd }
	};
}

// デストラクタの実装
Character::~Character()
{
}

// ステータスゲッター関数の実装
// 素テータス+バフデバフ
int Character::GetStat(StatType type) const
{
	//マップにないステータスが来たら0を返す
	if (stats.count(type) == 0)
	{
		return 0;
	}
	//まずは要求されたステータスの元の数値をbaseValueに入れる
	int baseValue = stats.at(type);

	//バフデバフの集計
	int totalBuff = 0;
	for (const StatusEffect& buff : activeBuffs)
	{
		if (buff.type == type)
		{//要求されたtypeと一致するバフを加算
			totalBuff += buff.amount;
		}
	}

	//上限下限の丸め処理
	int maxBuffLimit = baseValue;//バフで増やせる上限は元の数値まで
	int minBuffLimit = -(baseValue / 2);//デバフで減らせる下限は元の半分まで

	if (totalBuff > maxBuffLimit)
	{
		totalBuff = maxBuffLimit;
	}
	if (totalBuff < minBuffLimit)
	{
		totalBuff = minBuffLimit;
	}
	return (std::max)(1, baseValue + totalBuff);
}
int Character::GetHP() const
{
	return hp;
}

int Character::GetMaxHP() const
{
	return stats.at(StatType::MaxHP);
}

int Character::GetMP() const
{
	return mp;
}

int Character::GetMaxMP() const
{
	return stats.at(StatType::MaxMP);
}


const std::string Character::GetName() const
{
	return name;
}

std::vector<MagicSpell> Character::GetSpells() const
{//魔法選択時に習得魔法を表示するためのゲッター関数
	return magicSpells;
}

void Character::StartDefending()
{
	IsDefend = true;
}

void Character::StopDefending()
{
	IsDefend = false;
}

//ダメージを受ける側が、ダメージの数字を受け取る
int Character::TakeDamage(int damageValue)
{
	//防御のバフデバフを追加したため動的に防御力を取得
	int actualDamage = damageValue - GetStat(StatType::Defense);
	if (IsDefend)
	{//防御中なら半減
		actualDamage /= 2;
	}
	if (1 > actualDamage)
	{//ダメージが1未満なら1固定
		actualDamage = 1;
	}

	hp -= actualDamage;

	if (hp < 0)
	{
		hp = 0;
	}
	return actualDamage;
}

void Character::LearnSpell(MagicSpell newSpell)
{
	magicSpells.push_back(newSpell);
}

int Character::Attack(Character& target)
{
	int attackPower = GetStat(StatType::Attack);
	return target.TakeDamage(attackPower);
}

int Character::CastMagic(Character& target, MagicSpell spell, bool isConsumeMP)
{
	//MP消費するかチェック
	if (isConsumeMP == true)
	{
		//1.MPチェック
		if (mp < spell.mpCost)
		{
			return -1;
		}

		//2.MP消費
		mp -= spell.mpCost;
	}
	//3.威力の計算
	StatType type = spell.targetStat;//バフのタイプを取得しておく
	int calclatedPower = stats.at(StatType::MagicPower) + spell.basePower;
	int actualAmount = 0;//実際のリターンする数値
	switch (spell.type)
	{
		case SpellType::Attack:
		{
			actualAmount = target.TakeDamage(calclatedPower);
			break;
		}

		case SpellType::Heal:
		{
			actualAmount = (target.HealHPMP(calclatedPower, 0).first);
			break;
		}

		case SpellType::Buff:
		{
			//バフをかける前の実際の数値をメモ
			int beforeStat = target.GetStat(type);

			//バフ配列にバフを入れる
			target.ApplyBuff(type, calclatedPower, spell.buffLastTurn);

			//バフをかけた後の実際の数値を聞く
			int afterStat = target.GetStat(type);

			//実際に変動した数値を返す
			actualAmount = afterStat - beforeStat;
			break;
		}

		case SpellType::Debuff:
		{
			target.ApplyBuff(type, -(calclatedPower), spell.buffLastTurn);
			actualAmount = calclatedPower;
			break;
		}
	}
	return actualAmount;
}

std::pair<int, int> Character::HealHPMP(int healHPAmount, int healMPAmount)
{//回復される側が回復量を受け取る
	int actualHealHPAmount = healHPAmount;
	int actualHealMPAmount = healMPAmount;

	if (hp + healHPAmount >= stats.at(StatType::MaxHP))
	{
		actualHealHPAmount = stats.at(StatType::MaxHP) - hp;
	}
	hp += actualHealHPAmount;

	if (mp + healMPAmount >= stats.at(StatType::MaxMP))
	{
		actualHealMPAmount = stats.at(StatType::MaxMP) - mp;
	}
	mp += actualHealMPAmount;
	return { actualHealHPAmount, actualHealMPAmount };
}

void Character::ApplyBuff(StatType type, int amount, int turn)
{
	activeBuffs.push_back({ type,amount,turn });//バフやデバフが来たら配列に追加するだけ
}

void Character::UpdateBuffs()
{
	//イテレータは範囲for文のもとになったやつ、参照だけでなく配列に関する操作は何でも出来る感じ
	//リストの中身を順番に見ていく
	for (auto it = activeBuffs.begin(); it != activeBuffs.end();)
	{
		it->remainingTurns--;
		if (it->remainingTurns <= 0)
		{
			//ターンが0以下ならリストから削除
			it = activeBuffs.erase(it);
		}
		else
		{
			//まだ続くなら次のバフ確認へ
			++it;
		}
	}
}

void Character::ClearBuffs()
{
	activeBuffs.clear();
}

// 初期化用のHPフル回復
void Character::Revive()
{
	hp = stats.at(StatType::MaxHP);
	mp = stats.at(StatType::MaxMP);
}
// 死亡判定
bool Character::IsDead() const
{
	return hp <= 0;
}

void Character::IncreaseStat(StatType type, int amount)
{
	stats[type] += amount;

	if (type == StatType::MaxHP) hp += amount;
	if (type == StatType::MaxMP) mp += amount;
}

void Character::SetBaseStat(StatType type, int value)
{
	stats[type] = value;
}

void Character::BackUpStatsForBattle()
{
	backupStats = stats;
}

void Character::RestoreStatsAfterBattle()
{
	stats = backupStats;

	// 元に戻った最大HP/MPを現在のHP/MPが超えていたら切り捨てる
	if (hp > stats[StatType::MaxHP]) hp = stats[StatType::MaxHP];
	if (mp > stats[StatType::MaxMP]) mp = stats[StatType::MaxMP];
}
void Character::ClampHPMP()
{
	if (hp > GetMaxHP()) hp = GetMaxHP();
	if (mp > GetMaxMP()) mp = GetMaxMP();
}

void Character::AddItem(std::string newItemName, int amount)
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

ItemUseResult Character::GetResultUseItem(const ItemData& item, std::vector<Character*>& targetList)
{
	ItemUseResult result;
	int itemIndex = -1;
	const auto& items = GetPersonalItems();
	for (int i = 0; i < items.size(); i++)
	{
		if (items[i].name == item.name)
		{
			itemIndex = i;
			break;
		}
	}
	if (itemIndex == -1)
	{
		 result.effectText = { "そのアイテムを持っていません！" };
	}
	else
	{
		result = UseItem(targetList, GetPersonalItems(), itemIndex);
	}
	return result;
}