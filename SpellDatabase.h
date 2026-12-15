#pragma once
#include <string>
#include "Character.h"

namespace SpellDatabase
{
	MagicSpell Get(const std::string& spellName);
	void Reload();
}