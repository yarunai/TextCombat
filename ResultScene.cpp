#include "ResultScene.h"
#include <DxLib.h>

ResultScene::ResultScene(GameData* pGameData)
{
	gameData = pGameData;
	//変数の初期化
	lastKeyInput = 0;
	isFinished = false;
	//クリアかどうかの変数も初期化
	currentResult = ResultType::None;
}

ResultScene::~ResultScene(){}

void ResultScene::Initialize()
{
	//ここに来るたびにフラグリセット
	isFinished = false;
	//前のシーンのキー入力状態をリセット時に引き継ぐ
	//こうすることでエンターが押されたままでも「押しっぱなし」として無視される
	lastKeyInput = CheckHitKeyAll();
}

void ResultScene::Update()
{
	if (CheckHitKey(KEY_INPUT_RETURN) && !lastKeyInput)
	{
		isFinished = true;
		for (Player& player : gameData->party)
		{
			player.Revive();
		}
	}

	lastKeyInput = CheckHitKeyAll();
}

void ResultScene::Draw()
{
	if (currentResult == ResultType::Cleared)
	{
		DrawString(100, 100, "[ゲームクリア]enter to title", GetColor(255, 255, 255));

	}
	else if (currentResult == ResultType::GameOver)
	{
		DrawString(100, 100, "[ゲームオーバー]enter to title", GetColor(255, 255, 255));
	}
}

void ResultScene::Finalize() {}
