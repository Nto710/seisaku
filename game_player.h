#pragma once 
#include "CharaBase.h"
#include "Weapon.h" 
#include "game_filed.h"
#include "game_UI.h" 
#include "FSM.h" 
#include <unordered_map>
#include <vector>
// 前方宣言 
class Enemy;
class Weapon;
class MainCamera;      

// 攻撃情報 
struct PlayerAttackInfo 
{ 
	int startFrame = 0; // ヒット判定開始フレーム 
	int endFrame = 0; // ヒット判定終了フレーム 
	int damage = 0; // ダメージ量 
	float maxKnockBack = 0; // 最大ノックバック
	float AddSP = 0; 
	float Blink = 0; 
	int AttackID = 0; // 攻撃したAttackを判定

	int stepStartFrame = 0;     // 踏み込み開始
	int stepEndFrame = 0;       // 踏み込み終了
	float stepMovePerFrame = 0; // 1フレームの移動量

	int effectFrame = -1;       // エフェクトを再生するフレーム
};

// スキル情報 
struct PlayerSkillInfo
{ 
	int startFrame = 0;
	int endFrame = 0;
	int damage = 0;
	float maxKnockBack = 0;
	float SkillCost = 0;
	float Blink = 0;
	int SkillID = 0;
	int stepStartFrame = 0;
	int stepEndFrame = 0;
	float stepMovePerFrame = 0.0f;
	float range = 0.0f;
	float angle = 360.0f;

	int effectFrame = -1;       // エフェクトを再生するフレーム

}; 
//弱攻撃ごとの設定(ヒット開始1、終了、ダメージ、ノックバック、SPの回復、点滅時間、AttackID) 
const PlayerAttackInfo g_PrightattackInfos[3] = 
{ 
	// Attack1（右振り・弱攻撃1）
	{ 0, 30, 10, 5.0f, 3.0f, 20.0f, 10, 8, 14,  3.0f, 10},

	// Attack2（左振り・弱攻撃2）
	{ 0, 36, 15, 10.0f, 5.0f, 20.0f, 20, 10, 18,  3.5f, 12},
	
	// Attack3（縦斬り・弱攻撃3） 
	{ 0, 36, 20, 30.0f, 10.0f, 20.0f, 30, 12, 22, 4.5f, 12}
}; 


//強攻撃ごとの設定(ヒット開始1、終了、ダメージ、ノックバック、SPの回復、点滅時間、AttackID) 
const PlayerAttackInfo g_PheavyattackInfos[2] =
{
	// Attack1（右振り・強攻撃1）
	{ 10, 48, 20, 15.0f, 10.0f, 20.0f, 40, 12, 26, 4.0f, 10},

	// Attack2（左振り・強攻撃2）
	{ 10, 52, 25, 30.0f, 15.0f, 20.0f, 50, 14, 28, 5.0f, 10}
};

//スキルごとの設定
//(ヒット開始1、終了、ダメージ、ノックバック、スキルコスト、点滅時間、SkillID、stepStartFrame、stepEndFrame、stepMovePerFrame、range、方向) 
const PlayerSkillInfo g_PskillInfos[2] = 
{	
	// スキル1　(突進攻撃)
	{ 0, 25, 30, 50.0f, 10.0f, 50.0f, 1, 0, 20, 50.0f, 50.0f, 360.0f, 10},

	// スキル2（広範囲攻撃） 
	{ 0, 60, 40, 100.0f, 30.0f, 100.0f, 2, 0, 25, 3.5f, 1000.0f, 180.0f , 20}  
};


// 今鳴っている足音
enum class PMoveSE
{
	None,
	Walk,
	Run
};



// Playerクラス（プレイヤーのメイン制御クラス） 
class Player : public CharaBase 
{ 
private:
	// 基本パラメータ・コンポーネント 
	FSM* m_fsm = nullptr;
	
	Animator* m_Anim;
	
	// 状態管理（Finite State Machine）
	Enemy* enemy = nullptr; 
	
	// 敵参照（使用箇所不明、不要なら削除可）
	Player* player = nullptr;
	
	// 自身参照（循環参照防止のため削除推奨）
	Weapon m_weapon; // 武器オブジェクト（攻撃時に使用）
	
	float m_hitRadius; // 当たり判定の半径 
	
