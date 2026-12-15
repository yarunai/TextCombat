#include "FieldScene.h"
#include "EquipmentDatabase.h"
#include "ItemDatabase.h"
#include "ItemHandler.h"
#include "PlayerLevelDatabase.h"
#include <DxLib.h>
#include <algorithm>
FieldScene::FieldScene(GameData* pGameData)
{
	//受け取ったポインタをクラスのメンバ変数にメモっておく
	gameData = pGameData;

	lastKeyInput = 0;
	playerX = 100;
	playerY = 300;
	windowWidth = 960;
	isBattleTriggered = false;
}

FieldScene::~FieldScene() {}

void FieldScene::Initialize()
{
	//メニューを開いてない状態に初期化
	currentState = FieldState::Normal;
	shopStateStack.clear();
	shopStateStack.push_back(ShopMenuState::None);

	fieldMenuStateStack.clear();
	fieldMenuStateStack.push_back(MenuState::None);

	oldKeyM = false;
	isBattleTriggered = false;

	//フィールドに戻ってくるたびに座標を戻す
	playerX = 100;
	playerY = 300;

	//前のシーンのキー入力状態をリセット時に引き継ぐ
	//こうすることでエンターが押されたままでも「押しっぱなし」として無視される
	//lastKeyInput = CheckHitKeyAll();
}

