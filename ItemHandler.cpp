#include "ItemHandler.h"
#include <vector>
#include <algorithm>
#include <random>

//対象をリストで貰う事で、複数でも単体にも対応
ItemUseResult ExecuteItemEffect(std::vector<Character*>& targets, const ItemData& item)
{
	ItemUseResult result;

	/*if (targets.empty())
	{
		result.isConsumed = false;
		result.effectText.push_back("しかし　効果が無い！ ▼");
		return result;
	}*/

	switch (item.type)
	{
		case ItemType::Heal:
		{
			for (Character* target : targets)
			{
				//失敗処理
				if (target->GetHP() >= target->GetMaxHP() && item.healHP > 0)
				{
					result.isConsumed = false; // ★消費しない！
					result.effectText.push_back("しかし 効果がなかった！ ▼"); // または "HPは すでに満タンだ！"
					return result; // ここで即終了して返す
				}
				//成功処理
				//HPMPを回復し実際の回復量を記録
				std::pair<int, int> healAmount = target->HealHPMP(item.healHP, item.healMP);
				result.value1 = healAmount.first;
				result.value2 = healAmount.second;
				result.isConsumed = true;
			}
			break;
		}

		case ItemType::Revive:
		{
			for (Character* target : targets)
			{
				// ★門前払いチェック②：対象が生きていたら復活できない！
				if (!target->IsDead())
				{
					result.isConsumed = false; // ★消費しない！
					result.effectText.push_back("しかし" + target->GetName() + "は 生きている！ ▼"); // または "しかし 効果がなかった！"
					return result;
				}

				// --- ここから下は復活処理 ---
				target->Revive(); // (仮) HPを1や最大HPの半分などで復活させる関数など
				result.isConsumed = true;
				result.effectText.push_back(target->GetName() + "は 生き返った！ ▼");
				break;
			}
			break;
		}

		case ItemType::StatUp:
		{
			//ランダムな上昇量を計算してステータス増加
			int statUpAmount = item.StatUpMin + GetRand(item.StatUpMax - item.StatUpMin);
			for (Character* target : targets)
			{
				if (target->GetStat(item.targetStat) >= 999)
				{//ステータスアップ失敗
					result.isConsumed = false;
					result.effectText.push_back(target->GetName() + "のステータスは これ以上上がらない！ ▼");
					return result;
				}

				target->IncreaseStat(item.targetStat, statUpAmount);
				result.value1 = statUpAmount;
				result.isConsumed = true;
				//メッセージも作っておけば複数シーン間で使いまわせる
				result.effectText.push_back(StatTypeToString(item.targetStat) + "が" + std::to_string(statUpAmount) + "上がった！ ▼");
				break;
			}
			break;
		}

		case ItemType::RuleHacking:
		{
			switch (item.hackType)
			{
				case RuleHackType::TotalChaosShuffle:
				{
					//戦闘外で使われた場合は失敗
					if (targets.empty())
					{
						result.isConsumed = false;
						result.effectText.push_back("このアイテムは　戦闘中でしか　使えない！ ▼");
						return result;
					}
					//リストにいる敵味方全員に対してシャッフルを繰り返す
					for (Character* combatant : targets)
					{
						std::vector<StatType> targetStats = GetAllBattleStats();
						//数値を抜き出す
						std::vector<int> currentValues;
						for (StatType type : targetStats)
						{
							currentValues.push_back(combatant->GetStat(type));
						}

						//混ぜる
						//メルセンヌツイスタ
						std::random_device rd;
						std::mt19937 g(rd());
						std::shuffle(currentValues.begin(), currentValues.end(), g);

						//入れる
						for (size_t i = 0;i < targetStats.size();i++)
						{
							combatant->SetBaseStat(targetStats[i], currentValues[i]);
						}

						//HPMPのはみ出し補正
						combatant->ClampHPMP();
					}
					result.effectText.push_back("戦場の全員のステータスが入れ替わった！ ▼");
					break;
				}

				result.isRuleHacked = true;
				result.isConsumed = true;
				break;
			}
		}
	}
	return result;
}

ItemUseResult UseItem(std::vector<Character*>& targets, std::vector<InventoryItem>& items, int itemIndex)
{
	ItemData currentItem = ItemDatabase::Get(items[itemIndex].name);

	// 1. 効果を実行
	ItemUseResult result = ExecuteItemEffect(targets, currentItem);

	// 2. 効果があったなら個数を減らして erase もやっておく！
	if (result.isConsumed)
	{
		items[itemIndex].quantity--;
		if (items[itemIndex].quantity <= 0)
		{
			items.erase(items.begin() + itemIndex);
		}
	}
	return result; // 領収書を戦闘画面へ返す！
}