#include "CsvLoader.h"
#include <fstream>
#include <sstream>

//csvファイル内のデータを2次元配列に変換
std::vector<std::vector<std::string>> LoadCsv(const std::string& filePath)
{
	std::vector<std::vector<std::string>> table;
	std::ifstream file(filePath);
	if (!file.is_open())
	{
		return table;
	}

	std::string line;
	bool isHeader = true;

	while (std::getline(file, line))
	{
		if (isHeader)
		{
			isHeader = false;
			//continueはそこで処理を打ち切ってループの先頭に戻る
			continue;
		}
		if (line.empty())
		{
			continue;
		}
		//\rは一文字扱い
		if (line.back() == '\r')
		{
			line.pop_back();
		}

		std::vector<std::string> row;
		std::stringstream ss(line);
		std::string cell;
		while (std::getline(ss, cell, ','))
		{
			row.push_back(cell);
		}
		table.push_back(row);
	}
	return table;
}