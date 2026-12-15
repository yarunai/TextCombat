#include "ItemDatabase.h"
#include "CsvLoader.h"
#include <map>
#include "FilePath.h"

namespace
{
	enum CsvCol
	{
		name,
		description,
		type,
		range,
		healHP,
		healMP,
		shopPrice,
		sellPrice,
		targetStat,
		StatUpMin,
		StatUpMax,
		hackType,
		hackDuration,
		Count
	};

	static std::map<std::string, ItemData> s_itemDb;
	static bool s_isLoaded = false;

	ItemType ParseItemType(const std::string& s)
	{
		if (s == "Heal")   return ItemType::Heal;
		if (s == "Revive") return ItemType::Revive;
		if (s == "StatUp") return ItemType::StatUp;
		if (s == "RuleHacking") return ItemType::RuleHacking;
		return ItemType::None;
	}

	ItemRange ParseItemRange(const std::string& s)
	{
		if (s == "Single") return ItemRange::Single;
		if (s == "Range")  return ItemRange::Range;
		if (s == "All")    return ItemRange::All;
		return ItemRange::None;
	}

	StatType ParseStatType(const std::string& s)
	{
		if (s == "Attack")     return StatType::Attack;
		if (s == "Defense")    return StatType::Defense;
		if (s == "Speed")      return StatType::Speed;
		if (s == "MagicPower") return StatType::MagicPower;
		if (s == "Critical")   return StatType::Critical;
		if (s == "Avoidance")  return StatType::Avoidance;
		if (s == "Resistance")   return StatType::Resistance;
		return StatType::None;
	}

	RuleHackType ParseRuleHackType(const std::string& s)
	{
		if (s == "ReverseHealDamage") return RuleHackType::ReverseHealDamage;
		if (s == "StatShuffleOnly")   return RuleHackType::StatShuffleOnly;
		if (s == "TotalChaosShuffle") return RuleHackType::TotalChaosShuffle;
		return RuleHackType::None;
	}

	void LoadFromCsv(std::map<std::string, ItemData>& targetDb, const std::string& filePath)
	{
		//再読み込み時にも使えるように辞書は空に
		targetDb.clear();

		auto rows = LoadCsv(filePath);
		for (size_t i = 0; i < rows.size(); ++i)
		{
			const auto& row = rows[i];
			if (row.size() < static_cast<size_t>(CsvCol::Count)) continue;
			auto Col = [&](CsvCol c) { return row[static_cast<size_t>(c)]; };
			ItemData item
			{
				.name = Col(CsvCol::name),
				.description = Col(CsvCol::description),
				.type = ParseItemType(Col(CsvCol::type)),
				.range = ParseItemRange(Col(CsvCol::range)),
				.healHP = std::stoi(Col(CsvCol::healHP)),
				.healMP = std::stoi(Col(CsvCol::healMP)),
				.shopPrice = std::stoi(Col(CsvCol::shopPrice)),
				.sellPrice = std::stoi(Col(CsvCol::sellPrice)),
				.targetStat = ParseStatType(Col(CsvCol::targetStat)),
				.StatUpMin = std::stoi(Col(CsvCol::StatUpMin)),
				.StatUpMax = std::stoi(Col(CsvCol::StatUpMax)),
				.hackType = ParseRuleHackType(Col(CsvCol::hackType)),
				.hackDuration = std::stoi(Col(CsvCol::hackDuration))
			};
			targetDb[item.name] = item;
		}
	}
}

namespace ItemDatabase
{
	ItemData Get(const std::string& itemName)
	{
		if (!s_isLoaded)
		{
			Reload();
		}
		//辞書内に存在しないなら
		if (s_itemDb.count(itemName) == 0)
		{
			return ItemData { "なし","データが存在しません" };
		}
		return s_itemDb.at(itemName);
	}

	void Reload()
	{
		std::map<std::string, ItemData> newDb;
		LoadFromCsv(newDb, FilePath::CSV_Items);

		if (!newDb.empty())
		{
			s_itemDb = std::move(newDb);
			s_isLoaded = true;
		}
	}
}