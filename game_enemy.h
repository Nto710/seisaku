#pragma once
#include "CharaBase.h"
#include "FSM.h"
#include "Model01.h"
#include "Weapon.h"
#include <unordered_map>

class Player;
class SoundManager;

//--------------------------------------------------------------
// 攻撃情報
//--------------------------------------------------------------

// 攻撃情報構造体
struct EnemyAttackInfo
{
	int   AttackID;              // 攻撃ID（ヒット管理用）
	int   startFrame     = 0;    // ヒット開始フレーム
	int   endFrame       = 0;    // ヒット終了フレーム
	int   damage         = 0;    // ダメージ量
	float maxKnockBack   = 0;    // 最大ノックバック量
	float Blibk          = 0;    // 点滅時間
	float invincibleTime = 0.0f; // 無敵時間
	float CoolDownTime   = 0.0f; // クールダウン時間

	int stepStartFrame = 0;     // 踏み込み開始
	int stepEndFrame = 0;       // 踏み込み終了
	float stepMovePerFrame = 0; // 1フレームの移動量

	int effectFrame = -1;       // エフェクトを再生するフレーム
};

// 通常攻撃設定テーブル
const EnemyAttackInfo g_EnormalattackInfos[3] =
{
	// AttackID, start, end, damage, knockback, blink, invincible, cooldown
	
	// NormalAttack1
	{ 1,  0, 30, 10,  8.0f, 20.0f, 20.0f, 20.0f, 20, 40, 3.0f, 10 },

	// NormalAttack2
	{ 2, 10, 35, 15,  12.0f, 25.0f, 20.0f, 30.0f, 12, 28, 3.5f, 12},

	// NormalAttack3
	{ 3, 0, 20, 20, 30.0f, 35.0f, 40.0f, 45.0f,  10, 18, 5.0f, 14}
};

// 今鳴っている足音
enum class EMoveSE
{
	None,
	Walk,
	Run
};

//--------------------------------------------------------------
// Enemy クラス
//--------------------------------------------------------------
class Enemy : public CharaBase
{
private:

    ///--- 基本参照 ---///
	FSM* m_fsm;			    // 状態管理
	Player* player;			// プレイヤー参照
	Weapon m_weapon;		// 敵が持つ武器オブジェクト
	SoundManager* sound;

	///--- 当たり判定・索敵関連 ---///
	float m_hitRadius;		// 当たり判定の半径
	float m_ChaseRange;		// 追従範囲
	float m_AttackRange;	// 攻撃範囲
	float m_SearchAngle;	// 扇形の視野角（度数法）
	float m_SearchHpRange;	// HPゲージを描画する範囲
	
	///--- Idle（索敵待機）---///
	int   m_idleTimer;     // 待機時間
	float m_lookAngle = 0.0f;   // 首振り角度
	float m_idleBaseRotY;   // Idle開始時のY回転
	float m_lookWaitTimer;     // 端での停止用タイマー
	int m_lookTurnCount = 0;      // 何回端まで行ったか

	// 左右に首振りフラグ 
	bool  m_lookRight;
	bool m_returnCenter;
	

	///--- Patrol（巡回）---///
	int   m_patrolTimer = 0;      // 巡回時間
	bool  m_patrolRight = true;   // 巡回方向（true=右）


	///--- 攻撃・クールダウン ---///
	float m_attackTimer;	// 攻撃アニメーションの時間
	float m_coolDownTime;	// クールダウンの時間
	bool m_isAttacking;
	float m_nextCoolDownTime = 0.0f;

	// コンボ判定
	float m_comboGraceTimer = 0; // コンボ猶予
	bool nextComboFlag;

	// 予備動作
	float m_readyTime = 0;   // 残りフレーム

	int m_attackIndex; // 現在の攻撃段（1〜3）

	///--- 攻撃ヒット結果（State連携用）---///
	const EnemyAttackInfo* m_lastAttackInfo = nullptr; // 最後にヒットした攻撃情報
	VECTOR m_lastHitDir = VGet(0, 0, 0);               // ヒット方向
	bool   m_hitSuccess = false;                       // この攻撃でヒットしたか
	bool   m_comboBroken = false;                      // コンボが途切れたか
	
	bool hitDamage = false;

	bool m_effectPlayed = false; // エフェクト再生済みか

	///--- Playerからの攻撃被弾時 ---///

	bool  m_alertByHit = false;
	int   m_alertWaitTimer = 0;
	VECTOR m_alertLookDir;   // 被弾時に向く方向

	VECTOR m_attackMove;

	bool   m_isAttackMove;

	bool m_fadeStarted = false;

	bool EnemyRemove = false;
	///--- 状態フラグ ---///

	bool EnemyDead;

	// 攻撃IDごとの多重ヒット防止
	std::unordered_map<Player*, int> m_hitTable;

public:

	///--- コンストラクタ/デストラクタ ---///
	Enemy();
	~Enemy();	

	
	///--- 基本処理 ---///
	void Init() override;       // 初期化
	void Uninit() override;     // 終了処理
	int Update() override;      // 更新処理
	void Draw() override;       // 描画処理

	
	///--- 移動・接地判定 ---///
	void CheckGround() override; // 地面との接地判定
	void CheckWall() override;
	void UpdateMove()  override; // 移動処理
	

