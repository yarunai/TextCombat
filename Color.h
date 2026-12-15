#pragma once
#include <DxLib.h>

namespace Colors
{
    inline unsigned int White = 0;
    inline unsigned int Black = 0;
    inline unsigned int Red = 0;
    inline unsigned int Green = 0;
    inline unsigned int Blue = 0;
    inline unsigned int Yellow = 0;
    inline unsigned int Gray = 0;
    // UI用の枠線や選択中カラーなど用途名で付けておくとさらに便利
    inline unsigned int TextNormal = 0;
    inline unsigned int TextSelected = 0;

    inline void Initialize()
    {
        White = GetColor(255, 255, 255);
        Black = GetColor(0, 0, 0);
        Red = GetColor(255, 0, 0);
        Green = GetColor(0, 255, 0);
        Blue = GetColor(0, 0, 255);
        Yellow = GetColor(255, 255, 0);
        Gray = GetColor(150, 150, 150);

        TextNormal = White;
        TextSelected = Yellow;
    }
}