void FieldScene::Update()
{
	//街のマップなどの処理

	//現在Mキーが押されているか取得
	bool currentKeyM = CheckHitKey(KEY_INPUT_M);

	switch (currentState)
	{
		//メニューを開いてない時
		case FieldState::Normal:
		{
			isMoving = false;
			if (shopStateStack.back() == ShopMenuState::None)
			{
				CheckPlayerMove();
			}

			//各マップでの処理
			switch (gameData->currentMap.map)
			{
				case MapType::Town:
				{
					CheckIsHoverOnFacility();

					if (playerX >= windowWidth - 100)
					{
						gameData->currentMap.map = MapType::Overworld;
						playerX = 120;//マップ移動したら位置リセット
					}

					switch (gameData->currentMap.facility)
					{
						case FacilityType::INN:
						{
							isNearInnCounter = (450 <= playerX && playerX <= 550) && (150 <= playerY && playerY <= 250);
							if (isNearInnCounter && CheckHitKey(KEY_INPUT_RETURN) && !lastKeyInput)
							{
								UseInn();
							}
							break;
						}

						case FacilityType::ItemShop:
						{
							isNearItemShopCounter = (450 <= playerX && playerX <= 550) && (150 <= playerY && playerY <= 250);
							if (isNearItemShopCounter && CheckHitKey(KEY_INPUT_RETURN) && !lastKeyInput && shopStateStack.back() == ShopMenuState::None)
							{
								shopMenuTopCursor = 0;
								shopStateStack.push_back(ShopMenuState::Top);
								break;
							}

							switch (shopStateStack.back())
							{
								case ShopMenuState::Top:
								{
									UpdateShopMenuCursor(shopMenuTopCursor, shopTopMenuItems.size(), lastKeyInput);
									if (CheckHitKey(KEY_INPUT_RETURN) && !lastKeyInput)
									{
										switch (shopMenuTopCursor)
										{
											case 0:
											{
												isBuy = true;
												shopStateStack.push_back(ShopMenuState::List);
												break;
											}

											case 1:
											{
												shopStateStack.push_back(ShopMenuState::Character);
												isBuy = false;
												break;
											}

											case 2:
											{
												shopStateStack.push_back(ShopMenuState::None);
												break;
											}
										}
										break;
									}
									break;
								}

								case ShopMenuState::List:
								{
									auto items = gameData->party[shopMenuCharacterCursor].GetPersonalItems();
									if (!items.empty())
									{
										if (isBuy)
										{
											UpdateShopMenuCursor(shopMenuListCursor, townShopItems.size(), lastKeyInput);
										}
										else
										{
											UpdateShopMenuCursor(shopMenuListCursor, items.size(), lastKeyInput);
										}
										if (CheckHitKey(KEY_INPUT_RETURN) && !lastKeyInput)
										{
											shopStateStack.push_back(ShopMenuState::ItemNum);
											break;
										}
									}
									break;
								}

								case ShopMenuState::ItemNum:
								{
									if (upArrowAnimTimer > 0) upArrowAnimTimer--;
									if (downArrowAnimTimer > 0) downArrowAnimTimer--;
									auto& selectedCharacter = gameData->party[shopMenuCharacterCursor];
									auto selectedItem = selectedCharacter.GetPersonalItems()[shopMenuListCursor];

									if (CheckHitKey(KEY_INPUT_X) && !lastKeyInput)
									{
										shopStateStack.pop_back();
										break;
									}

									if (isBuy)
									{
										if (CheckHitKey(KEY_INPUT_UP) && !lastKeyInput)
										{
											shopSelectItemNum++;
											upArrowAnimTimer = arrowAnimSec;
											if (shopSelectItemNum > shopSelectItemMaxNum)
											{
												shopSelectItemNum = 1;
											}
										}
										if (CheckHitKey(KEY_INPUT_DOWN) && !lastKeyInput)
										{
											shopSelectItemNum--;
											downArrowAnimTimer = arrowAnimSec;
											if (shopSelectItemNum < 1)
											{
												shopSelectItemNum = shopSelectItemMaxNum;
											}
										}
									}
									else //売る時
									{
										if (CheckHitKey(KEY_INPUT_UP) && !lastKeyInput)
										{
											shopSelectItemNum++;
											upArrowAnimTimer = arrowAnimSec;
											if (shopSelectItemNum > selectedItem.quantity)
											{
												shopSelectItemNum = 1;
											}
										}
										if (CheckHitKey(KEY_INPUT_DOWN) && !lastKeyInput)
										{
											shopSelectItemNum--;
											downArrowAnimTimer = arrowAnimSec;
											if (shopSelectItemNum < 1)
											{
												shopSelectItemNum = shopSelectItemMaxNum;
											}
										}
									}

									if (CheckHitKey(KEY_INPUT_RETURN) && !lastKeyInput)
									{
										if (isBuy)
										{
											shopStateStack.push_back(ShopMenuState::Character);
											break;
										}
										else
										{
											auto selectedItemName = selectedItem.name;
											messageManager.Clear();
											if (!selectedCharacter.IsSellItem(selectedItemName, shopSelectItemNum))
											{
												messageManager.AddMessage("そのアイテムは売れません！ ▼");
											}
											else
											{
												gameData->gold += ItemDatabase::Get(selectedItemName).sellPrice * shopSelectItemNum;
												messageManager.AddMessage(selectedItemName + "を" + std::to_string(shopSelectItemNum) + "個売りました！ ▼");
											}
											shopStateStack.push_back(ShopMenuState::ShowMsg);
										}
									}
									break;
								}

								case ShopMenuState::Character:
								{
									if (isBuy)
									{
										//金欠処理を先に書かないと購入エンター処理を先に通ってしまう
										//例外処理を先に書くべき理由
										UpdateShopMenuCursor(shopMenuCharacterCursor, gameData->party.size(), lastKeyInput);
										if (CheckHitKey(KEY_INPUT_RETURN) && !lastKeyInput)
										{
											auto& selectedCharacter = gameData->party[shopMenuCharacterCursor];
											auto& selectedItem = townShopItems[shopMenuListCursor];
											int totalGold = ItemDatabase::Get(selectedItem.leftText).shopPrice * shopSelectItemNum;
											messageManager.Clear();
											if (gameData->gold < totalGold)
											{
												messageManager.AddMessage("お金が足りません！ ▼");
											}
											else
											{
												selectedCharacter.AddItem(selectedItem.leftText, shopSelectItemNum);
												gameData->gold -= totalGold;
												messageManager.AddMessage(selectedCharacter.GetName() + "は" + selectedItem.leftText + "を" + std::to_string(shopSelectItemNum) + "個買いました！ ▼");
											}
											shopStateStack.push_back(ShopMenuState::ShowMsg);
											break;
										}
									}
									else//売る時
									{
										UpdateShopMenuCursor(shopMenuCharacterCursor, gameData->party.size(), lastKeyInput);
										if (CheckHitKey(KEY_INPUT_RETURN) && !lastKeyInput)
										{
											shopStateStack.push_back(ShopMenuState::List);
											break;
										}
									}
									break;
								}

								case ShopMenuState::ShowMsg:
								{
									messageManager.Update();
									if (CheckHitKey(KEY_INPUT_RETURN) && !lastKeyInput)
									{
										if (messageManager.Next())
										{
											shopStateStack.clear();
											shopStateStack.push_back(ShopMenuState::None);
											shopStateStack.push_back(ShopMenuState::Top);
											shopStateStack.push_back(ShopMenuState::List);
										}
									}
									break;
								}
							}
						}
					}

					if (gameData->currentMap.facility != FacilityType::None && playerY >= facilityExitY)
					{
						BackToTown();
					}

					if (fInfo.isHoverOnFacility && CheckHitKey(KEY_INPUT_RETURN) && !lastKeyInput)
					{
						MoveToFacility(fInfo.containFacilityName);
					}
					break;
				}

				case MapType::Overworld:
				{
					if (playerX < 100)
					{
						gameData->currentMap.map = MapType::Town;
						playerX = windowWidth - 120;
					}
					if (playerX >= windowWidth - 100)
					{
						gameData->currentMap.map = MapType::Castle;
						playerX = 120;
					}
					break;
				}

				case MapType::Castle:
				{
					//ボス
					if ((450 <= playerX && playerX <= 550) && (50 <= playerY && playerY <= 150))
					{
						isBattleTriggered = true;
						gameData->isBossBattle = true;
						return;
					}

					if (playerX < 100)
					{
						gameData->currentMap.map = MapType::Overworld;
						playerX = windowWidth - 120;
					}
					break;
				}
			}

			//エンカしてほしいマップだけを条件式に
			if (isMoving && (gameData->currentMap.map == MapType::Overworld || gameData->currentMap.map == MapType::Castle))
			{//ランダムエンカ
				//1000までの数字からランダムに選ぶ
				int randomSpawn = GetRand(999);

				//5/1000の確率　0.5%
				if (randomSpawn < 5)
				{
					isBattleTriggered = true;
				}
			}

			if (currentKeyM && !oldKeyM)
			{
				menuCursor = 0;
				fieldMenuStateStack.push_back(MenuState::Top);
				currentState = FieldState::Menu;
			}
			break;
		}

		//メニューを開いた時
		case FieldState::Menu:
		{
			// Update() の Mキー押下時（FieldState::Menu 内）
			if (currentKeyM && !oldKeyM)
			{
				fieldMenuStateStack.clear();
				fieldMenuStateStack.push_back(MenuState::None);
				currentState = FieldState::Normal;
			}

			//フィールドメニュー画面処理
			switch (fieldMenuStateStack.back())
			{
				case MenuState::Top:
				{
					UpdateFieldMenuCursor(menuCursor, leftMenuItems.size(), lastKeyInput);
					if (CheckHitKey(KEY_INPUT_RETURN) && !lastKeyInput)
					{
						switch (menuCursor)
						{
							//デフォルト（キャラカラムに飛ぶなら）
							default:
								charCursor = 0;
								fieldMenuStateStack.push_back(MenuState::Character);
								break;
							case 3:
								break;
						}
					}
					break;
				}

				case MenuState::Character:
				{
					UpdateFieldMenuCursor(charCursor, gameData->party.size(), lastKeyInput);
					switch (charCursor)
					{
						case 0:
						case 1:
						case 2:
						case 3:
							selectedItemBag = &gameData->party[charCursor].GetPersonalItems();
							break;
						case 4:
							selectedItemBag = &gameData->ownedItems;
					}
					if (CheckHitKey(KEY_INPUT_RETURN) && !lastKeyInput)
					{
						switch (menuCursor)
						{
							case 0://装備　部位選択 infoへ
							{
								infoCursor = 0;
								fieldMenuStateStack.push_back(MenuState::info);
								break;
							}
							case 1://アイテム　アイテム袋へ
							{
								bagCursor = 0;
								itemScrollOffset = 0; // ★ 追加
								fieldMenuStateStack.push_back(MenuState::ItemBag);
								break;
							}
							case 2://ステータス 別に何もしない
							{
								break;
							}
						}
					}
					break;
				}

				case MenuState::info:
				{
					UpdateFieldMenuCursor(infoCursor, static_cast<int>(EquipType::Count), lastKeyInput);
					if (CheckHitKey(KEY_INPUT_RETURN) && !lastKeyInput)
					{
						bagCursor = 0;
						equipScrollOffset = 0; // ★ 追加
						fieldMenuStateStack.push_back(MenuState::EquipBag);
					}
					break;
				}

				case MenuState::EquipBag:
				{
					//①まず今開いている袋サイズを取得
					int currentBagSize = 0;
					switch (infoCursor)
					{
						case 0://武器
							currentBagSize = gameData->ownedWeapons.size();
							break;
						case 1://防具
							currentBagSize = gameData->ownedArmors.size();
							break;
					}

					//袋が空ならそもそもBagに入れない（というかすぐinfoに戻すというか）
					if (currentBagSize == 0)
					{
						fieldMenuStateStack.pop_back();
						break;//これ以上下の処理には行かせない
					}

					if (CheckHitKey(KEY_INPUT_X) && !lastKeyInput)
					{
						cursorBlinkStartTime = GetNowCount();
						bagCursor = 0;
						equipScrollOffset = 0;
						fieldMenuStateStack.pop_back();
					}
					//装備スクロール
					if (CheckHitKey(KEY_INPUT_DOWN) && !lastKeyInput)
					{
						cursorBlinkStartTime = GetNowCount();
						bagCursor++;
						//下限から上限へ
						if (bagCursor > currentBagSize - 1)
						{
							bagCursor = 0;
							equipScrollOffset = 0;
						}

						//bagCursorがMAX_VISIBLE_EQUIPSという覗き窓の床を破ったら
						if (bagCursor >= equipScrollOffset + MAX_VISIBLE_EQUIPS)
						{
							equipScrollOffset++;
						}
					}
					if (CheckHitKey(KEY_INPUT_UP) && !lastKeyInput)
					{
						cursorBlinkStartTime = GetNowCount();
						bagCursor--;
						if (bagCursor < 0)
						{
							bagCursor = currentBagSize - 1;
							equipScrollOffset = bagCursor - (MAX_VISIBLE_EQUIPS - 1);
						}
						//もしもbagCursorがequipScrollOffsetの天井を破ったら
						if (bagCursor < equipScrollOffset)
						{
							equipScrollOffset--;
						}
						//もしアイテム数がMAX_VISIBLE_EQUIPS以下で、equipScrollOffsetの計算結果がマイナスになってしまった時
						if (equipScrollOffset < 0)
						{
							equipScrollOffset = 0;
						}
					}
					if (CheckHitKey(KEY_INPUT_RETURN) && !lastKeyInput)
					{
						//誰を着替えさせるかを取得
						Player& target = gameData->party[charCursor];

						//今開いている袋の種類を取得
						std::vector<std::string>& currentBag = GetCurrentBag();

						//選んだ装備の名前
						std::string selectedEquip = currentBag[bagCursor];

						//お着換え関数
						target.ChangeEquipment(infoCursor, selectedEquip, currentBag);
						//着替え終わったら袋を閉じる
						bagCursor = 0;
						fieldMenuStateStack.pop_back();
					}
					break;
				}

				case MenuState::ItemBag:
				{
					//①今持っているアイテム数取得
					int currentItemSize = selectedItemBag->size();

					if (currentItemSize == 0)
					{
						//アイテムが無かったらItemBagに入れない
						fieldMenuStateStack.pop_back();
						break;
					}

					if (CheckHitKey(KEY_INPUT_X) && !lastKeyInput)
					{
						cursorBlinkStartTime = GetNowCount();
						bagCursor = 0;
						fieldMenuStateStack.pop_back();
					}
					if (CheckHitKey(KEY_INPUT_DOWN) && !lastKeyInput)
					{
						cursorBlinkStartTime = GetNowCount();
						bagCursor += 2;
						if (bagCursor > currentItemSize - 1)
						{
							bagCursor = bagCursor % 2;
							//下限から上限に移動する時のスクロール処理
							itemScrollOffset = 0;
						}
						//下限から上限に移動する時以外のスクロール処理
						if (bagCursor >= itemScrollOffset + MAX_VISIBLE_ITEMS)
						{
							itemScrollOffset = (bagCursor / 2 - 4) * 2;
						}
					}
					if (CheckHitKey(KEY_INPUT_UP) && !lastKeyInput)
					{
						cursorBlinkStartTime = GetNowCount();
						bagCursor -= 2;
						if (bagCursor < 0)
						{
							//C++では-1 % 2 = -1とかいう仕様

							//なので、計算する前に自分が右列か左列かを取得
							//-2する前の状態に戻して取得することでマイナスのバグを踏まない
							int col = (bagCursor + 2) % 2;

							//アイテムリストの一番最後の行を割り出す
							int lastRow = (currentItemSize - 1) / 2;

							//一番最後の行の自分がいた列にワープする
							bagCursor = lastRow * 2 + col;

							//もし最後の行の右列にワープしたけど、そこが空欄だった場合
							if (bagCursor >= currentItemSize)
							{
								bagCursor -= 2;//1つ上の行に逃がす
							}
							//上限から下限に移動するときのスクロール処理
							itemScrollOffset = (bagCursor / 2 - 4) * 2;
							//もしもアイテムをMAX_VISIBLE_ITEMS以下種類しか持ってなかった場合、スクロールするとマイナスになってしまうので0にする
							if (itemScrollOffset < 0)
							{
								itemScrollOffset = 0;
							}
						}
						//上限から下限に移動するとき以外のスクロール処理
						if (bagCursor < itemScrollOffset)
						{
							//カーソルが今いる行の先頭
							itemScrollOffset = (bagCursor / 2) * 2;
						}
					}
					if (CheckHitKey(KEY_INPUT_LEFT) && !lastKeyInput)
					{
						cursorBlinkStartTime = GetNowCount();
						bagCursor--;
						//同じ行内でのみ移動させる
						if (bagCursor % 2 == 1)
						{
							bagCursor += 2;
						}
						if (bagCursor < 0)
						{
							bagCursor += 2;
						}

					}
					if (CheckHitKey(KEY_INPUT_RIGHT) && !lastKeyInput)
					{
						cursorBlinkStartTime = GetNowCount();
						bagCursor++;
						if (bagCursor % 2 == 0)
						{
							bagCursor -= 2;
						}
					}
					if (CheckHitKey(KEY_INPUT_RETURN) && !lastKeyInput)
					{
						//対象となるキャラクターやアイテムを取得
						
						std::string targetItemName = (*selectedItemBag)[bagCursor].name;
						ItemData targetItem = ItemDatabase::Get(targetItemName);
						std::vector<Character*> targetList;
						if (targetItem.type != ItemType::RuleHacking)
						{
							targetList.push_back(&gameData->party[charCursor]);
						}
						ItemUseResult result = ExecuteItemEffect(targetList, targetItem);
						if (result.isConsumed)
						{
							auto& items = *selectedItemBag;
							//まずはアイテム使用
							items[bagCursor].quantity -= 1;

							if (items[bagCursor].quantity <= 0)
							{
								//使った結果個数が0になったら消す
								//beginからbagCursorを足すことで、目標をピンポイントで消去することが可能
								gameData->ownedItems.erase(gameData->ownedItems.begin() + bagCursor);

								//完全空っぽになった時の強制退出
								if (items.empty())
								{//0の時を先にやっておかないとbagCUrsorに-1が入ってしまう
									bagCursor = 0;
									fieldMenuStateStack.pop_back();
								}
								//一番下のアイテムを消したときのカーソルのズレ修正
								else if (bagCursor >= items.size())
								{
									bagCursor = items.size() - 1;
								}
							}
						}
						messageManager.Clear();
						messageManager.AddMessages(result.effectText);
						fieldMenuStateStack.push_back(MenuState::ShowMsg);
					}
					break;
				}

				case MenuState::ShowMsg:
				{
					messageManager.Update();
					if (CheckHitKey(KEY_INPUT_RETURN) && !lastKeyInput)
					{
						if (messageManager.Next())
						{
							fieldMenuStateStack.pop_back();
						}
					}
					break;
				}
			}
			break;
		}
	}
	//switchのcase以外に書いたら死にコードになるとあれほど・・・
	oldKeyM = currentKeyM;
	lastKeyInput = CheckHitKeyAll();
}