	bool m_isWideAttackActive;	// スキル２中の当たり判定フラグ

	//float m_skillTimer[4] = { 0,0,0,0 }; // スキルクールタイム 
	// //float m_skillTimerMax[4] = { 60, 90, 120, 150 }; 
	
	//--------------------------------------------------
	//  地面判定の変数
	//--------------------------------------------------
	float m_footOffsetY;		// 足元のオフセット（モデル中心から足まで）
	float m_groundHeight;		// 現在の地面Y
	float groundY;
	float lowestFootY;

	//--------------------------------------------------
	// 回避・ガード
	//--------------------------------------------------
	float forwardStepAnimCount;		// 前ステップアニメのフレームカウント 
	float backStepAnimCount;		// 後ステップアニメのフレームカウント 
	float rightStepAnimCount;		// 右ステップアニメのフレームカウント 
	float leftStepAnimCount;		// 左ステップアニメのフレームカウント 

	bool m_IsGuarding;

	bool m_isJumpStart;

	VECTOR m_avoidMove;   // 今フレーム分の回避移動量

	bool   m_isAvoid;     // 回避中フラグ

	VECTOR m_attackMove;

	bool   m_isAttackMove;

	bool m_fadeStarted;

	bool m_effectPlayed = false; // エフェクト再生済みか

public: 
	Player(); 
	~Player();

	//-------------------------------------------------- 
	// 基本関数 
	//--------------------------------------------------
	void Init() override;	// 初期化 
	void Uninit() override; // 終了処理 
	int Update() override; // 毎フレーム更新
	void Draw() override; // 描画処理 

	MainCamera* maincam; // カメラ参照（ロックオンカメラ制御に使用）
	GameUI* m_ui = nullptr; // UIへの参照 
	
	//--------------------------------------------------
	// 地面判定
	//--------------------------------------------------
	void CheckGround() override;          // 地面との当たり判定
	void CheckWall() override;
	void UpdateMove() override;
	void StartJump(float jumpPower);
	void DebugPadInput();

	//-------------------------------------------------
	// モデル・アニメーション関連 
	//-------------------------------------------------- 

	void CreateModel(const std::string& CharaTexName) override; // モデル生成 

	void PlayerAllAnim(void); // モデル・アニメーションをまとめた関数 
	
	//-------------------------------------------------- 
	// 攻撃関連 
	//-------------------------------------------------- 

	void UpdateWeapon(); // 武器の更新処理

	void CheckAttackHit(); // 攻撃ヒットチェック処理 
	 
	//----------------------------------------------------
	// 回避関連
	//--------------------------------------------------

	// 回避移動をセット
	void SetAvoidMove(const VECTOR& move);

	// 回避終了
	void ClearAvoidMove();

	// 回避中か？
	bool IsAvoid() const;

	//-------------------------------------------------
	// 攻撃系関連 
	//-------------------------------------------------
	
	void SetAttackMove(const VECTOR& move);

	void ClearAttackMove();

	bool IsAttackMove() const;

	//スキル２
	bool CheckWideRange(Enemy* enemy, const PlayerSkillInfo& info);

	// 移動中フラグ
	bool m_isMoving = false;

	// 走り中フラグ
	bool m_isRun = false;

	PMoveSE m_currentMoveSE = PMoveSE::None;

	void UpdateMoveSE();

	//-------------------------------------------------- 
	// ロックオン関連 
	//-------------------------------------------------- 
	bool m_isLockOn; // ロックオンフラグ

	bool m_releaseLockOn; // ロックオン解除フラグ

	float m_LockOnRange; //　ロックオンのできる範囲 

	std::vector<Enemy*> m_enemiesInRange;// 範囲内の敵リスト（距離が近い順）

	Enemy* m_lockOnTarget = nullptr; // ロックオン中の敵（ポインタ）

	int m_currentTargetIndex; // 現在ロックオン中の敵のインデックス 
	

	///--- 敵更新・ロックオン操作関数 ---/// 
	void UpdateEnemiesInRange(); // 範囲内の敵リスト更新 
	
	void SwitchLockOnTarget(int direction); //ターゲット切り替え関数 
	void UpdateLockOn(); // ロックオン解除関数 
	void LockOnDir(); // ロックオン対象方向を向く 
	void DrawEnemyMarkers(); // ロックオンマーカーをEnemyの頭上に描画 
	void DrawLockedOnEnemyHP(); // ロックオン中にHP表示 

