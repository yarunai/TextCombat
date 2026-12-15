#include "TItleScene.h"
#include <DxLib.h>

TitleScene::TitleScene(GameData* pGameData)
{
	gameData = pGameData;
	cursorIndex = 0;
	lastKeyInput = 0;
	isFinished = false;
}
TitleScene::~TitleScene()
{
}

void TitleScene::Initialize()
{
	//タイトルに戻るたびにフラグリセット
	isFinished = false;
	//前のシーンのキー入力状態をリセット時に引き継ぐ
	//こうすることでエンターが押されたままでも「押しっぱなし」として無視される
	for (Player& player : gameData->party)
	{
		player.ResetExp();
		player.ResetLv();
	}

	lastKeyInput = CheckHitKeyAll();
}

void TitleScene::Update()
{
	//エンターが押されたらフラグを立てる
	if (CheckHitKey(KEY_INPUT_RETURN) && !lastKeyInput)
	{
		isFinished = true;
	}

	lastKeyInput = CheckHitKeyAll();
}

void TitleScene::Draw()
{
	//メインメニューの処理
	//一旦テスト用
	DrawString(100, 100, "[メインメニュー] ENTERキーでスタート", GetColor(255, 255, 255));
}

void TitleScene::Finalize()
{
}
