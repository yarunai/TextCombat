#include <DxLib.h>
#include <string> // 文字列を扱うために必要
#include <vector>
#include <algorithm>

#include "GameData.h"
#include "Character.h"
#include "Player.h"
#include "Enemy.h"
#include "Utils.h"
#include "GameDefines.h"
#include "TItleScene.h"
#include "FieldScene.h"
#include "BattleScene.h"
#include "SpellDatabase.h"
#include "Color.h"
#include "EquipmentDatabase.h"
#include "PlayerLevelDatabase.h"
#include "AIProfileDatabase.h"

//main.cppの仕事はシーン切り替え（タイトル⇔フィールド⇔戦闘⇔結果）
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
	//mainでも使う変数を宣言
	int windowWidth = 960;
	int windowHeight = 640;
	int lastKeyInput = 0;

	// 1. ウインドウモードで起動するように設定（デフォルトはフルスクリーン）
	// ---- 画面の初期設定 ----

	ChangeWindowMode(TRUE);             // ウィンドウモードで起動
	SetGraphMode(windowWidth, windowHeight, 32);         // 画面サイズを設定
	ChangeWindowMode(TRUE);

	// 2. DxLibの初期化処理（失敗したら即終了）
	if (DxLib_Init() == -1)
	{
		return -1;
	}
	Colors::Initialize();

	// 3. 描画先を「裏画面」に設定（画面のチラつきを防ぐダブルバッファリング）
	SetDrawScreen(DX_SCREEN_BACK);

	//ゲーム全体で唯一となる実体を作る
	GameData* sharedGameData = new GameData();
	sharedGameData->currentMap.map = MapType::Town;

	sharedGameData->party.push_back(Player("勇者", 100, 30, 150, 10, 15, 12, 5, 5, 5, 5));
	sharedGameData->party.push_back(Player("魔法使い", 50, 40, 5, 20, 2, 8, 5, 3, 3, 3));
	sharedGameData->party.push_back(Player("僧侶", 40, 60, 7, 4, 30, 6, 3, 5, 3, 5));
	sharedGameData->party.push_back(Player("マッチョ", 150, 0, 30, 30, 0, 10, 3, 10, 10, 0));

	//メンバに魔法を覚えさせる
	sharedGameData->party[0].LearnSpell(SpellDatabase::Get("ヒール"));
	sharedGameData->party[0].LearnSpell(SpellDatabase::Get("フラッマ"));
	//sharedGameData->party[1].LearnSpell(SpellDatabase::Get("ファイア"));
	//sharedGameData->party[1].LearnSpell(SpellDatabase::Get("フラッマ"));
	//sharedGameData->party[1].LearnSpell(SpellDatabase::Get("レフェクティオ"));

	//タイトルシーンの生成と初期化
	TitleScene* titleScene = new TitleScene(sharedGameData);
	titleScene->Initialize();

	//フィールドシーンの生成と初期化
	FieldScene* fieldScene = new FieldScene(sharedGameData);
	fieldScene->Initialize();

	//戦闘シーンの生成と初期化
	BattleScene* battleScene = new BattleScene(sharedGameData);
	battleScene->Initialize();

	//リザルトシーンの生成と初期化
	ResultScene* resultScene = new ResultScene(sharedGameData);
	resultScene->Initialize();

	//現在のゲームステートを設定
	GameState currentGameState = GameState::MainMenu;

	//-----------デバッグ用宣言----------------
	sharedGameData->ownedWeapons.push_back("どうのつるぎ");
	sharedGameData->ownedWeapons.push_back("ひのきのぼう");
	sharedGameData->ownedWeapons.push_back("僕の考えた最強の武器");
	sharedGameData->ownedWeapons.push_back("デバッグ用最強武器");
	sharedGameData->ownedWeapons.push_back("デバッグ用最強武器");
	sharedGameData->ownedWeapons.push_back("デバッグ用最強武器");
	sharedGameData->ownedWeapons.push_back("デバッグ用最強武器");
	sharedGameData->ownedWeapons.push_back("a");
	sharedGameData->ownedWeapons.push_back("b");


	sharedGameData->ownedArmors.push_back("きのよろい");
	sharedGameData->ownedArmors.push_back("かわのたて");
	sharedGameData->ownedArmors.push_back("僕の考えた最強の防具");
	//sharedGameData->ownedItems.push_back({ "",000 });
	//アイテム12種類
	sharedGameData->party[0].AddItem("やくそう", 3);
	sharedGameData->party[0].AddItem("混沌のサイコロ", 3);
	sharedGameData->party[0].AddItem("ちからの種",4);
	sharedGameData->party[0].AddItem("まもりの種",4);
	sharedGameData->party[0].AddItem("すばやさの種",4);
	bool oldKeyF5 = false;

	// --- ここからメインループ ---
	while (ProcessMessage() == 0 && CheckHitKey(KEY_INPUT_ESCAPE) == 0)
	{
#ifdef _DEBUG
		bool currentKeyF5 = CheckHitKey(KEY_INPUT_F5);
		if (currentKeyF5 && !oldKeyF5)
		{
			ItemDatabase::Reload();
			EquipDatabase::Reload();
			PlayerLevelDatabase::Reload();
			SpellDatabase::Reload();
			AIProfileDatabase::Reload();
			OutputDebugStringA("CSVデータをリロードしました！\n");
		}
		oldKeyF5 = currentKeyF5;
#endif // _DEBUG

		// 画面全体を黒でクリア
		ClearDrawScreen();

		//ゲーム全体のステートswitch
		switch (currentGameState)
		{
			case GameState::MainMenu:
				titleScene->Update();
				titleScene->Draw();

				//mainではこのシーンが終わったかどうかだけ確認
				if (titleScene->GetIsFinished())
				{
					fieldScene->Initialize();
					currentGameState = GameState::FieldMap;
				}
				break;

			case GameState::FieldMap:
				fieldScene->Update();
				fieldScene->Draw();

				if (fieldScene->GetIsBattleTriggered())
				{
					battleScene->Initialize();
					currentGameState = GameState::Battle;
				}
				break;

			case GameState::Battle:
				battleScene->Update();//裏の計算は任せる
				battleScene->Draw();  //裏の描画も任せる

				//戦闘シーンが終わったという合図を出したら
				if (battleScene->GetIsFinished())
				{
					//戦闘シーンから結果を受け取る
					ResultType result = battleScene->GetResultType();
					//ボスでも雑魚でも負けた時の処理
					if (result == ResultType::GameOver)
					{
						//その結果をリザルトシーンにセット
						resultScene->SetResult(result);
						resultScene->Initialize();
						currentGameState = GameState::Result;

					}
					//もし勝ったなら
					else if (result == ResultType::Cleared)
					{
						if (battleScene->GetIsCurrentBattleBoss())
						{//ボス戦に勝ったら
							//その結果をリザルトシーンにセット
							resultScene->SetResult(result);
							//リザルトシーンを初期化してあげる
							resultScene->Initialize();
							//画面を切り替える
							currentGameState = GameState::Result;
						}
						else
						{//雑魚戦なら
							fieldScene->SetIsBattleTriggered(false);
							currentGameState = GameState::FieldMap;
						}
					}
					//もし逃げ出せたなら
					else if (result == ResultType::Escaped)
					{
						fieldScene->SetIsBattleTriggered(false);
						currentGameState = GameState::FieldMap;
					}
				}
				break;

			case GameState::Result:
				resultScene->Update();
				resultScene->Draw();
				if (resultScene->GetIsFinished())
				{
					//タイトルシーンを初期化してあげる
					titleScene->Initialize();
					//回復処理はresultScene内で済ませている
					currentGameState = GameState::MainMenu;
				}
				break;
		}

		lastKeyInput = CheckHitKeyAll();

		// 裏画面の内容を実際のディスプレイに反映
		ScreenFlip();
	}

	delete sharedGameData;
	delete titleScene;
	delete fieldScene;
	delete battleScene;
	delete resultScene;
	// 4. DxLibの終了処理（これがないとメモリリーク等の原因に）
	DxLib_End();

	return 0;
}
