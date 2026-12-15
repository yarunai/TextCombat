#pragma once
#include "Equips.h"
#include <string>
#include<map>
#include "CsvLoader.h"

namespace EquipDatabase
{
	Equipment Get(EquipType expectedType, const std::string& equipName);
	void Reload();
}

