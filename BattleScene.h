#pragma once
#include "GameData.h"
#include "Scene.h"
#include "ResultScene.h"
#include "Player.h"
#include "Enemy.h"
#include "UIManager.h"
#include "Utils.h"
#include "EnemyAI.h"
#include <vector>
#include <string>
#include <map>
#include <memory>
// 戦闘のステートを定義
enum class BattleState
{
    Start,
    PlayerTurn,
    MagicSelect,
    TargetSelect,
    ItemSelect,
    EnemyTurn,
    MessageWait,
    CheckAlive,
    Victory,
    Defeat,
    Escape
};

// 次が誰のターンか決める
enum class CharacterType
{
    Player,
    Enemy
};


//mainの最初にあった構造体をここに移動
struct TurnActor
{//行動順リストにのっける人の情報
    CharacterType type;//味方か敵か
    int index;//何番目か
    int speed;
};

//プレイヤーの選択コマンド
enum class CommandType
{
    Attack,
    Magic,
    Item,
    Defend,
    Escape
};

struct CommandInfo
{
    CommandType type; //ID保管庫
    std::string name; //日本語名保管庫
};

struct BattleEnemy
{
    Enemy enemy;
    std::unique_ptr<EnemyAI> ai;
};

class BattleScene : public Scene
{
private:
    //クラスインスタンス宣言
    GameData* gameData;
    UIText messageManager{ true };
    UIText guideText{ true };

    bool isCurrentBattleBoss;//今回の戦闘がボス戦だったかどうか
    //mainから引っ越してくる変数たち
    //最初の状態は戦闘開始
    BattleState currentState;

    std::vector<BattleEnemy> enemies; //敵たち
    //敵画像
    int slimeImg;
    int goblinImg;
    int lastBossImg;
    //敵画像辞書
    std::map<std::string, int> enemyImages;

    BattleState nextStateAfterMessage = BattleState::CheckAlive;

    int drawY;
    int targetIndex;
    int activePlayerIndex;
    int activeEnemyIndex;
    int selectedMagicIndex;
    int selectedItemIndex;
    int commandCursorIndex;
    std::vector<TurnActor> turnOrder;//行動順リスト
    bool isTargetingParty;//味方をターゲットしているか
    CommandType selectedCommand;
    int currentTurnIndex;

    std::vector<CommandInfo> Command;
    // 蘇生アイテム選択中かどうかを判定
    bool selectDead = false;

    //キー入力、画面サイズ
    int lastKeyInput;
    int windowWidth;
    int windowHeight;

    bool isBattleFinished;
    ResultType currentResult;

    //プールから指定した数だけ敵をランダムに生み出しABCをつけて整列する関数
    void GenerateRandomEnemies(const std::vector<Enemy>& pool, int spawnCount);
    //生きてるor死んでるキャラのインデックス配列
    std::vector<int> GetTargetIndices(bool targetParty, bool targetDead = false);
    std::vector<Character*> GetTargetCharacters(bool targetParty, bool targetDead = false);
public:
    BattleScene(GameData* pGameData);
    ~BattleScene() override;

    void Initialize() override;
    void Update() override;
    void Draw() override;
    void Finalize() override;

    bool GetIsCurrentBattleBoss() const { return isCurrentBattleBoss; }
    ResultType GetResultType() { return currentResult; }
    bool GetIsFinished() const { return isBattleFinished; }
    void UseItemAction(Character& actor, std::vector<Character*>& targetList, const ItemData& item);
    void ShowMessageAndGoto(const std::string& msg, BattleState nextState);
    void ShowMessagesAndGoto(const std::vector<std::string>& msgs, BattleState nextState);
    void AdvanceTurnWithMessage(const std::string& msg);
    void AdvanceTurnWithMessages(const std::vector<std::string>& msgs);
    void ChangeState(BattleState nextState);
    void NotifyBattleEvent(const BattleEvent& ev);
};