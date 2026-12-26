#include "CsvLoader.h"
#include "AIProfileDatabase.h"
#include <map>
#include "FilePath.h"

namespace
{
	enum CsvCol
	{
		name,
		atkWeight,
		magicWeight,
		defendWeight,
		Count
	};

	static std::map<std::string, AIProfile> s_aiProfileDb;
	static bool s_isLoaded = false;

	void LoadFromCsv(std::map<std::string, AIProfile>& targetDb, const std::string& filePath)
	{
		//çƒì«Ç›çûÇ›éûÇ…Ç‡égÇ¶ÇÈÇÊÇ§Ç…é´èëÇÕãÛÇ…
		targetDb.clear();

		auto rows = LoadCsv(filePath);
		for (size_t i = 0; i < rows.size(); ++i)
		{
			const auto& row = rows[i];
			if (row.size() < static_cast<size_t>(CsvCol::Count)) continue;
			auto Col = [&](CsvCol c) { return row[static_cast<size_t>(c)]; };
			AIProfile aiProfile
			{
				.name = Col(CsvCol::name),
				.atkWeight = std::stoi(Col(CsvCol::atkWeight)),
				.magicWeight = std::stoi(Col(CsvCol::magicWeight)),
				.defendWeight = std::stoi(Col(CsvCol::defendWeight))
			};
			targetDb[aiProfile.name] = aiProfile;
		}
	}
}

namespace AIProfileDatabase
{
	AIProfile Get(const std::string& aiProfileName)
	{
		if (!s_isLoaded)
		{
			Reload();
		}
		//é´èëì‡Ç…ë∂ç›ÇµÇ»Ç¢Ç»ÇÁ
		if (s_aiProfileDb.count(aiProfileName) == 0)
		{
			return AIProfile { .name = "Ç»Çµ" };
		}
		return s_aiProfileDb.at(aiProfileName);
	}

	void Reload()
	{
		std::map<std::string, AIProfile> newDb;
		LoadFromCsv(newDb, FilePath::CSV_AIProfiles);

		if (!newDb.empty())
		{
			s_aiProfileDb = std::move(newDb);
			s_isLoaded = true;
		}
	}
}