    ///--- モデル・アニメーション ---///
	void CreateModel(const std::string& CharaTexName) override;
	void UpdateWeapon();		// 武器を腕に追従させる
	void PlayerAllAnim(void);	// アニメーション一括登録

	// 移動中フラグ
	bool m_isMoving = false;

	// 走り中フラグ
	bool m_isRun = false;

	EMoveSE m_currentMoveSE = EMoveSE::None;

	void UpdateMoveSE();


    ///--- 索敵・行動判定 ---///
	bool SearchPlayer();	      // 視野内にプレイヤーがいるか
	bool AttackRange() const;     // Enemyの攻撃範囲内
	
	// 待機中の処理
	bool IsAlertEnd(int maxLookTurn);
	void LookAround();
	void NextPatrolDir();

	// 巡回中の処理
	bool IsPatrolEnd();
	void PatrolMove();		

	// 追従中の処理
	void PlayerChase();		// プレイヤー追従移動


	///--- 攻撃・ダメージ ---///
	void StartAttack(int attackIndex);		// 攻撃開始処理
	void EndAttack();		// 攻撃終了処理
	void UpdateAttack();	// 攻撃アニメーション更新
	void CheckAttackHit();	// プレイヤーとの攻撃当たり判定チェック
	bool IsAttacking() const;

	// 攻撃系関連 
	void SetAttackMove(const VECTOR& move);

	void ClearAttackMove();

	bool IsAttackMove() const;



	// コンボ判定
	void SetComboTime(float combo_grace);
	void UpdateVComboTime();
	bool CanComboContinue();
	void ResetCombo();

	// 予備動作
	void SetReadyTime(float Ready);
	void UpdateReadyTime();
	bool IsReadyFinished() const;

	// ダメージを受けた際の処理(Enemy固有の処理がある場合)
	void TakeDamage(int damage, int invincibleTimer, const VECTOR& hitDir) override;
	void TakeHitUpdate();			           //被弾更新
	void OnHitByPlayer(const VECTOR& hitDir);  // 視界外攻撃を通知
	void ClearHitFlag();

	// 視界外攻撃フラグを立てる
	void TriggerAlertByHit(const VECTOR& hitDir);
	void UpdateAlertWait();
	bool IsAlertWaitFinished() const;

	// フラグをリセット
	void ResetAlertByHit() { m_alertByHit = false; }

	// フラグ確認
	bool IsAlertTriggeredByHit() const { return m_alertByHit; }

	void FaceDirection(const VECTOR& dir);

	///--- ヒット結果管理 ---///
	void RecordAttackHit(const EnemyAttackInfo& info, const VECTOR& dir);

	void ResetAttackResult();


	//void ClearComboBroken() { m_comboBroken = false; }

	void ClearLastAttackInfo();

	///--- HP・死亡 ---///	
	void isDead()override;	// HPが0になった際の処理

	void DeadUpdate();

	void WorldToScreen();	// EnemyHPの処理

  
	void ResetEffectFlag() { m_effectPlayed = false; }
	bool IsEffectPlayed() const { return m_effectPlayed; }
	void SetEffectPlayed() { m_effectPlayed = true; }


	///--- セッター ---///

	// FSM（状態管理）を外部からセット
	void SetFSM(FSM* fsm);	

	// プレイヤー参照をセットする
	void SetPlayerPtr(Player* p) { player = p; }

	void SetLastAttackInfo(const EnemyAttackInfo* info){ m_lastAttackInfo = info;}

	// 当たり判定半径を設定
	void SetHitRadius(float radius) { m_hitRadius = radius; }

	// 首振り・索敵挙動の初期向き
	void SetIdleBaseRotY(float rotY) { m_idleBaseRotY = rotY; }

	// 首振り角度のリセット
	void SetResetLookAngle(float lookangle) { m_lookAngle = lookangle; }

	// 首振り回数カウントをリセットする
	void SetResetLookCount(int Turncount) { m_lookTurnCount = Turncount; }
	
	// コンボが途切れたかどうかを外部から設定
	void SetComboBroken(bool combobroken) { m_comboBroken = combobroken; }
	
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

	///--- ゲッター ---///

	// 現在のFSMを取得
	FSM* GetFSM() { return m_fsm; }	

	// 当たり判定半径を取得
	float GetHitRadius() const { return m_hitRadius; }

	// 攻撃がプレイヤーにヒットしたか
	bool DidHitPlayer() const { return m_hitSuccess; }

	// コンボが途中で途切れたか
	bool IsComboBroken() const { return m_comboBroken; }

	// CharaBase 側の m_isKnockback を返す
	bool IsKnockback() const { return m_isKnockback; }  

	bool IsEnemyDead() const { return EnemyDead; }

	// Enemy側
	bool IsDeadFinished() const
	{
		return EnemyDead && m_fadeStarted && EnemyRemove;
	}

	// 最後にヒットした攻撃情報を取得
	const EnemyAttackInfo* GetLastAttackInfo() const 
	{
		if (m_attackIndex < 1 || m_attackIndex > 3)
		{
			return nullptr;
		}
		return &g_EnormalattackInfos[m_attackIndex - 1];
	}

	// 最後にヒットした方向ベクトルを取得
	const VECTOR& GetLastHitDir() const { return m_alertLookDir; }

	Weapon* GetWeapon() { return &m_weapon; }

};

//-------------------------------------------------------------
// 全ての敵をまとめるリスト
//-------------------------------------------------------------
extern std::vector<Enemy*> g_enemyList;
