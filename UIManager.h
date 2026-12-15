#pragma once

#include <vector>
#include <string>
class UIText {
private:
	std::vector<std::wstring> messageQueue;
	//現在の文字送り位置 ☆substrする関係上、length()と同等
	int visibleLength = 0;
	int currentIndex = 0;//現在の読み取り位置（配列の位置）
	bool isActive = false;
public:
	UIText(bool chIsWindowDrawed);
	~UIText();
	void Initialize();//初期化
	//毎フレーム呼び出し
	void Update();
	//visibleLengthに応じたテキストreturnする
	std::string GetCurrentDrawText();
	std::string GetFullDrawText();
	//枠を書くか書かぬか
	bool GetIsActive() { return isActive; }
	bool IsEmpty() { return messageQueue.empty(); }
	void AddMessage(std::string text);
	//テキストに文字列を追加 リストでもらう
	void AddMessages(std::vector<std::string> texts);
	//テキスト読み進め
	bool Next();
	//今枠の中に表示すべき文字を返す関数
	std::wstring GetCurrentText();
	//リストを空っぽにする
	void Clear();
};