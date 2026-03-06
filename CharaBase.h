#pragma once
#include "Object.h"  // GameObjectを継承
#include "Model01.h"
#include "DxLib.h"
#include <string>

class Field;

enum class PlayerDeathState
{
    None,
    AnimPlaying,
    FadeOut,
    Finished
};

//----------------------------------------------------------------------
// キャラクターの共通基底クラス
//----------------------------------------------------------------------
class CharaBase : public GameObject
{
protected:      // protected　＝　継承先でも使える変数

   
    ///--- モデル関連 ---///
    Model01  PSwordsman;    // 見た目専用

    ///--- Filed関連 ---///
    Field* m_field;	        // フィールド参照（地面取得用）


    ///--- State変数 ---///
    int m_state; 
    bool m_isDead;           // 死亡フラグ
    
    ///--- 物理・移動・接地変数 ---///
    float m_velocityY;      // Y方向速度（落下・ジャンプ用）
    float m_gravity;         // 重力
    bool m_isGround;         // 接地判定// 状態ID（Idle, Walk, Attack など）
    float Lerp(float a, float b, float t);

    float m_groundMargin;    // 接地用マージン
    bool m_hitWall;

    ///--- HP変数 ---///
    int m_currenthp;         // 現在のHP
    int m_maxHp;             // 最大HP

    // 無敵
    bool m_isInvincible;     // 無敵中フラグ
    int  m_invincibleTimer;  // 無敵残り時間（フレーム）

    //--- SP(スキルポイント)変数 ---///
    int   m_currentsp;       // 現在のSP
    int   m_maxSp;           // 最大SP
    float m_spRegen;         // 毎フレーム自然回復量
    bool  m_isUseSP;         // SPを使った瞬間用

    int m_spRegenInterval;    // SP回復間隔（フレーム数）
    int m_spRegenCounter;     // カウンター

    ///--- ノックバック変数 ---///
    bool   m_isKnockback;   // ノックバック中フラグ
    VECTOR m_knockDir;      // ノックバック方向
    float  m_knockPower;    // ノックバックの強さ
    float  m_knockTimer;    // ノックバックの持続フレーム数

    ///--- クールダウンの変数 ---///
    float m_coolDownTime;	// クールダウンの時間

   
    ///--- 演出変数 ---///
    // 点滅
    bool m_isBlink;		// 被弾時の点滅フラグ
    int m_blinkCount;	// 点滅フレームカウント

    // フェード
    bool  m_isFading;
    float m_alpha;
    float m_fadeSpeed;

    /// 接地共通処理（足先Yを渡す）
    void CheckGroundByFootY(float footY);

    // 値を範囲内に制限
    static float Clamp(float value, float minVal, float maxVal);  

public:
    CharaBase();
    virtual ~CharaBase() = default;

    //--------------------------------
    // 共通機能（基底クラスとして提供）
    //--------------------------------
    virtual void Init() override;
    virtual void Uninit() override;
    virtual int Update() override;
    virtual void Draw() override;


    // --------------------------------
    // Setter （追加分）
    //--------------------------------
    void SetHP(int hp)            { m_currenthp = hp; }
    void SetMaxHP(int maxHp)      { m_maxHp = maxHp; }
    void SetState(int state)      { m_state = state; }
    void SetGround(bool isGround) { m_isGround = isGround; }
    void SetInvincible(int invincibleTimer);
    void SetField(Field* field);

    //--------------------------------
    // Getter （追加分）
    //--------------------------------
    
    int GetHP()           const { return m_currenthp; }
    int GetMaxHP()        const { return m_maxHp; }
    int GetState()        const { return m_state; }
    bool IsDead()         const { return m_isDead; }
    //bool IsattckingFlag() const { return m_isGround; }
    bool IsInvincible()   const { return m_isInvincible; }
    Field* GetField() const { return m_field; }

    Model01* GetModel() { return &PSwordsman; }
 
    //--------------------------------
    // 共通処理（キャラ全員が使う）
    //--------------------------------
    
    ///--- 接地関係の関数 ---///
    void UpdateMove() override;
    virtual void ApplyGravity();    // 重力処理
    virtual void CheckGround();
    virtual void CheckWall();
    void MoveWithFieldCollision(float footY, float waistY, float bodyY, float headY);
    

    ///--- HP関係の関数 ---///
    virtual void TakeDamage(int damage, int invincibleTimer , const VECTOR& hitDir);   // 被ダメージ処理  
    virtual void isDead();       //死亡時処理

    void UpdateInvincible();     // 無敵処理
    void ResetInvincible();      


    ///--- SP関係の関数 ---///
    bool UseSP(int SPCost);                  // SP自然回復.
    bool CanUseSP(int SPCost)const;

    void UpdateSP();                         // SP更新
    void AddSPByAttack(int AttackRecovery);  // 攻撃したらSP回復
    void AddSPOnDamaged(int HitRecovery);    // 被弾したら
    

    ///--- ノックバック関係の関数 ---///
    void StartKnockback(const VECTOR& Knockbackdir, float Knockbackpow, int Knockbackframe);
    void UpdateKnockback();
    

    ///--- クールダウン関係の関数 ---///
    void SetCoolDownTimer(float CoolTime);
    void UpdateCoolDown();
    void ResetCoolDown();
    bool EndCoolDown();


    ///--- 演出関係の関数 ---///
    // 点滅
    void StartBlink(float Set_BlinkFrame);
    void UpdateBlink();
   
    // フェードアウト
    void StartFadeOut();
    void UpdateFadeOut();
    void EndFadeOut();
    bool IsFadeOut() const { return m_isFading; }
  

    ///--- キーの一度押しの判定処理 ---///
    bool CheckHitKeyDown(int key);
  
    ///--- モデル関数 --///
    virtual void CreateModel(const std::string& modelTexture); // モデルをまとめた関数
};
