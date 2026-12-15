#pragma once
#include<vector>

namespace PlayerLevelDatabase
{
	int Get(const int lv);
	std::vector<int>& GetAll();
	void Reload();
}