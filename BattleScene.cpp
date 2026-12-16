#include "BattleScene.h"
#include "SpellDatabase.h"
#include "EnemyDatabase.h"
#include "PlayerLevelDatabase.h"
#include "ItemHandler.h"
#include "EnemyActionHandler.h"
#include <DxLib.h>
#include <algorithm>
#include <iterator>
//コンストラクタ
BattleScene::BattleScene(GameData* pGameData)
{

	gameData = pGameData;
	// ヘッダーファイル(BattleScene.h)で用意した変数に、初期値を入れます
	// ※型の名前（int や bool など）は不要です！

	currentState = BattleState::Start;
	lastKeyInput = 0;
	drawY = 200;
	// flashTimer = 0; // ※flashTimerはEnemyクラス内で管理されているため、ここには不要です

	targetIndex = 0;
	activePlayerIndex = 0;
	activeEnemyIndex = 0;
	selectedMagicIndex = 0;
	selectedItemIndex = 0;
	commandCursorIndex = 0;

	isTargetingParty = false;
	selectedCommand = CommandType::Attack;
	currentTurnIndex = 0;

	Command =
	{
		{ CommandType::Attack,"攻撃" },
		{ CommandType::Magic,"魔法" },
		{ CommandType::Item,"アイテム" },
		{ CommandType::Defend,"防御" },
		{ CommandType::Escape,"逃げる" }
	};

	windowWidth = 960;
	windowHeight = 640;

	nextStateAfterMessage = BattleState::CheckAlive;

	isBattleFinished = false;
	currentResult = ResultType::None;
}

void BattleScene::Initialize()
{
	//戦闘開始時に味方全員のバフをリセット
	for (Player& player : gameData->party)
	{
		player.ClearBuffs();
		player.BackUpStatsForBattle();
	}

	//行動順リストを消して初期化しておく
	turnOrder.clear();

	enemies.clear();
	isBattleFinished = false;
	currentResult = ResultType::None;

	// Initialize() の enemyImages["スライム"] = ... の直前に追加（再戦時のリーク防止）
	for (auto& pair : enemyImages)
	{
		DeleteGraph(pair.second);
	}
	enemyImages.clear();
	// 辞書に名前と画像を登録
	enemyImages["スライム"] = LoadGraph("slime.png");
	enemyImages["ゴブリン"] = LoadGraph("goblin.png");
	enemyImages["バックベアード"] = LoadGraph("backbeard.png");
	enemyImages["大魔王"] = LoadGraph("lastBoss.png");

	std::vector<Enemy> enemyPool;
	//そのマップで出現する敵の設計図候補配列を用意する
	switch (gameData->currentMap.map)
	{
		case MapType::Overworld:
		{
			//外の世界では雑魚戦のみ
			isCurrentBattleBoss = false;

			//Overworldに出現する全種類の敵をプールに入れる
			enemyPool.push_back(EnemyDatabase::Get("スライム"));
			enemyPool.push_back(EnemyDatabase::Get("ゴブリン"));

			//出現する敵数をランダムに決定
			int spawnCount = GetRand(3) + 1;

			GenerateRandomEnemies(enemyPool, spawnCount);
			break;
		}
		case MapType::Castle:
		{
			if (gameData->isBossBattle == true)
			{
				//ボス戦かどうかをメモっておく
				isCurrentBattleBoss = true;

				enemies.push_back(EnemyDatabase::Get("大魔王"));
				gameData->isBossBattle = false;//ボス戦に入ったらフラグをfalseに
			}
			else
			{
				isCurrentBattleBoss = false;

				//Catsleに出現する全種類の敵をプールに入れる
				enemyPool.push_back(EnemyDatabase::Get("バックベアード"));
				enemyPool.push_back(EnemyDatabase::Get("スライム"));

				//出現する敵数をランダムに決定
				int spawnCount = GetRand(3) + 1;

				GenerateRandomEnemies(enemyPool, spawnCount);
				break;
			}
		}
	}
	currentState = BattleState::Start;
}

BattleScene::~BattleScene() {}//デストラクタ