void FieldScene::Draw()
{
	switch (gameData->currentMap.map)
	{
		case MapType::Town:
		{
			DrawBox(0, 0, windowWidth, 640, GetColor(255, 100, 100), TRUE);

			DrawFacilities();
			switch (gameData->currentMap.facility)
			{
				case FacilityType::INN:
				{
					DrawBox(0, 0, windowWidth, 640, GetColor(100, 100, 100), TRUE);
					DrawBox(450, 150, 550, 250, GetColor(0, 0, 0), true);
					DrawFormatString(400, facilityExitY, GetColor(255, 255, 255), "INN 出口");
					if (isNearInnCounter)
					{
						DrawFormatString(400, 500, GetColor(255, 255, 255), "[Enter] 宿屋 10G");
					}
					break;
				}

				case FacilityType::ItemShop:
				{
					DrawBox(0, 0, windowWidth, 640, GetColor(100, 200, 100), TRUE);
					DrawBox(450, 150, 550, 250, GetColor(0, 0, 0), true);
					DrawFormatString(400, facilityExitY, GetColor(255, 255, 255), "アイテムショップ 出口");
					if (isNearItemShopCounter)
					{
						DrawFormatString(400, 500, GetColor(255, 255, 255), "[Enter] アイテムショップ");
					}
					break;
				}
			}

			if (fInfo.isHoverOnFacility)
			{
				auto facilityInfo = GetFacilityInfo(fInfo.containFacilityName);
				DrawFormatString(facilityInfo.centerX - 100, facilityInfo.centerY + 50, GetColor(255, 255, 255), "Press [Enter] to enter %s", fInfo.containFacilityName.c_str());
			}
			break;
		}

		case MapType::Overworld:
		{
			DrawBox(0, 0, windowWidth, 640, GetColor(100, 255, 100), TRUE);
			break;
		}

		case MapType::Castle:
		{
			DrawBox(0, 0, windowWidth, 640, GetColor(100, 100, 255), TRUE);
			//仮ボス位置描画
			DrawCircle(500, 100, 50, GetColor(255, 255, 255), false);
			DrawFormatString(475, 100, GetColor(255, 255, 255), "BOSS");
			break;
		}
	}
	//自機描画 最後に描画させる
	DrawCircle(playerX, playerY, 20, GetColor(255, 255, 255), TRUE);

	//DrawFormatString(50, 50, GetColor(255, 255, 255), "playerX : %d && playerY : %d", playerX, playerY);
	//メニュー画面
	if (currentState == FieldState::Menu)
	{
		DrawFieldMenu();
	}

	//アイテムショップメニューを開いていたら
	if (shopStateStack.back() != ShopMenuState::None)
	{
		//画面全体を暗く
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 180);
		DrawBox(0, 0, 960, 640, GetColor(0, 0, 0), true);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);//半透明を解除.

		bool isBlinkOn = ((GetNowCount() - cursorBlinkStartTime) / 500) % 2 == 0;
		isInShopMenuList = false;

		//各種メニュー階層でのカーソルの点滅点灯設定
		switch (shopStateStack.back())
		{
			case ShopMenuState::Top:
			{
				isinShopMenuTop = isBlinkOn;
				isInShopMenuList = false;
				break;
			}

			case ShopMenuState::List:
			{
				isinShopMenuTop = true;
				isInShopMenuList = isBlinkOn;
				break;
			}

			case ShopMenuState::Character:
			{
				isinShopMenuTop = true;
				isInShopMenuList = true;
				isInShopMenuCharacter = isBlinkOn;
				break;
			}

			case ShopMenuState::ItemNum:
			{
				isinShopMenuTop = true;
				isInShopMenuList = true;
				isInShopMenuCharacter = true;
				isInShopMenuItemNum = isBlinkOn;
				break;
			}
		}

		// 全体外枠
		DrawBox(30, 30, 930, 610, GetColor(255, 255, 255), false);

		const int leftBoxX1 = 45;
		const int leftBoxX2 = 205; // 左エリアの幅を160pxに広げる
		const int leftTextX = 90;  // カーソル(drawX - 30 = 60)が左枠(45)と被らない位置
		const int rowH = 30;       // DrawGridListの1行の高さに合わせる

		// 1. 所持金表示（一番上）
		DrawBox(leftBoxX1, 50, leftBoxX2, 95, GetColor(255, 255, 255), false);
		DrawFormatString(60, 65, GetColor(255, 255, 255), "%dゴールド", gameData->gold);

		// 2. アイテムショップメニュートップ（所持金の下に15px空ける）
		int topBoxTop = 110;
		int topListY = topBoxTop + 15;
		int topBoxBottom = topListY + static_cast<int>(shopTopMenuItems.size()) * rowH + 10;

		DrawBox(leftBoxX1, topBoxTop, leftBoxX2, topBoxBottom, GetColor(255, 255, 255), false);
		DrawGridList(leftTextX, topListY, shopTopMenuItems, shopMenuTopCursor, 0, shopMenuMaxVisivle, 1, isinShopMenuTop);

		// アイテムリストの外枠（左エリアと被らないように X=220〜880 へ右にずらす）
		DrawBox(220, 60, 880, 580, GetColor(255, 255, 255), false);

		// 各種ステートでのリスト描画
		for (const auto& state : shopStateStack)
		{
			switch (state)
			{
				case ShopMenuState::List:
				{
					if (isBuy)
					{
						DrawGridList(270, 80, townShopItems, shopMenuListCursor, shopMenuScrollOffset, shopMenuMaxVisivle, 1, isInShopMenuList, 400);
					}
					else
					{
						DrawGridList(270, 80, gameData->party[shopMenuCharacterCursor].GetPersonalItems(), shopMenuListCursor, shopMenuScrollOffset, shopMenuMaxVisivle, 1, isInShopMenuList, 400);
					}
					break;
				}

				case ShopMenuState::Character:
				{
					// 3. キャラクターメニュー（トップメニューの下に15px空ける）
					int charBoxTop = topBoxBottom + 15;
					int charListY = charBoxTop + 15;
					int charBoxBottom = charListY + static_cast<int>(gameData->party.size()) * rowH + 30;

					DrawBox(leftBoxX1, charBoxTop, leftBoxX2, charBoxBottom, GetColor(255, 0, 0), false);
					DrawGridList(leftTextX, charListY, gameData->party, shopMenuCharacterCursor, 0, gameData->party.size(), 1, isInShopMenuCharacter);
					break;
				}

				case ShopMenuState::ItemNum:
				{
					int cursorY = shopTopMenuY + (shopMenuListCursor + 1) * 50;
					//個数選択の枠
					DrawBox(500, cursorY - 50, 600, cursorY + 50, GetColor(0, 0, 0), true);
					DrawBox(500, cursorY - 50, 600, cursorY + 50, GetColor(255, 255, 255), false);
					//個数

					DrawFormatString(530, cursorY - 8, GetColor(255, 255, 255), ("%d コ"), shopSelectItemNum);

					//アニメーション計算
					int upOffset = -(upArrowAnimTimer / 2);
					int downOffset = downArrowAnimTimer / 2;
					//色
					auto upColor = (upArrowAnimTimer > 0) ? GetColor(255, 255, 0) : GetColor(255, 255, 255);
					auto downColor = (downArrowAnimTimer > 0) ? GetColor(255, 255, 0) : GetColor(255, 255, 255);
					//矢印中心
					int arrowCenterX = 545 /* + GetDrawFormatStringWidth("%d", shopSelectItemNum) */;

					int upBaseY = cursorY - 22 + upOffset;
					DrawTriangle(arrowCenterX, upBaseY - 7, arrowCenterX - 6, upBaseY, arrowCenterX + 6, upBaseY, upColor, true);

					int downBaseY = cursorY + 22 + downOffset;
					DrawTriangle(arrowCenterX, downBaseY + 7, arrowCenterX - 6, downBaseY, arrowCenterX + 6, downBaseY, downColor, true);
					break;
				}

				case ShopMenuState::ShowMsg:
				{
					if (messageManager.GetIsActive() && !messageManager.IsEmpty())
					{
						int boxLeft = 170;
						int boxTop = 450;
						int boxRight = 750;
						int boxBottom = 550;
						int boxWidth = boxRight - boxLeft;

						DrawBox(170, 450, 750, 550, GetColor(255, 255, 255), false);
						//テキストの横幅
						std::string fullText = messageManager.GetFullDrawText();
						int textWidth = GetDrawStringWidth(fullText.c_str(), fullText.length());

						int drawX = boxLeft + (boxWidth - textWidth) / 2;
						int drawY = boxTop + (boxBottom - boxTop - GetFontSize()) / 2;

						DrawBox(boxLeft, boxTop, boxRight, boxBottom, GetColor(0, 0, 0), true);
						DrawBox(boxLeft, boxTop, boxRight, boxBottom, GetColor(255, 255, 255), false);
						DrawString(drawX, drawY, messageManager.GetCurrentDrawText().c_str(), GetColor(255, 255, 255));
					}
					break;
				}
			}
		}
	}
}

