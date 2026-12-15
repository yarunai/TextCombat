#include "Utils.h"
#include <windows.h> // 文字コード変換関数を使うために必要

std::wstring SJISToWideChar(const std::string& str)
{
	if (str.empty()) return {};
	int size_needed = MultiByteToWideChar(932, 0, str.c_str(), -1, nullptr, 0);
	std::wstring wstr(size_needed, 0);
	MultiByteToWideChar(932, 0, str.c_str(), -1, &wstr[0], size_needed);
	wstr.pop_back();	// 終端 null を除去
	return wstr;
}

std::string WideCharToSJIS(const std::wstring& wstr)
{
	if (wstr.empty()) return {};
	int size = WideCharToMultiByte(932, 0, wstr.c_str(), -1, nullptr, 0, nullptr, nullptr);
	std::string result(size > 0 ? size - 1 : 0, 0);
	if (size > 1)
	{
		WideCharToMultiByte(932, 0, wstr.c_str(), -1, &result[0], size, nullptr, nullptr);
	}
	return result;
}