void BattleScene::Update()
{
	for (Enemy& enemy : enemies)
	{//enemyのflashTimerを直接書き換えるため参照渡し
		enemy.UpdateFlashTimer();
	}

	std::string startMsg;
	//状態遷移処理
	switch (currentState)
	{
		case BattleState::Start://戦闘開始時の処理
			turnOrder.clear();    //行動順の配列を空っぽに
			currentTurnIndex = 0; //順番を最初に戻す

			startMsg = enemies[0].GetName() +
				(enemies.size() == 1 ? std::string("が現れた！") : std::string("たちが現れた！"));

			ShowMessageAndGoto(startMsg, BattleState::CheckAlive);
			break;

		case BattleState::PlayerTurn:
		{//プレイヤーのターンが回ってきたら
			gameData->party[activePlayerIndex].StopDefending();
			bool IsCommandSelected = false;//コマンドが選ばれたかどうかのフラグ

			if (CheckHitKey(KEY_INPUT_DOWN) && !lastKeyInput)
			{
				commandCursorIndex++;
				if (commandCursorIndex > Command.size() - 1)
				{
					commandCursorIndex = 0;
				}
			}
			if (CheckHitKey(KEY_INPUT_UP) && !lastKeyInput)
			{
				commandCursorIndex--;
				if (commandCursorIndex < 0)
				{
					commandCursorIndex = Command.size() - 1;
				}
			}

			if (CheckHitKey(KEY_INPUT_RETURN) && !lastKeyInput)
			{
				selectedCommand = Command[commandCursorIndex].type;
				IsCommandSelected = true;
			}

			if (IsCommandSelected)
			{
				switch (selectedCommand)
				{
					case CommandType::Defend:
					{
						//ターゲット選択を飛ばして即実行
						gameData->party[activePlayerIndex].StartDefending();
						std::string msg = gameData->party[activePlayerIndex].GetName() + "は防御の姿勢を取った!";
						AdvanceTurnWithMessage(msg);
						break;
					}

					case CommandType::Magic:
					{
						//まず魔法リスト取得して数を確認
						std::vector<MagicSpell> spells = gameData->party[activePlayerIndex].GetSpells();

						if (spells.size() == 0)
						{
							ShowMessageAndGoto("しかし、魔法を一つも覚えていない！", BattleState::PlayerTurn);
						}
						else
						{
							guideText.Clear();
							guideText.AddMessage("使う魔法を選んでください");
							selectedMagicIndex = 0;//ステート切り替え直前でカーソル位置初期化
							currentState = BattleState::MagicSelect;
						}
						break;
					}

					case CommandType::Attack:
					{
						isTargetingParty = false;
						selectDead = false;
						auto candidates = GetTargetIndices(false, false);
						if (!candidates.empty())
						{
							targetIndex = candidates[0];
						}

						guideText.Clear();
						guideText.AddMessage("対象を選んでください");
						currentState = BattleState::TargetSelect;
						break;
					}

					case CommandType::Item:
					{
						//参照で受け取って直接いじれるように
						std::vector<InventoryItem>& Items = gameData->party[activePlayerIndex].GetPersonalItems();
						if (Items.empty())
						{
							ShowMessageAndGoto("しかし、何も道具を持っていない！", BattleState::PlayerTurn);
						}
						else
						{
							guideText.Clear();
							guideText.AddMessage("使うアイテムを選んでください");
							selectedItemIndex = 0;
							currentState = BattleState::ItemSelect;
						}
						break;
					}

					case CommandType::Escape:
					{
						if (isCurrentBattleBoss)
						{
							AdvanceTurnWithMessage("しかし ボスからは逃げられない！");
							break;
						}

						//逃走成功確率　自由に設定
						int a = GetRand(1);

						if (a % 2 == 0)
						{

							ShowMessageAndGoto("上手く 逃げ出せた！", BattleState::Escape);
						}
						else
						{
							AdvanceTurnWithMessage("しかし 逃げられなかった！");
						}
						break;
					}
				}
			}
			break;
		}

		case BattleState::MagicSelect://魔法選択
		{
			std::vector<MagicSpell> spells = gameData->party[activePlayerIndex].GetSpells();

			if (CheckHitKey(KEY_INPUT_DOWN) && !lastKeyInput)
			{
				selectedMagicIndex++;
				if (selectedMagicIndex >= spells.size())
					selectedMagicIndex = 0;
			}
			if (CheckHitKey(KEY_INPUT_UP) && !lastKeyInput)
			{
				selectedMagicIndex--;
				if (selectedMagicIndex < 0)
				{
					selectedMagicIndex = spells.size() - 1;
				}
			}

			if (CheckHitKey(KEY_INPUT_RETURN) && !lastKeyInput)
			{
				if (spells[selectedMagicIndex].range == TargetRange::Single)
				{
					selectDead = false;
					switch (spells[selectedMagicIndex].type)
					{
						case SpellType::Attack:
						case SpellType::Debuff:
							isTargetingParty = false;
							break;
						case SpellType::Heal:
						case SpellType::Buff:
							isTargetingParty = true;
							break;
					}

					auto candidates = GetTargetIndices(isTargetingParty, selectDead);
					if (!candidates.empty())
					{
						targetIndex = candidates[0];
					}

					guideText.Clear();
					guideText.AddMessage("対象を選んでください");
					currentState = BattleState::TargetSelect;
				}
				else if (spells[selectedMagicIndex].range == TargetRange::All)
				{//全体対象なら
					MagicSpell usedSpell = spells[selectedMagicIndex];

					std::string msg = "";
					msg += gameData->party[activePlayerIndex].GetName() + "は" + usedSpell.name + "を唱えた！\n";
					messageManager.Clear();
					bool isFirstHit = true;//最初の対象かどうか

					switch (usedSpell.type)
					{
						case SpellType::Attack:
						{
							isTargetingParty = false;

							for (int i : GetTargetIndices(isTargetingParty, false))
							{
								int actualamount = gameData->party[activePlayerIndex].CastMagic(enemies[i], usedSpell, isFirstHit);
								if (actualamount == -1)
								{
									msg += "しかしMPが足りないようだ...\n";
									break;
								}
								else
								{
									msg += enemies[i].GetName() + "に" + std::to_string(actualamount) + "のダメージ！\n";
									isFirstHit = false;//二体目以降はfalseにしてmp消費無しに

									if (enemies[i].IsDead())
									{
										msg += enemies[i].GetName() + "を倒した！\n";
									}
								}
							}
							break;
						}

						case SpellType::Heal:
						{
							isTargetingParty = true;

							for (int i : GetTargetIndices(isTargetingParty, false))
							{
								int actualamount = gameData->party[activePlayerIndex].CastMagic(gameData->party[i], usedSpell, isFirstHit);
								if (actualamount == -1)
								{
									msg += "しかしMPが足りないようだ...\n";
									break;
								}
								else
								{
									msg += gameData->party[i].GetName() + "のHPが" + std::to_string(actualamount) + "回復した！\n";
									isFirstHit = false;//二体目以降はfalseにしてmp消費無しに
								}
							}
							break;
						}

						case SpellType::Buff:
						{
							isTargetingParty = true;

							for (int i = 0;i < gameData->party.size();++i)
							{
								if (!gameData->party[i].IsDead())
								{
									int actualAmount = gameData->party[activePlayerIndex].CastMagic(gameData->party[i], usedSpell, isFirstHit);
									if (actualAmount == -1)
									{
										msg += "しかしMPが足りないようだ...\n";
										break;
									}
									else if (actualAmount == 0)
									{
										// activePlayerIndex ではなく対象キャラ gameData->party[i] の名前に修正
										msg += gameData->party[i].GetName() + "の" + StatTypeToString(usedSpell) + "は、これ以上上がらない！\n";
										isFirstHit = false; // 2人目以降でMPが重複消費されるのを防ぐ
									}
									else
									{
										msg += gameData->party[i].GetName() + "の" + StatTypeToString(usedSpell) + "が" + std::to_string(actualAmount) + "上昇した！\n";
										isFirstHit = false;
									}
								}
							}
							break;
						}

						case SpellType::Debuff:
						{
							isTargetingParty = false;

							for (int i = 0;i < enemies.size();++i)
							{
								if (!enemies[i].IsDead())
								{
									int actualAmount = gameData->party[activePlayerIndex].CastMagic(enemies[i], usedSpell, isFirstHit);
									if (actualAmount == -1)
									{
										msg += "しかしMPが足りないようだ...\n";
										break;
									}
									else
									{
										msg += enemies[i].GetName() + "の" + StatTypeToString(usedSpell) + "が" + std::to_string(actualAmount) + "減少した！\n";
										isFirstHit = false;
									}
								}
							}
							break;
						}
					}

					msg += "";
					AdvanceTurnWithMessage(msg);
				}
				break;
			}

			if (CheckHitKey(KEY_INPUT_X) && !lastKeyInput)
			{
				guideText.Clear();
				guideText.AddMessage(gameData->party[activePlayerIndex].GetName() + "はどう行動する？");
				currentState = BattleState::PlayerTurn;
			}
			break;
		}

		case BattleState::ItemSelect:
		{
			if (CheckHitKey(KEY_INPUT_UP) && !lastKeyInput)
			{
				selectedItemIndex--;
				if (selectedItemIndex < 0)
				{
					selectedItemIndex = gameData->party[activePlayerIndex].GetPersonalItems().size() - 1;
				}
			}
			if (CheckHitKey(KEY_INPUT_DOWN) && !lastKeyInput)
			{
				selectedItemIndex++;
				if (selectedItemIndex >= gameData->party[activePlayerIndex].GetPersonalItems().size())
				{
					selectedItemIndex = 0;
				}
			}
			if (CheckHitKey(KEY_INPUT_X) && !lastKeyInput)
			{
				guideText.Clear();
				guideText.AddMessage(gameData->party[activePlayerIndex].GetName() + "はどう行動する？");
				currentState = BattleState::PlayerTurn;
			}

			if (CheckHitKey(KEY_INPUT_RETURN) && !lastKeyInput)
			{
				//選択したアイテムのデータを取得
				std::vector<InventoryItem>& items = gameData->party[activePlayerIndex].GetPersonalItems();
				ItemData selectedItem = ItemDatabase::Get(items[selectedItemIndex].name);

				switch (selectedItem.type)
				{
					case ItemType::Heal:
					{
						isTargetingParty = true;
						break;
					}
					case ItemType::Revive:
					{
						isTargetingParty = true;
						break;
					}
					case ItemType::StatUp:
					{
						isTargetingParty = true;
						break;
					}
				}

				switch (selectedItem.range)
				{
					case ItemRange::Single:
					{
						selectDead = (selectedItem.type == ItemType::Revive);
						auto candidates = GetTargetIndices(isTargetingParty, selectDead);
						if (candidates.empty())
						{
							ShowMessageAndGoto("しかし 対象になる仲間がいない！", BattleState::ItemSelect);
							break;
						}
						targetIndex = candidates[0];

						guideText.Clear();
						guideText.AddMessage("対象を選んでください");
						currentState = BattleState::TargetSelect;
						break;
					}

					case ItemRange::All:
					case ItemRange::Range:
					{
						// ① ターゲットを自動でリストにまとめる！
						std::vector<Character*> targetList;
						if (selectedItem.range == ItemRange::All)
						{
							// 戦場全体なら、生きている味方＆敵の全員を入れる
							for (Character& player : gameData->party)
							{
								if (!player.IsDead()) targetList.push_back(&player);
							}
							for (Character& enemy : enemies)
							{
								if (!enemy.IsDead()) targetList.push_back(&enemy);
							}
						}
						else
						{
							// 味方全体（Range）なら、生きている味方だけを入れる
							for (Character& player : gameData->party)
							{
								if (!player.IsDead()) targetList.push_back(&player);
							}
						}

						UseItemAction(targetList, selectedItemIndex);
						break;
					}
				}
			}
			break;
		}

		case BattleState::TargetSelect://ターゲット選択から攻撃まで
		{
			auto candidates = GetTargetIndices(isTargetingParty, selectDead);
			if (!candidates.empty())
			{
				auto it = std::find(candidates.begin(), candidates.end(), targetIndex);
				int pos = (it != candidates.end()) ? static_cast<int>(std::distance(candidates.begin(), it)) : 0;

				if (CheckHitKey(KEY_INPUT_DOWN) && !lastKeyInput)
				{
					pos = (pos + 1) % candidates.size();
					targetIndex = candidates[pos];
				}
				if (CheckHitKey(KEY_INPUT_UP) && !lastKeyInput)
				{
					pos = (pos - 1 + static_cast<int>(candidates.size())) % static_cast<int>(candidates.size());
					targetIndex = candidates[pos];
				}
			}

			if (CheckHitKey(KEY_INPUT_RETURN) && !lastKeyInput)
			{//ターゲットを選択したら
				std::string msg = "";
				//攻撃処理
				switch (selectedCommand)
				{
					case CommandType::Attack:
					{
						int actualDamage = gameData->party[activePlayerIndex].Attack(enemies[targetIndex]);//ここで基礎攻撃力とバフ量の累計を出す

						messageManager.Clear();
						msg += gameData->party[activePlayerIndex].GetName() + "の攻撃!" +
							enemies[targetIndex].GetName() + ("に") +
							std::to_string(actualDamage) + "のダメージ！";
						break;
					}

					//魔法処理
					case CommandType::Magic:
					{
						std::vector<MagicSpell> spells = gameData->party[activePlayerIndex].GetSpells();//キャラの魔法リストを所得
						//リストの内使った魔法をusedSpellに突っ込む
						MagicSpell usedSpell = spells[selectedMagicIndex];

						int actualAmount = 0;//メッセージに書く用の数値保管変数

						//魔法の対象が敵か味方かでCastMagicする相手を変える
						if (isTargetingParty)
						{
							actualAmount = gameData->party[activePlayerIndex].CastMagic(gameData->party[targetIndex], usedSpell);
						}
						else
						{
							actualAmount = gameData->party[activePlayerIndex].CastMagic(enemies[targetIndex], usedSpell);
						}

						messageManager.Clear();

						msg += gameData->party[activePlayerIndex].GetName() + "は" + usedSpell.name + "を唱えた！";

						//メッセージを作る
						if (actualAmount == -1)
						{
							msg += "しかしMPが足りないようだ...";
						}
						else
						{
							msg += "\n";

							//魔法の種類によってテキストを切り替え
							switch (usedSpell.type)
							{
								case SpellType::Attack:
									msg += enemies[targetIndex].GetName() + "に" + std::to_string(actualAmount) + "のダメージ！";
									break;

								case SpellType::Heal:
									msg += gameData->party[targetIndex].GetName() + "のHPが" + std::to_string(actualAmount) + "回復した！";
									break;

								case SpellType::Buff:
									msg += gameData->party[targetIndex].GetName() + "の" + StatTypeToString(usedSpell) + "が" + std::to_string(actualAmount) + "上昇した！";
									break;

								case SpellType::Debuff:
									msg += enemies[targetIndex].GetName() + "の" + StatTypeToString(usedSpell) + "が" + std::to_string(actualAmount) + "減少した！";
									break;
							}
						}
						break;
					}

					//アイテム処理
					case CommandType::Item:
					{
						//個数は直接減らすから参照
						std::vector<InventoryItem>& items = gameData->party[activePlayerIndex].GetPersonalItems();
						//アイテムのデータを得るだけなので参照なし
						//事前にアイテムデータを保管しておく(消去処理に左右されない)
						ItemData currentItem = ItemDatabase::Get(items[selectedItemIndex].name);
						std::vector<Character*> targetList;
						if (isTargetingParty)
						{
							targetList.push_back(&gameData->party[targetIndex]);
						}
						else
						{
							targetList.push_back(&enemies[targetIndex]);
						}

						// ★ ここでも1行呼ぶだけ！
						UseItemAction(targetList, selectedItemIndex);
						return;
					}
				}

				//敵をターゲットしているかつその敵が死んだときだけ文章を付け足す
				if (!isTargetingParty && enemies[targetIndex].IsDead())
				{
					msg += "\n" + enemies[targetIndex].GetName() + "を倒した！";
				}

				msg += "";
				AdvanceTurnWithMessage(msg); //どっちのターンになってもmessagewaitに飛ばす
			}


			if (CheckHitKey(KEY_INPUT_X) && !lastKeyInput)
			{
				if (selectedCommand == CommandType::Magic)
				{
					currentState = BattleState::MagicSelect;
					guideText.Clear();
					guideText.AddMessage("使う魔法を選んでください");
				}
				else if (selectedCommand == CommandType::Item)
				{
					currentState = BattleState::ItemSelect;
					guideText.Clear();
					guideText.AddMessage("使うアイテムを選んでください");
				}
				else
				{
					guideText.Clear();
					guideText.AddMessage(gameData->party[activePlayerIndex].GetName() + "はどう行動する？");
					currentState = BattleState::PlayerTurn;
				}
			}
			break;
		}

		case BattleState::EnemyTurn://敵のターン、攻撃だけ
		{
			//①行動しているEnemyは誰か?
			Enemy& activeEnemy = enemies[activeEnemyIndex];

			//②プレイヤー側のターゲット候補を抽出
			auto candidates = GetTargetIndices(true, false);
			if (candidates.empty())
			{
				//プレイヤーが全員死んでたら
				currentState = BattleState::CheckAlive;
				break;
			}
			//③生きてる連中からターゲットを選択
			//先に攻撃を選ぶ?
			int targetIdx = candidates[GetRand(candidates.size() - 1)];
			std::vector<Character*> targetPlayer = { &gameData->party[targetIdx] };

			ActionsInOnce aio = { .actor = &activeEnemy, .targets = targetPlayer, .action = Action::Attack };
			//実際の攻撃処理&メッセージ詰め込み
			std::vector<std::string> msg = EnemyActionHandler()
				.AddAction(aio)
				.ExecuteAction();

			AdvanceTurnWithMessages(msg);
			break;
		}

		case BattleState::MessageWait://エンター入力検出されるまでメッセージ送り&次のターン判定待機
		{   //ページメッセ確認は関数化できそう
			if (CheckHitKey(KEY_INPUT_RETURN) && !lastKeyInput)
			{
				if (messageManager.GetIsActive() && !messageManager.IsEmpty())
				{ 
					if (!messageManager.Next())
					{
						break;
					}
				}

				messageManager.Clear();
				currentState = nextStateAfterMessage;
			}
			break;
		}

		case BattleState::CheckAlive://次が誰のターンかチェック
		{
			// 全滅・勝利チェック
			auto alivePlayers = GetTargetIndices(true, false);
			if (alivePlayers.empty())
			{
				ShowMessageAndGoto("全滅した...", BattleState::Defeat);
				break;
			}

			auto aliveEnemies = GetTargetIndices(false, false);
			if (aliveEnemies.empty())
			{
				std::string livingFirstPerson = gameData->party[alivePlayers[0]].GetName();
				int earnedGold = 0;//今回の戦闘で稼いだお金

				//参照にすることでコピーを作らず軽く！！！
				for (const Enemy& enemy : enemies)
				{
					earnedGold += enemy.GetDropGold();
				}
				//合計金額をプレイヤー所持金に入れる
				gameData->gold += earnedGold;

				int earnedExp = 0;//今回の戦闘で稼いだ経験値
				for (const Enemy& enemy : enemies)
				{
					earnedExp += enemy.GetDropExp();
				}

				std::vector<std::string> victoryMsgs;
				victoryMsgs.push_back("敵をすべて倒した！");
				victoryMsgs.push_back(livingFirstPerson + "たちは " + std::to_string(earnedExp) +
					" の経験値と " + std::to_string(earnedGold) + " ゴールド手に入れた！");

				//経験値加算・レベルアップ処理
				std::vector<int> Exps = PlayerLevelDatabase::GetAll();
				for (Player& player : gameData->party)
				{
					if (!player.IsDead())
					{
						player.AddExp(earnedExp);
						while ((player.GetCurrentLevel() + 1) < Exps.size() && player.GetCurrentExp() >= Exps[player.GetCurrentLevel() + 1])
						{
							player.AddLevel();
							victoryMsgs.push_back(player.GetName() + " はレベル " +
								std::to_string(player.GetCurrentLevel()) + " に上がった！");
						}
					}
				}
				ShowMessagesAndGoto(victoryMsgs, BattleState::Victory);
				break;
			}
			
			//2.行動順リストの作成と並び替え
			if (currentTurnIndex >= turnOrder.size() || turnOrder.empty())
			{
				turnOrder.clear();

				for (int i : GetTargetIndices(true, false))
				{
					turnOrder.push_back({ CharacterType::Player, i, gameData->party[i].GetStat(StatType::Speed) });
				}

				for (int i : GetTargetIndices(false, false))
				{
					turnOrder.push_back({ CharacterType::Enemy, i, enemies[i].GetStat(StatType::Speed) });
				}

				//std::sortを使ってspeedが高い順に並び変え
				std::sort(turnOrder.begin(), turnOrder.end(), [](const TurnActor& a, const TurnActor& b)
					{
						return a.speed > b.speed;
					});

				currentTurnIndex = 0;
			}

			//3.次に行動するキャラクターを取り出す
			TurnActor currentActor = turnOrder[currentTurnIndex];

			//直前の攻撃などで順番が回ってきたけど死んでる場合はスキップ
			if (currentActor.type == CharacterType::Player && gameData->party[currentActor.index].IsDead())
			{
				currentTurnIndex++;
				currentState = BattleState::CheckAlive;//もう一度判定
				break;
			}
			if (currentActor.type == CharacterType::Enemy && enemies[currentActor.index].IsDead())
			{
				currentTurnIndex++;
				currentState = BattleState::CheckAlive;//もう一度判定
				break;
			}

			//4.生きていれば、そのキャラクターのターンへ遷移
			if (currentActor.type == CharacterType::Player)
			{//次に行動するのが味方陣営なら
				activePlayerIndex = currentActor.index;//誰のターンかセット
				gameData->party[activePlayerIndex].UpdateBuffs();//ここで今から動く味方のバフを更新する
				commandCursorIndex = 0;//ステートが代わる直前に0に初期化
				guideText.Clear();
				guideText.AddMessage(gameData->party[activePlayerIndex].GetName() + "はどう行動する？");
				currentState = BattleState::PlayerTurn;
			}
			else
			{//次に行動するのが敵陣営なら
				activeEnemyIndex = currentActor.index;

				currentState = BattleState::EnemyTurn;
				enemies[activeEnemyIndex].UpdateBuffs();//次に動く敵のバフを更新
			}
		}
		break;

		case BattleState::Victory:
		{
			for (Player& player : gameData->party)
			{
				player.RestoreStatsAfterBattle();
			}
			isBattleFinished = true;
			currentResult = ResultType::Cleared;
			break;
		}

		case BattleState::Defeat:
		{
			for (Player& player : gameData->party)
			{
				player.RestoreStatsAfterBattle();
			}
			isBattleFinished = true;
			currentResult = ResultType::GameOver;
			break;
			break;
		}

		case BattleState::Escape:
		{
			for (Player& player : gameData->party)
			{
				player.RestoreStatsAfterBattle();
			}
			isBattleFinished = true;
			currentResult = ResultType::Escaped;
			break;
		}
	}
	//キーの押しっぱなし判定用
	//何らかのキーが押されていたらtrue
	lastKeyInput = CheckHitKeyAll();
}

