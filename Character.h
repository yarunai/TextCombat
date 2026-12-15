#pragma once
#include"Items.h"
#include<string>
#include<vector>
#include<map>

enum class SpellType {//魔法のタイプ
    Attack,
    Heal,
    Buff,
    Debuff,
    None
};

enum class TargetRange {
    Single,
    All,
    None
};

//ステータス名の翻訳関数
inline std::string GetStatName(StatType type) {
    switch (type) {
    case StatType::Attack:  return "攻撃力";
    case StatType::Defense: return "防御力";
    case StatType::Speed:   return "素早さ";
    case StatType::MagicPower: return"魔法力";
    case StatType::Critical: return"会心力";
    case StatType::Penetration: return"貫通力";
    case StatType::Avoidance: return"回避力";
    case StatType::Resistance: return"抵抗力";
    default:                return "ステータス";
    }
}
struct MagicSpell {
    std::string name;
    int mpCost;
    int basePower;
    SpellType type;
    TargetRange range;
    StatType targetStat;
    int buffLastTurn;
};

struct StatusEffect {
    StatType type;       //どのステータスが
    int amount;          //どのくらい変化して
    int remainingTurns;  //あと何ターン続くか
};

//全てのキャラクターの基底クラス
class Character {
protected:
    int hp;
    int mp;   
    bool IsDefend;

    //ステータス一覧
    std::map<StatType, int> stats;
    //ステータス保管用
    std::map<StatType, int> backupStats;
    

    std::vector<MagicSpell> magicSpells;
    std::vector<StatusEffect> activeBuffs;
public:
    //敵ランダム選ぶとき名前を書き換える関係上publicに移動
    std::string name;
    std::string baseName;

    //コンストラクタ 生み出されるとき
    //bool型は直接入れるから初期化リストで直接入れる
    Character(std::string chName, int chHp, int chMp, int chAttack, int chmgPower, int chDef, int chSpeed, int chPen, int chRes, int chCrit, int chAvd);
    //コンストラクタは関数のようなイメージ
    //:の後に書くと生まれた瞬間処理が行なわれる（代入される）{}は追加処理
    //仮想デストラクタ　オブジェクトが死ぬとき
    virtual ~Character();//virtualは親クラスだけじゃなくて継承先の子クラス独自の変数とかもを見てって合図

    //ゲッター関数
    virtual int GetStat(StatType type) const;
    
    int GetHP() const;
    int GetMaxHP() const;
    int GetMP() const;
    int GetMaxMP() const;
    const std::string GetName() const;
    std::vector<MagicSpell> GetSpells() const;

    void StartDefending();//防御の構えをとる関数
    void StopDefending();
    //virtualは子クラスでいじれるみたいな合図
    //ダメージを受ける処理
    virtual int TakeDamage(int damageValue);//呼び出し側で戻り値を無視できる
    //新しい魔法を追加する関数
    virtual void LearnSpell(MagicSpell newSpell);
    //攻撃を与える
    int Attack(Character& target);

    //攻撃魔法を使う処理
    //引数二つで呼ぶと勝手にtrueに
    virtual int CastMagic(Character& target, MagicSpell spell, bool isConsumeMP = true);
    //回復魔法
    virtual std::pair<int,int> HealHPMP(int healHPAmount,int healMPAmpunt);
    //バフ適用（配列に突っ込む）
    virtual void ApplyBuff(StatType type, int amount, int turn);
    //バフの更新
    void UpdateBuffs();
    //バフの初期化
    void ClearBuffs();
    //名前取得
    std::string GetBaseName() const { return baseName; }
    //初期化用のHPフル回復、あるいはベホマ用
    void Revive();
    bool IsDead() const;
    //ステータス上昇アイテムによる素テータス上昇用関数
    void IncreaseStat(StatType type, int amount);

    //全ステシャッフル関数
    void SetBaseStat(StatType type, int value);

    //ステータスをシャッフルした後の後処理用関数
    void BackUpStatsForBattle();
    void RestoreStatsAfterBattle();

    void ClampHPMP();
};