// FieldScene.cpp に実装（さっきラムダ式で書いた中身をここに書く！）
std::vector<std::string>& FieldScene::GetCurrentBag()
{
	switch (infoCursor)
	{
		case 0: return gameData->ownedWeapons;
		case 1: return gameData->ownedArmors;
		default: return gameData->ownedWeapons;
	}
}

void FieldScene::CheckPlayerMove()
{
	//キー入力による移動
	if (CheckHitKey(KEY_INPUT_LEFT))
	{
		playerX -= 3;
		isMoving = true;
	}
	if (CheckHitKey(KEY_INPUT_RIGHT))
	{
		playerX += 3;
		isMoving = true;
	}
	if (CheckHitKey(KEY_INPUT_UP))
	{
		playerY -= 3;
		isMoving = true;
	}
	if (CheckHitKey(KEY_INPUT_DOWN))
	{
		playerY += 3;
		isMoving = true;
	}
}

void FieldScene::DrawFieldMenu()
{
	if (fieldMenuStateStack.back() == MenuState::None)
	{
		return;
	}

	//フィールドメニュー共通描画
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 180);
	DrawBox(0, 0, 960, 640, GetColor(0, 0, 0), true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);//半透明を解除
	DrawBox(30, 30, 930, 610, GetColor(255, 255, 255), false);
	DrawFormatString(60, footerY + 20, GetColor(255, 255, 0), "所持金: %d G", gameData->gold);

	MenuState activeState = fieldMenuStateStack.back();
	bool isBlinkOn = ((GetNowCount() - cursorBlinkStartTime) / 500) % 2 == 0;

	for (const auto& state : fieldMenuStateStack)
	{
		bool showCursor = (state == activeState) ? isBlinkOn : true;
		switch (state)
		{
			case MenuState::Top:
			{
				int leftMenuY = 80;
				for (int i = 0;i < leftMenuItems.size();i++)
				{
					DrawFormatString(80, leftMenuY, GetColor(255, 255, 255), "%s", leftMenuItems[i].c_str());
					leftMenuY += 50;
				}

				if (showCursor)
				{
					int cursorY = 80 + menuCursor * 50;
					DrawFormatString(50, cursorY, GetColor(255, 255, 0), ">");
				}

				//経験値
				if (menuCursor == 3)
				{
					//見出し
					DrawFormatString(400, 70, GetColor(255, 255, 100), "【 パーティー成長・経験値レポート 】");
					DrawLine(250, 100, 930, 100, GetColor(150, 150, 150));

					std::vector<int> Exps = PlayerLevelDatabase::GetAll();
					int expY = 130;

					for (int i = 0; i < gameData->party.size(); i++)
					{
						Player& player = gameData->party[i];
						int currentLv = player.GetCurrentLevel();
						int currentExp = player.GetCurrentExp();

						//一行目
						DrawFormatString(260, expY, GetColor(255, 255, 255), "%s", player.GetName().c_str());
						DrawFormatString(380, expY, GetColor(200, 240, 255), "Lv.%2d", currentLv);

						//二行目
						//もし次のレベルがあるなら
						if (currentLv + 1 < Exps.size())
						{
							int nextLvExp = Exps[currentLv + 1];
							int needExp = nextLvExp - currentExp;
							DrawFormatString(280, expY + 30, GetColor(220, 220, 220), "経験値 : %4d / %4d EXP", currentExp, nextLvExp);
							DrawFormatString(580, expY + 30, GetColor(100, 255, 100), "次のレベルまで : あと %4d EXP", needExp);

							//三行目
							int barX = 280;
							int barY = expY + 55;
							int barWidth = 620;
							int barHeight = 12;

							int currentLvStartExp = Exps[currentLv];
							float progress = 0.0f;
							if (nextLvExp - currentLvStartExp > 0)
							{
								//プログレスバーを正規化
								progress = (float)(currentExp - currentLvStartExp) / (float)(nextLvExp - currentLvStartExp);
							}
							//念のためのクランプ
							if (progress > 1.0f)
							{
								progress = 1.0f;
							}
							if (progress < 0.0f)
							{
								progress = 0.0f;
							}

							// ゲージの背景（暗いグレーの枠）
							DrawBox(barX, barY, barX + barWidth, barY + barHeight, GetColor(60, 60, 60), TRUE);
							// ゲージの中身（明るい緑または黄色で溜まっている分だけ描画）
							int fillWidth = (int)(barWidth * progress);
							DrawBox(barX, barY, barX + fillWidth, barY + barHeight, GetColor(100, 220, 100), TRUE);
							// ゲージの白い枠線
							DrawBox(barX, barY, barX + barWidth, barY + barHeight, GetColor(200, 200, 200), FALSE);
						}
						else
						{//カンストなら
							DrawFormatString(280, expY + 30, GetColor(255, 200, 0), "経験値 : %d EXP   [ --- MASTER LEVEL --- ]", currentExp);

							// 金色のMAXゲージを描画
							DrawBox(280, expY + 55, 900, expY + 67, GetColor(255, 200, 0), TRUE);
							DrawBox(280, expY + 55, 900, expY + 67, GetColor(255, 255, 255), FALSE);
						}
						// 次のキャラの描画位置へ（1人あたり約95ピクセル使用）
						expY += 95;
					}
				}
				break;
			}

			case MenuState::Character:
			{
				//中央カラム（キャラリスト）&& 上段
				int yOffset = 80;
				for (int i = 0; i < gameData->party.size();i++)
				{
					Player& p = gameData->party[i];
					DrawFormatString(250, yOffset, GetColor(255, 255, 255), "%s: Lv%d HP %d/%d MP %d/%d",
						p.GetName().c_str(), p.GetCurrentLevel(), p.GetHP(), p.GetMaxHP(), p.GetMP(), p.GetMaxMP());

					if (showCursor)
					{
						int cursorY = 80 + charCursor * 50;
						DrawFormatString(220, cursorY, GetColor(255, 255, 0), ">");
					}
					yOffset += 50;
				}

				Player& target = gameData->party[charCursor];
				// ここでリストを作る！
				std::vector<EquipDrawInfo> equipList =
				{
					{ "武器", target.currentWeapon.name },
					{ "防具", target.currentArmor.name }
				};

				switch (menuCursor)
				{
					//装備の表示(上段
					case 0:
					{
						int equipY = 80;
						for (const EquipDrawInfo& eq : equipList)
						{
							DrawFormatString(600, equipY, GetColor(255, 255, 255), "%s: %s", eq.label.c_str(), eq.equipName.c_str());
							equipY += 50;
						}
						break;
					}
					
					//アイテム
					case 1:
					{
						//右上の空きスペースに、選択中キャラのミニステータスを描画！
						DrawMiniStatus(600, 75, target); // 座標は画面を見ながら微調整してください
						if (selectedItemBag == nullptr || (*selectedItemBag).empty())
						{
							DrawFormatString(250, 295, GetColor(150, 150, 150), "アイテムを持っていません");
						}
						else
						{
							int itemY = 295;
							if (selectedItemBag->empty())break;

							std::vector<MenuDisplayItem> displayItems;
							for (const auto& item : *selectedItemBag)
							{
								//intの個数をstd::to\stringで変換
								displayItems.push_back({ item.name,std::to_string(item.quantity) });
							}
							bool showBagCursor = (activeState == MenuState::ItemBag) ? isBlinkOn : false;
							DrawGridList(250, 300, displayItems, bagCursor, itemScrollOffset, MAX_VISIBLE_ITEMS, 2, showBagCursor);
						}
						break;
					}

					case 2:
					{
						// ★クイズ②：target の詳細なステータスを描画する！
						DrawFormatString(580, 80, GetColor(200, 240, 255), "【 %s のステータス 】", target.GetName().c_str());

						//一次的なステータス描画用データ箱をその場で作る
						struct StatInfo
						{
							std::string name;  //ステータス名
							int baseVal;       //素の数値
							int bonusVal;      //装備ボーナス
						};

						//描画したい順番にデータをリスト化する
						std::vector<StatInfo> stats
						{
							{ "ATK ", target.Character::GetStat(StatType::Attack), target.GetEquipBonus(StatType::Attack) },
							{ "DEF ", target.Character::GetStat(StatType::Defense), target.GetEquipBonus(StatType::Defense) },
							{ "SPD ", target.Character::GetStat(StatType::Speed), target.GetEquipBonus(StatType::Speed) },
							{ "INT ", target.Character::GetStat(StatType::MagicPower), target.GetEquipBonus(StatType::MagicPower) },
							{ "CRI ", target.Character::GetStat(StatType::Critical),target.GetEquipBonus(StatType::Critical) },
							{ "PEN ", target.Character::GetStat(StatType::Penetration),target.GetEquipBonus(StatType::Penetration) },
							{ "AVD ", target.Character::GetStat(StatType::Avoidance),target.GetEquipBonus(StatType::Avoidance) },
							{ "RES ", target.Character::GetStat(StatType::Resistance),target.GetEquipBonus(StatType::Resistance) }
						};

						int colOffset = 165;
						int rowOffset = 40;
						//最初のY座標
						int statY = 130;

						//ステータス描画ループ
						for (int i = 0;i < stats.size(); i++)
						{
							//描画列・行取得
							int row = i / 2;
							int col = i % 2;

							//基本ステータス描画
							DrawFormatString(600 + (col * colOffset), statY + (row * rowOffset), GetColor(255, 255, 255), "%s : %d", stats[i].name.c_str(), stats[i].baseVal);

							//ボーナスが1以上あれば緑色で描画
							if (stats[i].bonusVal > 0)
							{
								DrawFormatString(700 + (col * colOffset), statY + (row * rowOffset), GetColor(100, 255, 100), "+%d", stats[i].bonusVal);
							}
						}
						// 装備描画（case 2 の break; の直前に戻す）
						int equipY = 300;
						for (const EquipDrawInfo& eq : equipList)
						{
							DrawFormatString(600, equipY, GetColor(255, 255, 255), "%s: %s", eq.label.c_str(), eq.equipName.c_str());
							equipY += 40;
						}
						break;
					}
				}
				break;
			}

			case MenuState::info:
			{
				if (showCursor)
				{
					int cursorY = 80 + infoCursor * 50;
					DrawFormatString(570, cursorY, GetColor(255, 255, 0), ">");
				}

				std::vector<std::string>& currentBag = GetCurrentBag();
				int bagY = 300;
				//もし袋が空なら
				if (currentBag.empty())
				{
					DrawFormatString(250, bagY, GetColor(150, 150, 150), "袋に装備品がありません");
				}
				else
				{
					// 装備袋の中身を描画用リスト（MenuDisplayItem）に変換
					std::vector<MenuDisplayItem> displayEquips;
					for (const auto& equipName : currentBag)
					{
						displayEquips.push_back({ equipName, "" });
					}
					// ★ infoの時はカーソル非表示、EquipBagが最前面の時だけ点滅させる
					bool showBagCursor = (activeState == MenuState::EquipBag) ? isBlinkOn : false;
					DrawGridList(250, 300, displayEquips, bagCursor, equipScrollOffset, 5, 1, showBagCursor);
				}
				break;
			}

			case MenuState::EquipBag:
			{
				//infoCursorが0なら武器1なら防具袋参照
				std::vector<std::string>& currentBag = GetCurrentBag();
				Player& target = gameData->party[charCursor]; // ★ これを追加
				if (currentBag.empty())
				{
					break;
				}
				//素テータス+装備分の計算

				//今カーソルが合っているアイテムの名前
				std::string hoverdItemName = currentBag[bagCursor];

				//今カーソルがあっている(次の装備)アイテムの装備データ取得
				Equipment nextEquip;
				switch (infoCursor)
				{
					case 0: //武器
						nextEquip = EquipDatabase::Get(EquipType::Weapon, hoverdItemName);
						break;
					case 1://防具
						nextEquip = EquipDatabase::Get(EquipType::Armor, hoverdItemName);
						break;
				}

				//描画用リストに詰める
				struct CompareInfo
				{
					std::string name;
					int cur;
					int pred;
				};

				// 2. 比較リストの作成（★予測関数を使うから変数pAtkなどは一切不要！）
				std::vector<CompareInfo> compList =
				{
					{ "ATK ", target.GetStat(StatType::Attack), target.GetPredictedStat(StatType::Attack, nextEquip) },
					{ "DEF ", target.GetStat(StatType::Defense), target.GetPredictedStat(StatType::Defense, nextEquip) },
					{ "SPD ", target.GetStat(StatType::Speed), target.GetPredictedStat(StatType::Speed, nextEquip) },
					{ "INT ", target.GetStat(StatType::MagicPower), target.GetPredictedStat(StatType::MagicPower, nextEquip) },
					{ "CRIT", target.GetStat(StatType::Critical), target.GetPredictedStat(StatType::Critical, nextEquip) },
					{ "PEN ", target.GetStat(StatType::Penetration), target.GetPredictedStat(StatType::Penetration, nextEquip) },
					{ "AVD ", target.GetStat(StatType::Avoidance), target.GetPredictedStat(StatType::Avoidance, nextEquip) },
					{ "RES ", target.GetStat(StatType::Resistance), target.GetPredictedStat(StatType::Resistance, nextEquip) }
				};

				//1セットの処理をループで回す
				int x = 600;
				int xOffset = 175;
				int y = 300;
				for (int i = 0;i < compList.size();i++)
				{
					//行列の判定
					int row = i / 2;//0~3
					int col = i % 2;//0,1
					//色の判定
					unsigned int color = GetColor(255, 255, 255);
					if (compList[i].pred > compList[i].cur)
					{
						color = GetColor(100, 255, 100);
					}
					else if (compList[i].pred < compList[i].cur)
					{
						color = GetColor(255, 100, 100);
					}

					//描画
					//%nd（nは整数とする）でn文字分のスペース確保&&右詰め表示
					DrawFormatString(x + (xOffset * col), y + (50 * row), GetColor(255, 255, 255), "%s: %3d >", compList[i].name.c_str(), compList[i].cur);
					DrawFormatString(705 + (xOffset * col), y + (50 * row), color, "%3d", compList[i].pred);
				}

				//装備だけの計算

				//装備単体のステータス比較リストを作成
				struct ItemStatInfo
				{
					std::string name;
					int currentVal;
					int nextVal;
				};

				// 今装備しているものを取り出す
				Equipment currentEquip = (nextEquip.type == EquipType::Weapon) ? target.currentWeapon : target.currentArmor;

				std::vector<ItemStatInfo> itemStats =
				{
					{ "ATK ", currentEquip.GetBonus(StatType::Attack), nextEquip.GetBonus(StatType::Attack) },
					{ "DEF ", currentEquip.GetBonus(StatType::Defense), nextEquip.GetBonus(StatType::Defense) },
					{ "SPD ", currentEquip.GetBonus(StatType::Speed), nextEquip.GetBonus(StatType::Speed) },
					{ "INT ", currentEquip.GetBonus(StatType::MagicPower), nextEquip.GetBonus(StatType::MagicPower) },
					{ "CRIT", currentEquip.GetBonus(StatType::Critical), nextEquip.GetBonus(StatType::Critical) },
					{ "PEN ", currentEquip.GetBonus(StatType::Penetration), nextEquip.GetBonus(StatType::Penetration) },
					{ "AVD ", currentEquip.GetBonus(StatType::Avoidance), nextEquip.GetBonus(StatType::Avoidance) },
					{ "RES ", currentEquip.GetBonus(StatType::Resistance), nextEquip.GetBonus(StatType::Resistance) }
				};

				//描画
				int itemStatX = 600;
				int itemXOffset = 175;
				int itemStatY = 490;
				int itemYOffset = 30;
				int infoX = 250; // 中央下エリアの左端
				int infoY = 500; // 描画開始のY座標
				// ① エリアを区切るセパレーター（境界線）を引く
				DrawLine(250, 480, 930, 480, GetColor(150, 150, 150));
				// ② セクション見出し（何のための数値かを明示！）
				DrawFormatString(infoX, infoY, GetColor(255, 255, 100), "【 単体ステータス比較 】");
				// ③ 現在装備しているアイテム（少し右にインデントして、落ち着いた色で表示）
				// ※ currentEquipName は現在装備中の名前が入る変数に置き換えてください
				DrawFormatString(infoX + 15, infoY + 30, GetColor(200, 200, 200), "現在 : %s", currentEquip.name.c_str());
				// ④ 視線誘導の矢印（アクセントカラーの水色などで目立たせる！）
				DrawFormatString(infoX + 100, infoY + 55, GetColor(100, 200, 255), "▼");
				// ⑤ 変更候補のアイテム（カーソルが合っている装備。注目させるために明るい緑や黄色で！）
				// ※ candidateEquipName はカーソルが指している名前が入る変数に置き換えてください
				DrawFormatString(infoX + 15, infoY + 80, GetColor(100, 255, 100), "候補 : %s", nextEquip.name.c_str());
				for (int i = 0;i < itemStats.size();i++)
				{
					//両方0じゃなければ表示する
					if (itemStats[i].currentVal != 0 || itemStats[i].nextVal != 0)
					{
						//行列判定
						int row = i / 2;
						int col = i % 2;
						// 色の判定（さっきと全く同じ！）
						unsigned int color = GetColor(255, 255, 255);
						if (itemStats[i].nextVal > itemStats[i].currentVal) color = GetColor(100, 255, 100);
						else if (itemStats[i].nextVal < itemStats[i].currentVal) color = GetColor(255, 100, 100);

						// 描画
						//装備固有ステータス
						//%nd（nは整数とする）でn文字分のスペース確保&&右詰め表示
						DrawFormatString(itemStatX + (itemXOffset * col), itemStatY + (itemYOffset * row), GetColor(200, 200, 255), "%s: %3d > ", itemStats[i].name.c_str(), itemStats[i].currentVal);
						DrawFormatString(705 + (itemXOffset * col), itemStatY + (itemYOffset * row), color, "%3d", itemStats[i].nextVal);
					}
				}

				break;
			}

			case MenuState::ItemBag:
			{
				// i の代わりに bagCursor を直接指定して名前を取得！
				std::string targetItemName = (*selectedItemBag)[bagCursor].name;
				ItemData targetItem = ItemDatabase::Get(targetItemName);

				// ① 【演出】説明文エリアの背景に、半透明の黒い座布団（ボックス）を敷く
				SetDrawBlendMode(DX_BLENDMODE_ALPHA, 150); // 透明度(0~255)
				DrawBox(240, 520, 900, 570, GetColor(0, 0, 0), TRUE); // 塗りつぶし四角形
				SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0); // 透明度を元に戻す

				// ② 【演出】アイテムの種類によって「タグ」の色を変える（例）
				unsigned int tagColor = GetColor(200, 200, 200); // デフォルトはグレー
				std::string typeName = "アイテム";

				if (targetItem.type == ItemType::Heal)
				{
					tagColor = GetColor(150, 255, 150); // 回復は緑
					typeName = " 回 復 ";
				}
				else if (targetItem.type == ItemType::StatUp)
				{
					tagColor = GetColor(255, 200, 100); // 強化はオレンジ
					typeName = " 強 化 ";
				}
				// ③ 見出しタグを描画
				DrawFormatString(250, 535, tagColor, "【%s】", typeName.c_str());
				// ④ 説明文を、少し右にズラして、落ち着いた色で描画
				DrawFormatString(350, 535, GetColor(220, 220, 220), "%s", targetItem.description.c_str());
				break;
			}

			case MenuState::ShowMsg:
			{
				if (messageManager.GetIsActive() && !messageManager.IsEmpty())
				{
					int boxLeft = 170;
					int boxTop = 450;
					int boxRight = 750;
					int boxBottom = 550;
					int boxWidth = boxRight - boxLeft;

					DrawBox(170, 450, 750, 550, GetColor(255, 255, 255), false);
					//テキストの横幅
					std::string fullText = messageManager.GetFullDrawText();
					int textWidth = GetDrawStringWidth(fullText.c_str(), fullText.length());

					int drawX = boxLeft + (boxWidth - textWidth) / 2;
					int drawY = boxTop + (boxBottom - boxTop - GetFontSize()) / 2;

					DrawBox(boxLeft, boxTop, boxRight, boxBottom, GetColor(0, 0, 0), true);
					DrawBox(boxLeft, boxTop, boxRight, boxBottom, GetColor(255, 255, 255), false);
					DrawString(drawX, drawY, messageManager.GetCurrentDrawText().c_str(), GetColor(255, 255, 255));
				}
				break;
			}
		}
	}

	//下段
	if (fieldMenuStateStack.size() > 2 && menuCursor != 3)
	{
		//上段と中段を沸ける区切り線を書く
		DrawLine(230, 280, 900, 280, GetColor(150, 150, 150));
		//中段と下段を分ける区切り線を引く
		DrawLine(230, footerY, 900, footerY, GetColor(150, 150, 150));
	}
	DrawLine(50, footerY, 190, footerY, GetColor(150, 150, 150));

}

