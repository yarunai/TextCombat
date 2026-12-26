#pragma once
#include <string>

struct AIProfile
{
	std::string name;
	int atkWeight = 0;
	int magicWeight = 0;
	int defendWeight = 0;
};

namespace AIProfileDatabase
{
	AIProfile Get(const std::string& profileName);

	void Reload();
}