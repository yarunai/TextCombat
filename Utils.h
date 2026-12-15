#pragma once
#include <string>
#include "Character.h"

// 文字列を壊れず扱うため、std::stringとstd::wstring間の変換関数
std::wstring SJISToWideChar(const std::string& str);
std::string WideCharToSJIS(const std::wstring& wstr);

//ステータスの日本語名に変換するための翻訳関数
std::string TranslateStatType(StatType type);