void FieldScene::DrawGridList(int startX,
	int startY,
	const std::vector<MenuDisplayItem>& displayList,
	int cursorIndex,
	int scrollOffset,
	int maxVisible,
	int numColumns,
	bool showCursor,
	int colWidth,
	int rowHeight)
{
	if (displayList.empty())
	{
		DrawFormatString(startX, startY, GetColor(255, 255, 255), "持ち物を持っていません");
		return;
	}

	// スクロール位置から、最大表示数までループ
	for (int i = scrollOffset; i < displayList.size() && i < scrollOffset + maxVisible; i++)
	{
		// ★ N列に対応した行列計算の魔法！
		int row = (i - scrollOffset) / numColumns;
		int col = (i - scrollOffset) % numColumns;

		// X座標・Y座標の計算
		int drawX = startX + (col * colWidth);
		int drawY = startY + (row * rowHeight);

		// アイテム名（左テキスト）の描画
		DrawFormatString(drawX, drawY, GetColor(255, 255, 255), "%s", displayList[i].leftText.c_str());

		// 右テキスト（個数や装備マークなど）がある場合のみ描画
		if (!displayList[i].rightText.empty())
		{
			// 列幅の少し手前（右側）に描画
			DrawFormatString(drawX + (colWidth - 50), drawY, GetColor(255, 255, 255), "%s", displayList[i].rightText.c_str());
		}

		// ★ カーソルの描画制御
		// 「カーソル表示OK（showCursor == true）」かつ「今のインデックスがカーソル位置」の時だけ描画！
		if (showCursor && cursorIndex == i)
		{
			DrawFormatString(drawX - 30, drawY, GetColor(255, 255, 0), ">");
		}
	}
}