void BattleScene::Draw()
{
	int currentEnemyNumber = 0;//今何番目の敵を処理しているかを数える変数
	//敵の描画領域を設定
	//画面幅に対して左右100ずつの余白を作ると仮定
	int boxLeft = 40;
	int boxWidth = windowWidth - boxLeft * 2;

	for (Enemy& enemy : enemies)
	{
		if (!enemy.IsDead())
		{//enemyが生きているなら
			//区切り幅 = ボックスの幅/(敵の総数+1)
			int stepWidth = boxWidth / (enemies.size() + 1);

			//基本のX座標 = 左端 + (区切り幅 * (自分の順番+1))
			int drawX = boxLeft + (stepWidth * (currentEnemyNumber + 1));

			//DrawGraphは画面の左上を基準に描画するため
			//完全に中央ぞろえにするため画像の幅の半分を引く
			//つまりこのdrawXは描画したい画像の左端
			drawX -= 90;
			int imgHandle = enemyImages[enemy.GetBaseName()];
			if (enemy.GetFlashTimer() == 0 || (enemy.GetFlashTimer() / 5) % 2 == 0)
			{//タイマーがゼロ(通常時)、あるいは
				//DxLibは通常1秒間に60回（60フレーム）画面を更新します。
				//タイマーは100からスタートして1ずつ減っていくので、これを 5 で割ると、
				//その答えは 20, 20, ..., 19, 19, ... と5フレームごとに数字が変わります。
				//それをさらに % 2（2で割った余り）にすると、「0と1が5フレームごとに入れ替わる」ことになります。
				//なおflashTimerはデフォが0でTakeDamageの時に100に設定される
				DrawGraph(drawX, drawY, imgHandle, TRUE);
			}

		}
		currentEnemyNumber += 1;
	}

	//現在のステータスを画面に表示
	int yOffset = 20;

	for (Player& player : gameData->party)
	{//Player構造体のデータの中身全コピーは無駄、参照渡しでスマートに

		DrawFormatString(20, yOffset, GetColor(255, 255, 255), "%s HP : %d / %d  攻撃: %d　防御:%d",
			player.GetName().c_str(), player.GetHP(), player.GetMaxHP(), player.GetStat(StatType::Attack), player.GetStat(StatType::Defense));
		yOffset += 20;
		DrawFormatString(20, yOffset, GetColor(255, 255, 255), "     MP : %d / %d  素早さ: %d",
			player.GetMP(), player.GetMaxMP(), player.GetStat(StatType::Speed));
		yOffset += 20;
	}

	yOffset = 20;
	for (Enemy& enemy : enemies)
	{//敵のHPはデバッグ用に出してるだけなので後で消す
		DrawFormatString(500, yOffset, GetColor(255, 255, 255), "%s HP : %d / %d  攻撃: %d 防御:%d 素早さ:%d",
			enemy.GetName().c_str(), enemy.GetHP(), enemy.GetMaxHP(), enemy.GetStat(StatType::Attack), enemy.GetStat(StatType::Defense), enemy.GetStat(StatType::Speed));
		yOffset += 20;
		DrawFormatString(500, yOffset, GetColor(255, 255, 255), "          MP : %d / %d  ",
			enemy.GetMP(), enemy.GetMaxMP());

		yOffset += 20;
	}

	//メッセージ系の描画
	DrawBox(40, 420, 920, 600, GetColor(0, 0, 0), TRUE);
	DrawBox(40, 420, 920, 600, GetColor(255, 255, 255), FALSE);

	switch (currentState)
	{//guideTextは案内表示を出すStateだけ
		case BattleState::PlayerTurn:
		case BattleState::MagicSelect:
		case BattleState::TargetSelect:
		case BattleState::ItemSelect:
			guideText.Update();
			if (guideText.GetIsActive() && !guideText.IsEmpty())
			{
				DrawString(70, 450, guideText.GetCurrentDrawText().c_str(), GetColor(255, 255, 255));
			}
			break;
		default:
			break; // それ以外のステートでは描画しない
	}

	messageManager.Update();
	if (messageManager.GetIsActive() && !messageManager.IsEmpty())
	{
		DrawString(70, 450, messageManager.GetCurrentDrawText().c_str(), GetColor(255, 255, 255));
	}

	switch (currentState)
	{
		case BattleState::PlayerTurn:
		{
			int x = 300;
			int y = 450;
			for (int i = 0;i < Command.size();i++)
			{
				std::string text = (i == commandCursorIndex ? "> " : "　") + Command[i].name;
				DrawString(x, y, text.c_str(), GetColor(255, 255, 255));
				y += 20;
			}
			break;
		}

		case BattleState::MagicSelect:
		{//魔法リストの表示をメッセージボックスの後に
			std::vector<MagicSpell> spells = gameData->party[activePlayerIndex].GetSpells();

			int x = 300;
			int y = 450;
			for (int i = 0;i < spells.size();i++)
			{
				std::string text = (i == selectedMagicIndex ? "> " : "  ") + spells[i].name;
				DrawString(x, y, text.c_str(), GetColor(255, 255, 255));
				y += 20;
			}
			break;
		}

		case BattleState::TargetSelect:
		{
			int x = 300;
			int y = 450;
			for (int idx : GetTargetIndices(isTargetingParty, selectDead))
			{
				std::string name = isTargetingParty ? gameData->party[idx].GetName() : enemies[idx].GetName();
				std::string text = (idx == targetIndex ? "> " : "  ") + name;
				DrawString(x, y, text.c_str(), GetColor(255, 255, 255));
				y += 20;
			}
			break;
		}

		case BattleState::ItemSelect:
		{
			int x = 300;
			int y = 450;
			std::vector<InventoryItem>& items = gameData->party[activePlayerIndex].GetPersonalItems();
			for (int i = 0;i < items.size();i++)
			{
				std::string text = "  ";

				if (i == selectedItemIndex)
				{
					text = "> ";
				}

				// 「矢印 + アイテム名 + " x" + 個数」を合体させて描画！
				std::string displayStr = text + items[i].name + " x" + std::to_string(items[i].quantity);
				DrawString(x, y, displayStr.c_str(), GetColor(255, 255, 255));
				y += 30;
			}
			break;
		}
	}
}

