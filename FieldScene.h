#pragma once
#include "Scene.h"
#include "GameDefines.h"
#include "GameData.h"
#include "UIManager.h"

//メニューの階層をあらわす状態
enum class MenuState
{
	Top,
	Character,
	info,
	EquipBag,
	ItemBag,
	ShowMsg,
	None
};

//ショップのメニューの階層
enum class ShopMenuState
{
	Top,
	List,
	ItemNum,
	Character,
	ShowMsg,
	None
};

//メニュー画面に表示するアイテム袋内二列描画、テキストだけを持たせる専用構造体
struct MenuDisplayItem
{
	std::string leftText;//アイテム名など
	std::string rightText;//個数や装備中マークなど
};

//施設 円で描画する
struct Facility
{
	std::string name;
	MapType mapType;
	FacilityType facilityType;
	int centerX;
	int centerY;
	int offset;
	bool Contains(int x, int y) const
	{
		return (centerX- offset <= x && x <= centerX + offset) && (centerY - offset <= y && y <= centerY + offset);
	}
};

//プレイヤーが被っている施設の情報
struct PlayerContainsFacilityInfo
{
	bool isHoverOnFacility = false;//Map::Town用各種施設にプレイヤーが被っているかどうか
	std::string containFacilityName;
	void Reset()
	{
		isHoverOnFacility = false;
		containFacilityName = "";
	}
};

// 【関数の最初の方で宣言しておく】
//メニューでの装備描画用構造体
struct EquipDrawInfo
{
	std::string label;     //装備の種類(武器、防具など)
	std::string equipName; //装備名
};

class FieldScene : public Scene
{
private:
	GameData* gameData;//その構造体を持つ変数のポインタ。やってることはいつもと変わらない
	UIText messageManager { true };
	//フィールドの中でのシーン遷移
	FieldState currentState;

	ShopMenuState currentShopMenuState;

	bool isMoving;//今のフレームで歩いたかどうか
	int lastKeyInput;
	bool oldKeyM;
	//フィールド専用の変数
	int playerX;
	int playerY;
	int windowWidth;//画面端判定用

	//宿屋定数
	int innCost = 10;

	//各種施設内変数
	int facilityPlayerX = 500;
	int facilityPlayerY = 550;

	//各種定数
	int townInnX = 300;
	int townInnY = 400;
	int facilityOffset = 30;//円で描画する想定

	std::vector<Facility> townFacilities = 
	{
		{ "INN", MapType::Town, FacilityType::INN, townInnX, townInnY, facilityOffset },
		{ "SHOP", MapType::Town, FacilityType::ItemShop, 500, 250, facilityOffset }
	};

	PlayerContainsFacilityInfo fInfo;

	int facilityExitY = 600;//施設共通出口

	bool isNearInnCounter = false;
	bool isNearItemShopCounter = false;

	//フィールドメニュー用変数

	//左カラムの要素の配列
	std::vector<std::string> leftMenuItems = { "そうび", "アイテム", "ステータス", "けいけんち" };
	//左カラムのカーソル
	int menuCursor;
	//中央カラムのカーソル
	int charCursor;
	//右カラムのカーソル
	int infoCursor;
	//中段中央カラム
	int bagCursor;
	//MenuState currentMenuState;
	std::vector<MenuState> fieldMenuStateStack;
	int footerY = 480;

	//メニュー装備用　なんの装備袋を開いているか取得
	std::vector<std::string>& GetCurrentBag();
	//戦闘に突入したかをmainへ伝えるフラグ
	bool isBattleTriggered;

	//メニュー、アイテムリストスクロール用
	//スクロール位置記憶変数 2列にしたのでこれは常に描画するリストの左上を指す
	int itemScrollOffset = 0;
	int equipScrollOffset = 0;
	//描画可能最大アイテム数
	const int MAX_VISIBLE_ITEMS = 10;//5行×2列
	const int MAX_VISIBLE_EQUIPS = 5;

	int shopMenuTopCursor;

	int cursorBlinkStartTime;
	std::vector<MenuDisplayItem> shopTopMenuItems = 
	{
		{ "買う", "" },
		{ "売る", "" },
		{ "戻る", "" }
	};

	bool isinShopMenuTop;
	bool isInShopMenuList;
	bool isInShopMenuCharacter;
	bool isInShopMenuItemNum;
	bool isBuy;
	bool isLackMoneyToBuy = false;
	//売る時の

	int shopTopMenuX = 850;
	int shopTopMenuY = 70;
	
	int shopMenuListCursor = 0;
	int shopMenuCharacterCursor = 0;
	int shopMenuScrollOffset;
	int shopMenuMaxVisivle = 10;//リストの表示上限
	int shopSelectItemMaxNum = 99;
	int shopSelectItemNum = 1;

	int upArrowAnimTimer = 0;
	int downArrowAnimTimer = 0;
	int arrowAnimSec = 10;

	std::vector<InventoryItem>* selectedItemBag;
	std::vector<MenuDisplayItem> townShopItems =
	{
		GetDispItemInfo("やくそう"),
		GetDispItemInfo("上やくそう"),
		GetDispItemInfo("超やくそう")
	};

	//ショップメニューの履歴のスタック
	std::vector<ShopMenuState> shopStateStack;

	void CheckPlayerMove();
	//リスト描画
	void DrawGridList(int startX, int startY, const std::vector<MenuDisplayItem>& displayList,
		int cursorIndex, int scrollOffset, int maxVisible,
		int numColumns, bool showCursor = true, int colWidth = 300, int rowHeight = 40);

	void DrawGridList(int startX, int startY, const std::vector<Player>& displayList,
		int cursorIndex, int scrollOffset, int maxVisible,
		int numColumns, bool showCursor = true, int colWidth = 300, int rowHeight = 40);

	void DrawGridList(int startX, int startY, const std::vector<InventoryItem>& displayList,
		int cursorIndex, int scrollOffset, int maxVisible,
		int numColumns, bool showCursor = true, int colWidth = 300, int rowHeight = 40);
	//ステータス描画
	void DrawMiniStatus(int startX, int startY, const Player& targetPlayer);
	//施設に被っているか
	void CheckIsHoverOnFacility();
	//施設描画
	void DrawFacilities();
	//宿屋を使う
	void UseInn();
	void BackToTown();

	void UpdateShopMenuCursor(int& menuCursor, int menuCount, bool lastKeyInput);
	void UpdateFieldMenuCursor(int& menuCursor, int menuCount, bool lastKeyInput);
	void DrawFieldMenu();
	Facility GetFacilityInfo(std::string facilityName);

public:
	//コンストラクタでポインタを受け取る
	FieldScene(GameData* pGameData);
	~FieldScene() override;

	void Initialize() override;
	void Update() override;
	void Draw() override;
	void Finalize() override;

	MenuDisplayItem GetDispItemInfo(std::string itemName)
	{
		ItemData itemData = ItemDatabase::Get(itemName);
		MenuDisplayItem item = { itemData.name, std::to_string(itemData.shopPrice) + "ゴールド" };
		return item;
	}

	//mainが戦闘開始したかを確認するための関数
	bool GetIsBattleTriggered() const
	{
		return isBattleTriggered;
	}

	void MoveToFacility(std::string facilityName);
	//バトル開始フラグのセット
	void SetIsBattleTriggered(bool flag) { isBattleTriggered = flag; }
};