	//-------------------------------------------------- 
	// ダメージ・死亡処理 
	//-------------------------------------------------- 
	
	void TakeDamage(int damage, int invincibleTimer, const VECTOR& hitDir) override; 
	
	void isDead()override; // HPが0になった際の処理 
	
	void DeadUpdate();

	void TakeHitUpdate();

	bool PlayerDead; 

	int EndAnim = 0;

	int currentFrame = 0;

	bool isHit = false;

	bool hitDamage = false;

	void ClearHitFlag();
	
	std::unordered_map<Enemy*, int> m_hitTable; // ヒットテーブルをクリア 
	
	void ClearHitTable(); 
	//-------------------------------------------------- 
	// UI関連
	//-------------------------------------------------- 
	
	void UpdateUI(GameUI* ui);

	void UpdateSkillCoolDown(float delta, GameUI* ui);

	bool CanUseSkill(int index) const; // スキルのクールダウンが終わったら動作できるようにするフラグ
	
	bool m_InputLock = false; 

	void BlockSkillInput();

	void ClearSkillInputBlock();

	bool IsSkillInputBlocked() const;

	bool m_isUsingSkill = false;


	void ResetEffectFlag() { m_effectPlayed = false; }
	bool IsEffectPlayed() const { return m_effectPlayed; }
	void SetEffectPlayed() { m_effectPlayed = true; }

	//--------------------------------------------------
	// セッター
	//--------------------------------------------------
	
	void SetFSM(FSM* fsm); 

	void SetHitRadius(float radius) { m_hitRadius = radius; } 

	// スキル２中の当たり判定の設定
	void SetWideAttackActive(bool enable) { m_isWideAttackActive = enable; }

	void SetLockOnTarget(Enemy* lockOnTarget) {m_lockOnTarget = lockOnTarget;}

	void SetGuarding(bool IsGuarding) { m_IsGuarding = IsGuarding; } 
	
	void SetUI(GameUI* ui) { m_ui = ui; }
	
	void SetInputLocked(bool flag) { m_InputLock = flag; } 

	float SetVelocityY(float velocityY) { m_velocityY = velocityY; }

	void SetUsingSkill(bool flag) { m_isUsingSkill = flag; }

	bool IsUsingSkill() const { return m_isUsingSkill; }

	bool SetMoving(bool Moveing)
	{
		m_isMoving = Moveing;
		return m_isMoving;
	}

	bool SetRun(bool Running) 
	{
		m_isRun = Running;
		return m_isRun;
	}


	//--------------------------------------------------
	// ゲッター 
	//-------------------------------------------------- 
	
	FSM* GetFSM() { return m_fsm; }
	
	Animator* GetAnimFrame() { return m_Anim; }

	float GetHitRadius() const { return m_hitRadius; }
	
	// スキル２中の当たり判定の設定
	bool IsWideAttackActive() const { return m_isWideAttackActive; }

	Enemy* GetLockOnTarget() { return m_lockOnTarget; } 
	
	GameUI* GetUI() { return m_ui; } // 回避フレームカウント取得
	
	float& GetForwardStepAnimCount() { return forwardStepAnimCount; }
	
	float& GetBackStepAnimCount() { return backStepAnimCount; }
	
	float& GetRightStepAnimCount() { return rightStepAnimCount; } 
	
	float& GetLeftStepAnimCount() { return leftStepAnimCount; }
	
	bool& GetGuarding() { return m_IsGuarding; }
	
	bool GetInputLocked() const { return m_InputLock; } 

	bool GetGround() const { return m_isGround; }

	bool GetHitWall() const { return m_hitWall; }

	float GetVelocityY() const{	return m_velocityY;}

	// CharaBase 側の m_isKnockback を返す
	bool IsKnockback() const { return m_isKnockback; }

	bool HasEnemiesInRange() const{	return !m_enemiesInRange.empty();}

	bool IsLockOn() const { return m_isLockOn; }

	Weapon* GetWeapon() { return &m_weapon; }

	bool GetMoving() const { return m_isMoving;}

	bool GetRun() const { return m_isRun;}
};