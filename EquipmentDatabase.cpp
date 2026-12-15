#include "EquipmentDatabase.h"
#include "CsvLoader.h"
#include <map>
#include "FilePath.h"

namespace
{
	enum CsvCol
	{
		name,
		type,
		atk,
		def,
		spd,
		mgp,
		crit,
		pen,
		avd,
		res,
		Count
	};

	static std::map<std::string, Equipment> s_equipDb;
	static bool s_isLoaded = false;
	
	EquipType ParseEquipType(const std::string& s)
	{
		if (s == "Weapon") return EquipType::Weapon;
		if (s == "Armor")  return EquipType::Armor;
		return EquipType::None;
	}

	void LoadFromCsv(std::map<std::string, Equipment>& targetDb, const std::string& filePath)
	{
		//Ä“Ç‚İ‚İ‚É‚àg‚¦‚é‚æ‚¤‚É«‘‚Í‹ó‚É
		targetDb.clear();

		auto rows = LoadCsv(filePath);
		for (size_t i = 0; i < rows.size(); ++i)
		{
			const auto& row = rows[i];
			if (row.size() < static_cast<size_t>(CsvCol::Count)) continue;
			auto Col = [&](CsvCol c) { return row[static_cast<size_t>(c)]; };
			Equipment ep
			{
				.name = Col(CsvCol::name),
				.type = ParseEquipType(Col(CsvCol::type)),
				.raiseAttack = std::stoi(Col(CsvCol::atk)),
				.raiseDefense = std::stoi(Col(CsvCol::def)),
				.raiseSpeed = std::stoi(Col(CsvCol::spd)),
				.raiseMagicPower = std::stoi(Col(CsvCol::mgp)),
				.raiseCritical = std::stoi(Col(CsvCol::crit)),
				.raisePenetration = std::stoi(Col(CsvCol::pen)),
				.raiseAvoidance = std::stoi(Col(CsvCol::avd)),
				.raiseResistance = std::stoi(Col(CsvCol::res))
			};
			targetDb[ep.name] = ep;
		}
	}
}

namespace EquipDatabase
{
	Equipment Get(EquipType expectedType, const std::string& equipName)
	{
		if (!s_isLoaded)
		{
			Reload();
		}
		//«‘“à‚É‘¶İ‚µ‚È‚¢‚È‚ç
		if (s_equipDb.count(equipName) == 0)
		{
			return Equipment { "‚È‚µ", };
		}
		auto equip = s_equipDb.at(equipName);
		if (equip.type == expectedType) return equip;
		return Equipment { "‘•”õ‚Ìí•Ê‚ªˆá‚¢‚Ü‚·" };
	}
	void Reload()
	{
		std::map<std::string, Equipment> newDb;
		LoadFromCsv(newDb, FilePath::CSV_Equipments);

		if (!newDb.empty())
		{
			s_equipDb = std::move(newDb);
			s_isLoaded = true;
		}
	}
}