void BattleScene::Finalize()
{
	for (auto& pair : enemyImages)
	{
		DeleteGraph(pair.second);
	}
	enemyImages.clear();
}

void BattleScene::GenerateRandomEnemies(const std::vector<Enemy>& pool, int spawnCount)
{
	for (int i = 0;i < spawnCount;i++)
	{
		//候補の中からランダムに1種類の敵を選ぶ
		int randomIndex = GetRand(pool.size() - 1);
		Enemy newEnemy = pool[randomIndex];

		//enemies配列の中にnewEnemyの名前と同じ名前を持つ敵が何匹いるかを数えたい
		int count = 0;

		for (int j = 0;j < enemies.size();j++)
		{
			//nposは見つからなかったという意味 それの否定なので見つかったということ
			if (enemies[j].GetBaseName() == newEnemy.GetBaseName())
			{
				count++;
			}
		}

		//"A"(ダブルクォーテーション)だと文字のメモリ扱いになる
		newEnemy.name = newEnemy.GetBaseName() + (char)('A' + count);
		//完成した敵を配列に追加
		enemies.push_back(newEnemy);
	}

	//名前順にソートする []は外にある変数を持ち込みたい時に書く
	std::sort(enemies.begin(), enemies.end(), [](const Enemy& a, const Enemy& b) {
		return a.name < b.name;
		});
}