void FieldScene::DrawGridList(int startX,
	int startY,
	const std::vector<Player>& displayList,
	int cursorIndex,
	int scrollOffset,
	int maxVisible,
	int numColumns,
	bool showCursor,
	int colWidth,
	int rowHeight)
{
	std::vector<MenuDisplayItem> playerList;
	for (const auto& p : displayList)
	{
		MenuDisplayItem m = { p.GetName() };
		playerList.push_back(m);
	}

	DrawGridList(startX, startY, playerList, cursorIndex, scrollOffset, maxVisible, numColumns, showCursor, colWidth, rowHeight);
}

void FieldScene::DrawGridList(int startX,
	int startY,
	const std::vector<InventoryItem>& displayList,
	int cursorIndex,
	int scrollOffset,
	int maxVisible,
	int numColumns,
	bool showCursor,
	int colWidth,
	int rowHeight)
{
	std::vector<MenuDisplayItem> inventoryItemList;
	std::string rightText = "";
	for (const auto& p : displayList)
	{
		int price = ItemDatabase::Get(p.name).sellPrice;
		if (price == -1)
		{
			rightText = "売れない";
		}
		else
		{
			rightText = std::to_string(p.quantity) + "個 " + std::to_string(price) + "ゴールド";
		}
		inventoryItemList.push_back({ p.name, rightText });
	}

	DrawGridList(startX, startY, inventoryItemList, cursorIndex, scrollOffset, maxVisible, numColumns, showCursor, colWidth, rowHeight);
}

