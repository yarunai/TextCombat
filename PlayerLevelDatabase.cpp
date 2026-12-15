#include "PlayerLevelDatabase.h"
#include "CsvLoader.h"
#include <vector>
#include "FilePath.h"

namespace
{
	enum CsvCol
	{
		Lv,
		Exp,
		Count
	};

	static std::vector<int> s_lvDb;
	static bool s_isLoaded = false;

	void LoadFromCsv(std::vector<int>& targetDb, const std::string& filePath)
	{
		//Ä“Ç‚İ‚İ‚É‚àg‚¦‚é‚æ‚¤‚É«‘‚Í‹ó‚É
		targetDb.clear();

		auto rows = LoadCsv(filePath);
		for (size_t i = 0; i < rows.size(); ++i)
		{
			const auto& row = rows[i];
			if (row.size() < static_cast<size_t>(CsvCol::Count)) continue;
			auto Col = [&](CsvCol c) { return row[static_cast<size_t>(c)]; };
			targetDb.push_back(std::stoi(Col(CsvCol::Exp)));
		}
	}
}

namespace PlayerLevelDatabase
{
	int Get(const int lv)
	{
		if (!s_isLoaded)
		{
			Reload();
		}
		//«‘“à‚É‘¶İ‚µ‚È‚¢‚È‚ç
		if (lv < 0 || lv > static_cast<int>(s_lvDb.size()))
		{
			return -1;
		}
		return s_lvDb[lv];
	}

	std::vector<int>& GetAll()
	{
		if (!s_isLoaded)
		{
			Reload();
		}
		return s_lvDb;
	}

	void Reload()
	{
		std::vector<int> newDb;
		LoadFromCsv(newDb, FilePath::CSV_Exps);

		if (!newDb.empty())
		{
			s_lvDb = std::move(newDb);
			s_isLoaded = true;
		}
	}
}