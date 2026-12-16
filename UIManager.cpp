#include "UIManager.h"
#include "Utils.h"

UIText::UIText(bool chIsActive)
{
	//枠だけ書いておきたい時もあるかもしれない
	isActive = chIsActive;
};
UIText::~UIText() {};

void UIText::Initialize()
{
	messageQueue.clear();
	visibleLength = 0;
	currentIndex = 0;
}

void UIText::Update()
{
	//空もしくは全部読み終わったなら
	if (messageQueue.empty() || currentIndex >= messageQueue.size())
	{
		return;
	}
	//パラパラ文字送り
	//その時の文章のみを見るべきだから、for文で全配列の要素を見る必要なし
	if (visibleLength < messageQueue[currentIndex].length())
	{
		visibleLength++;
	}
}

std::string UIText::GetCurrentDrawText()
{
	return WideCharToSJIS(GetCurrentText());
}

std::string UIText::GetFullDrawText()
{
	if (messageQueue.empty() || currentIndex >= messageQueue.size())
	{
		return "";
	}
	return WideCharToSJIS(messageQueue[currentIndex]);
}

void UIText::AddMessage(std::string text)
{
	if (!text.ends_with(" ▼"))
	{
		text += " ▼";
	}
	messageQueue.push_back(SJISToWideChar(text));
	isActive = true;
}

void UIText::AddMessages(std::vector<std::string> texts)
{
	for (int i = 0;i < texts.size();i++)
	{
		if (!texts[i].ends_with(" ▼"))
		{
			texts[i] += " ▼";
		}
		messageQueue.push_back(SJISToWideChar(texts[i]));
	}
	isActive = true;
}

bool UIText::Next()
{
	//空もしくは読み終わったならtrue返す
	if (messageQueue.empty() || currentIndex >= messageQueue.size())
	{
		return true;
	}

	//もし文字送り途中にエンターが押されたなら
	if (visibleLength < messageQueue[currentIndex].length())
	{
		visibleLength = messageQueue[currentIndex].length();
		return false;
	}
	else
	{//その行を全部読んだ後にエンターが押されたなら
		currentIndex++;
		visibleLength = 0;
		if (currentIndex >= messageQueue.size())
		{
			Clear();
			return true;
		}
		return false;
	}

}

std::wstring UIText::GetCurrentText()
{
	if (messageQueue.empty() || currentIndex >= messageQueue.size())
	{
		return L"";
	}
	return messageQueue[currentIndex].substr(0, visibleLength);
}

void UIText::Clear()
{
	messageQueue.clear();
	isActive = false;
	currentIndex = 0;
	visibleLength = 0;
}