//アイテムバッグ用右上表示ミニステータス
void FieldScene::DrawMiniStatus(int startX, int startY, const Player& targetPlayer)
{
	// 描画する順番の定義
	StatType drawTypes[] =
	{
		StatType::Attack, StatType::Defense,
		StatType::Speed, StatType::MagicPower,
		StatType::Critical, StatType::Penetration,
		StatType::Avoidance, StatType::Resistance
	};

	// 3文字で揃えると綺麗です
	std::string drawNames[] =
	{
		"ATK", "DEF", "SPD", "INT",
		"CRI", "PEN", "AVD", "RES"
	};

	//要素数が実行中に絶対的に不変なため、std::vectorではなく生配列を使用

	// 8つのステータスを2列でループ描画
	for (int i = 0; i < 8; i++)
	{
		int row = i / 2; // 0〜3行目
		int col = i % 2; // 0(左) or 1(右)

		int statValue = targetPlayer.GetStat(drawTypes[i]);

		// X座標は 列(col)に応じて120ピクセルずつズラす、Y座標は 行(row)に応じて30ピクセルずつズラす
		int drawX = startX + (col * 175);
		int drawY = startY + (row * 50);

		// 魔法のフォーマット %3d を使って美しく描画！
		DrawFormatString(drawX, drawY, GetColor(255, 255, 255), "%s : %3d", drawNames[i].c_str(), statValue);
	}
}

