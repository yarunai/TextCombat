#pragma once
#include "Scene.h"
#include "GameData.h"
class TitleScene : public Scene {//Sceneを継承
private:
	GameData* gameData;
	//タイトルシーン専用の変数
	int cursorIndex;//0,スタートなどの選択状態
	int lastKeyInput;

	//シーンが終了したかどうかをmainへ伝えるフラグ
	bool isFinished;

public:
	TitleScene(GameData* pGameData);
	~TitleScene() override;

	void Initialize() override;
	void Update() override;
	void Draw() override;
	void Finalize() override;

	//mainが次のシーンのいっていいか確認するための関数
	bool GetIsFinished() const{
		return isFinished;
	};
	//ゲッター関数とか処理が超短いから.hの中に書いていい
};
