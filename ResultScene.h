#pragma once
#include "Scene.h"
#include "GameData.h"

enum class ResultType {
	None,
	Cleared,
	GameOver,
	Escaped
};

class ResultScene :public Scene {
private:
	GameData* gameData;

	//リザルトシーン専用の変数 元々boolで取ってたが違和感ある故構造体作成
	ResultType currentResult;//clearかgameoverかの分岐をboolで取ってみる
	int lastKeyInput;

	//シーンが終了したかをmainに伝えるフラグ
	bool isFinished;

public:
	ResultScene(GameData* pGameData);
	~ResultScene() override;

	void Initialize() override;
	void Update() override;
	void Draw() override;
	void Finalize() override;

	//mainが次の処理にいっていいかのフラグを取得する
	bool GetIsFinished() const {
		return isFinished;
	}

	void SetResult(ResultType clearFlag) {
		currentResult = clearFlag;
	}
	
	
};