void FieldScene::CheckIsHoverOnFacility()
{
	fInfo.Reset();
	for (const auto& facility : townFacilities)
	{
		if (facility.Contains(playerX, playerY) && gameData->currentMap.facility == FacilityType::None)
		{
			fInfo.isHoverOnFacility = true;
			fInfo.containFacilityName = facility.name;
			break;
		}
	}
}

void FieldScene::MoveToFacility(std::string facilityName)
{
	for (const auto& a : townFacilities)
	{
		if (a.name == facilityName)
		{
			gameData->currentMap.facility = a.facilityType;
			playerX = facilityPlayerX;
			playerY = facilityPlayerY;
			break;
		}
	}
}

void FieldScene::DrawFacilities()
{
	for (auto& facility : townFacilities)
	{
		DrawCircle(facility.centerX, facility.centerY, facility.offset, GetColor(255, 255, 255), false);
		auto strWid = GetDrawStringWidth(facility.name.c_str(), facility.name.length());
		auto strHei = GetFontSize();
		DrawFormatString(facility.centerX - strWid / 2, facility.centerY - strHei / 2, GetColor(255, 255, 255), facility.name.c_str());
	}
}

void FieldScene::UseInn()
{
	if (gameData->gold >= innCost)
	{
		gameData->gold -= innCost;

		for (Player& player : gameData->party)
		{
			player.Revive();
		}
		//回復した旨の処理
	}
}

void FieldScene::BackToTown()
{
	auto currentFacility = gameData->currentMap.facility;
	for (const auto& facility : townFacilities)
	{
		if (facility.facilityType == currentFacility)
		{
			gameData->currentMap.facility = FacilityType::None;
			playerX = facility.centerX;
			playerY = facility.centerY + 50;
			break;
		}
	}
}

Facility FieldScene::GetFacilityInfo(std::string facilityName)
{
	for (const auto& facility : townFacilities)
	{
		if (facility.name == facilityName)
		{
			return facility;
		}
	}
	Facility a { .name = "なし" };
	return a;
}

//カーソルの上下のみ（二列グリッド未対応）
void FieldScene::UpdateShopMenuCursor(int& menuCursor, int menuSize, bool lastKeyInput)
{
	if (CheckHitKey(KEY_INPUT_X) && !lastKeyInput)
	{
		shopStateStack.pop_back();
	}
	if (CheckHitKey(KEY_INPUT_DOWN) && !lastKeyInput)
	{
		menuCursor++;
		cursorBlinkStartTime = GetNowCount();
		if (menuCursor > menuSize - 1)
		{
			menuCursor = 0;
		}
	}
	if (CheckHitKey(KEY_INPUT_UP) && !lastKeyInput)
	{
		menuCursor--;
		cursorBlinkStartTime = GetNowCount();
		if (menuCursor < 0)
		{
			menuCursor = menuSize - 1;
		}
	}
}

void FieldScene::UpdateFieldMenuCursor(int& menuCursor, int menuSize, bool lastKeyInput)
{
	if (CheckHitKey(KEY_INPUT_X) && !lastKeyInput)
	{
		fieldMenuStateStack.pop_back();
		if (fieldMenuStateStack.back() == MenuState::None)
		{
			currentState = FieldState::Normal;
		}
	}
	if (CheckHitKey(KEY_INPUT_DOWN) && !lastKeyInput)
	{
		menuCursor++;
		cursorBlinkStartTime = GetNowCount();
		if (menuCursor > menuSize - 1)
		{
			menuCursor = 0;
		}
	}
	if (CheckHitKey(KEY_INPUT_UP) && !lastKeyInput)
	{
		menuCursor--;
		cursorBlinkStartTime = GetNowCount();
		if (menuCursor < 0)
		{
			menuCursor = menuSize - 1;
		}
	}

}
void FieldScene::Finalize() {}