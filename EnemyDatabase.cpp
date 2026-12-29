#include "EnemyDatabase.h"
#include "CsvLoader.h"
#include <map>
#include <sstream>
#include "FilePath.h"
#include "SpellDatabase.h"
#include "AIProfileDatabase.h"

namespace
{
	enum CsvCol
	{
		name,
		dropGold,
		dropExp,
		hp,
		mp,
		atk,
		mgpw,
		def,
		spd,
		pen,
		res,
		crit,
		avd,
		spells,
		aiType,
		aiProfile,
		Count
	};

	static std::map<std::string, Enemy> s_enemyDb;
	static bool s_isLoaded = false;

	AIType ParseAIType(const std::string& s)
	{
		if (s == "Random") return AIType::Random;
		if (s == "RuleBased") return AIType::RuleBased;
		if (s == "Boss") return AIType::Boss;
		return AIType::None;
	}

	void LoadFromCsv(std::map<std::string, Enemy>& targetDb, const std::string& filePath)
	{
		//çƒì«Ç›çûÇ›éûÇ…Ç‡égÇ¶ÇÈÇÊÇ§Ç…é´èëÇÕãÛÇ…
		targetDb.clear();

		auto rows = LoadCsv(filePath);
		for (size_t i = 0; i < rows.size(); ++i)
		{
			const auto& row = rows[i];
			if (row.size() < static_cast<size_t>(CsvCol::Count)) continue;
			auto Col = [&](CsvCol c) { return row[static_cast<size_t>(c)]; };
			// LoadFromCsv ÇÃÉãÅ[Évì‡
			Enemy enemy
			{
				Col(CsvCol::name),
				std::stoi(Col(CsvCol::dropGold)),
				std::stoi(Col(CsvCol::dropExp)),
				std::stoi(Col(CsvCol::hp)),
				std::stoi(Col(CsvCol::mp)),
				std::stoi(Col(CsvCol::atk)),
				std::stoi(Col(CsvCol::mgpw)),
				std::stoi(Col(CsvCol::def)),
				std::stoi(Col(CsvCol::spd)),
				std::stoi(Col(CsvCol::pen)),
				std::stoi(Col(CsvCol::res)),
				std::stoi(Col(CsvCol::crit)),
				std::stoi(Col(CsvCol::avd)),
				ParseAIType(Col(CsvCol::aiType)),
				Col(CsvCol::aiProfile)
			};

			std::stringstream ss(Col(CsvCol::spells));
			std::string spellName;
			while(std::getline(ss, spellName, ';'))
			{
				if (!spellName.empty())
				{
					enemy.LearnSpell(SpellDatabase::Get(spellName));
				}
			}
			targetDb.insert({ enemy.name, enemy });
		}
	}
}

namespace EnemyDatabase
{
	Enemy Get(const std::string& enemyName)
	{
		if (!s_isLoaded)
		{
			Reload();
		}
		//é´èëì‡Ç…ë∂ç›ÇµÇ»Ç¢Ç»ÇÁ
		if (s_enemyDb.count(enemyName) == 0)
		{
			return Enemy { "ë∂ç›ÇµÇ»Ç¢ìG", 0, 0, 0, 0, 0, 0, 0, 0 };
		}
		return s_enemyDb.at(enemyName);
	}

	void Reload()
	{
		std::map<std::string, Enemy> newDb;
		LoadFromCsv(newDb, FilePath::CSV_Enemies);

		if (!newDb.empty())
		{
			s_enemyDb = std::move(newDb);
			s_isLoaded = true;
		}
	}
}