#pragma once
#include <string>
#include "Character.h"

namespace SpellDatabase
{
	void Reload();

	MagicSpell Get(const std::string& spellName);
}


inline std::string StatTypeToString(const MagicSpell& s)
{
	auto ss = s.targetStat;
	switch (ss)
	{
		case StatType::MaxHP:       return "Å‘åHP";
		case StatType::MaxMP:       return "Å‘åMP";
		case StatType::Attack:      return "‚±‚¤‚°‚«—Í";
		case StatType::Defense:     return "‚Ú‚¤‚¬‚å—Í";
		case StatType::Speed:       return "‚·‚Î‚â‚³";
		case StatType::MagicPower:  return "‚Ü‚è‚å‚­";
		case StatType::Critical:    return "‚©‚¢‚µ‚ñ—¦";
		case StatType::Avoidance:   return "‚©‚¢‚Ğ—¦";
		case StatType::Penetration: return "‚©‚ñ‚Â‚¤";
		case StatType::Resistance:  return "‚Ä‚¢‚±‚¤";
		default:                    return ""; // © ‚Ç‚ê‚É‚à“–‚Ä‚Í‚Ü‚ç‚È‚¢‚Ì•ÛŒ¯I
	}
}