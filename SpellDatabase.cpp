#include "SpellDatabase.h"
#include "CsvLoader.h"
#include <map>
#include "FilePath.h"

namespace
{
	enum CsvCol
	{
		name,
		mpCost,
		basePower,
		type,
		range,
		targetStat,
		buffLastTurn,
		Count
	};

	static std::map<std::string, MagicSpell> s_spellDb;
	static bool s_isLoaded = false;

	SpellType ParseSpellType(const std::string& s)
	{
		if (s == "Attack") return SpellType::Attack;
		if (s == "Heal") return SpellType::Heal;
		if (s == "Buff") return SpellType::Buff;
		if (s == "Debuff") return SpellType::Debuff;
		return SpellType::None;
	}
	TargetRange ParseTargetRange(const std::string& s)
	{
		if (s == "Single")   return TargetRange::Single;
		if (s == "All") return TargetRange::All;
		return TargetRange::None;
	}

	StatType ParseStatType(const std::string& s)
	{
		if (s == "MaxHP")      return StatType::MaxHP;
		if (s == "MaxMP")      return StatType::MaxMP;
		if (s == "Attack")     return StatType::Attack;
		if (s == "Defense")    return StatType::Defense;
		if (s == "Speed")      return StatType::Speed;
		if (s == "MagicPower") return StatType::MagicPower;
		if (s == "Critical")   return StatType::Critical;
		if (s == "Avoidance")  return StatType::Avoidance;
		if (s == "Resistance") return StatType::Resistance;
		return StatType::None;
	}

	void LoadFromCsv(std::map<std::string, MagicSpell>& targetDb, const std::string& filePath)
	{
		//çƒì«Ç›çûÇ›éûÇ…Ç‡égÇ¶ÇÈÇÊÇ§Ç…é´èëÇÕãÛÇ…
		targetDb.clear();

		auto rows = LoadCsv(filePath);
		for (size_t i = 0; i < rows.size(); ++i)
		{
			const auto& row = rows[i];
			if (row.size() < static_cast<size_t>(CsvCol::Count)) continue;
			auto Col = [&](CsvCol c) { return row[static_cast<size_t>(c)]; };
			MagicSpell ms
			{
				.name = Col(CsvCol::name),
				.mpCost = std::stoi(Col(CsvCol::mpCost)),
				.basePower = std::stoi(Col(CsvCol::basePower)),
				.type = ParseSpellType(Col(CsvCol::type)),
				.range = ParseTargetRange(Col(CsvCol::range)),
				.targetStat = ParseStatType(Col(CsvCol::targetStat)),
				.buffLastTurn = std::stoi(Col(CsvCol::buffLastTurn))
			};
			targetDb[ms.name] = ms;
		}
	}
}

namespace SpellDatabase
{
	MagicSpell Get(const std::string& spellName)
	{
		if (!s_isLoaded)
		{
			Reload();
		}
		//é´èëì‡Ç…ë∂ç›ÇµÇ»Ç¢Ç»ÇÁ
		if (s_spellDb.count(spellName) == 0)
		{
			return MagicSpell { "Ç»Çµ" };
		}
		return s_spellDb.at(spellName);
	}

	void Reload()
	{
		std::map<std::string, MagicSpell> newDb;
		LoadFromCsv(newDb, FilePath::CSV_Spells);

		if (!newDb.empty())
		{
			s_spellDb = std::move(newDb);
			s_isLoaded = true;
		}
	}
}