void BattleScene::UseItemAction(std::vector<Character*>& targetList, int itemIndex)
{
	std::string itemName = gameData->party[activePlayerIndex].GetPersonalItems()[itemIndex].name;
	ItemUseResult result = UseItem(targetList, gameData->party[activePlayerIndex].GetPersonalItems(), itemIndex);

	std::vector<std::string> msgs;
	msgs.push_back(itemName + "を使った！");

	if (result.isConsumed)
	{
		for (const std::string& text : result.effectText)
		{
			msgs.push_back(text);
		}
		currentTurnIndex++;
		ShowMessagesAndGoto(msgs, BattleState::CheckAlive);
	}
	else
	{
		if (!result.effectText.empty())
		{
			msgs.push_back(result.effectText[0]);
		}
		ShowMessagesAndGoto(msgs, BattleState::PlayerTurn);
	}
}

void BattleScene::ShowMessageAndGoto(const std::string& msg, BattleState nextState)
{
	messageManager.Clear();
	messageManager.AddMessage(msg);
	nextStateAfterMessage = nextState;
	currentState = BattleState::MessageWait;
}

void BattleScene::ShowMessagesAndGoto(const std::vector<std::string>& msgs, BattleState nextState)
{
	messageManager.Clear();
	messageManager.AddMessages(msgs);
	nextStateAfterMessage = nextState;
	currentState = BattleState::MessageWait;
}

void BattleScene::AdvanceTurnWithMessage(const std::string& msg)
{
	currentTurnIndex++;
	ShowMessageAndGoto(msg, BattleState::CheckAlive);
}

void BattleScene::AdvanceTurnWithMessages(const std::vector<std::string>& msgs)
{
	currentTurnIndex++;
	ShowMessagesAndGoto(msgs, BattleState::CheckAlive);
}
std::vector<int> BattleScene::GetTargetIndices(bool targetPlayerParty, bool targetDead)
{
	std::vector<int> list;
	if (targetPlayerParty)
	{
		for (int i = 0; i < gameData->party.size(); i++)
		{
			if (gameData->party[i].IsDead() == targetDead)
			{
				list.push_back(i);
			}
		}
	}
	else
	{
		for (int i = 0; i < enemies.size(); i++)
		{
			if (enemies[i].IsDead() == targetDead)
			{
				list.push_back(i);
			}
		}
	}
	return list;
}