#include "game_enemy.h"
#include "game_enemystate.h"
#include "game_player.h"
#include "Animator.h"
#include "Master.h"
#include "DxLib.h"
#include <cassert>
#include "SoundManager.h"

// 敵リストの実体定義（ここでメモリを確保する）
std::vector<Enemy*> g_enemyList;

//------------------------------------------------------------------------------------------------------------
// キーフレーム構造体
//------------------------------------------------------------------------------------------------------------
struct KEYFRAME
{
	float  Key;	// 何フレーム目か（時間）
	VECTOR Rot; // このフレームでの回転角度
};


//------------------------------------------------------------------------------------------------------------
// アニメーション1セット分
//------------------------------------------------------------------------------------------------------------
struct ANIMATION
{
	KEYFRAME rarm[5];  // 右腕の動き
	KEYFRAME larm[5];  // 左腕の動き
	KEYFRAME rleg[5];  // 右足の動き
	KEYFRAME lleg[5];  // 左足の動き
};


//------------------------------------------------------------------------------------------------------------
// Enemy クラスの実装
//------------------------------------------------------------------------------------------------------------

// コンストラクタ
Enemy::Enemy()
{
	// ポインタ類
	m_fsm = nullptr;
	m_field = nullptr;

	/// 当たり判定・索敵関連
	m_ChaseRange    = 1200.0f;		// 追従範囲
	m_SearchAngle   = 180.0f;		// 扇形の視野角（度数法）
	m_AttackRange   = 300.0f;		// 攻撃範囲
	m_SearchHpRange = 4500.0f;	    // HPゲージを描画する範囲
	
	/// 当たり判定・索敵関連
	//m_idleTimer;
	m_lookAngle     = 0.0f;
	m_idleBaseRotY  = 0.0f;
	m_lookTurnCount = 0;
	m_patrolTimer = 0;

	// 左右に首振りフラグ
	m_lookRight     = true;
	m_lookWaitTimer = 0.0f;
	m_returnCenter  = false;

	// 攻撃・コンボ系
	m_isAttacking = false;
	m_attackTimer = 0;
	m_attackIndex = 0;
	m_comboGraceTimer = 0;

	// ヒット管理
	m_hitSuccess  = false;
	m_comboBroken = false;
	m_hitTable.clear();

	// Enemyの死亡フラグ
	EnemyDead = false;
}

// デストラクタ
Enemy::~Enemy()
{
	Uninit();
}

//------------------------------------------------------------------------------------------------------------
// 初期化
//------------------------------------------------------------------------------------------------------------
void Enemy::Init()
{
	m_fsm = nullptr;


	// 3D描画設定（奥行き有効、ライティング無効など）
	SetUseZBuffer3D(TRUE);		// Zバッファ有効
	SetWriteZBuffer3D(TRUE);	// Zバッファ書き込み有効
	SetUseBackCulling(TRUE);	// 背後ポリゴンの

	// モデル作成とアニメーション設定
	CreateModel("Resource/Enemy/blood-knight.png");
	PlayerAllAnim();
	m_animator.SetModel(&PSwordsman);  // モデルとAnimatorを紐付け

	// 回転基準をここで確定（Idle首振り用）
	m_idleBaseRotY = m_rot.y;
	m_lookAngle = 0.0f;
	m_lookTurnCount = 0;
	m_returnCenter = false;

	// 攻撃状態リセット
	m_isAttacking = false;
	m_attackTimer = 0;
	m_attackIndex = 0;
	m_hitTable.clear();
	ResetAttackResult();
};

//------------------------------------------------------------------------------------------------------------
// モデル作成（剣を装備）
//------------------------------------------------------------------------------------------------------------
void Enemy::CreateModel(const std::string& CharaTexName)
{
	//  共通人型モデルを作成
	CharaBase::CreateModel("Resource/Enemy/blood-knight.png");

	//  剣作成
	m_weapon.CreateSword(SwordType::EnemySword);

	//  Weapon 内の剣モデル（根本 Handle）を取得
	DxlibBox* m_swordModel = m_weapon.GetSwordHandle();	

	if (m_swordModel)
	{
		// 右腕 "larm" に親子付けして登録
		PSwordsman.AddModel("m_sword", *m_swordModel, "larm");
	}

}

//------------------------------------------------------------------------------------------------------------
// 武器更新（左腕に追従）
//------------------------------------------------------------------------------------------------------------

// プレイヤーの左腕の位置・向きに武器を追従させる
void Enemy::UpdateWeapon()
{
	// プレイヤーのモデルから「左腕（larm）」の部位を取得
	DxlibBox* larm = PSwordsman.GetModel("larm");
	
	// もし、左腕のモデルが存在しないなら
	if (!larm)
	{
		return;
	}

	// 左腕の現在の変換行列（位置・回転・スケール）を取得
	MATRIX* larmMat = larm->GetMatrix();

	// 左腕の行列が取得できた場合に武器を更新
	if (larmMat)
	{
		// 左腕の行列を基に武器の位置・向きを更新
		m_weapon.Update(*larmMat);
	}
}

//------------------------------------------------------------------------------------------------------------------------------------------------------
// 索敵・察知判定
//------------------------------------------------------------------------------------------------------------------------------------------------------

// Enemyの索敵範囲（扇形）
bool Enemy::SearchPlayer()
{
	// Playerが存在しない or 死亡しているなら索敵不可
	if (!player || player->PlayerDead || player->IsDead())
	{
		return false;
	}

	///-- 距離計算 ---///
	VECTOR EnemyPos  = GetPos();				    // EnemyのPosition
	VECTOR PlayerPos = player->GetPos();			// PlayerのPosition
	VECTOR PlayerDir = VSub(PlayerPos, EnemyPos);	// Playerの向き
	
	// プレイヤーまでの距離
	float dist = VSize(PlayerDir);	// PlayerとEnemyの距離
	//printfDx("dist = %.2f (Range=%.2f)\n", dist, m_ChaseRange);

	// もし、EnemyがPlayerとm_ChaseRange以上離れていたらfalse
	if (dist >= m_ChaseRange)
	{
		//printfDx("→ 距離オーバー\n");
		return false;
	}


	// 前方向のベクトル（進行方向）
	PlayerDir = VNorm(PlayerDir);
	VECTOR forward = GetDir();  // 敵の前方向ベクトル
	if (VSize(forward) == 0.0f)
	{
		// 方向ベクトルがゼロの場合の補正（Z+方向を正面とする）
		forward = VGet(0.0f, 0.0f, -1.0f);
	}
	forward = VNorm(forward);


	// 内積から角度算出
	float dot = PlayerDir.x * forward.x + PlayerDir.y * forward.y + PlayerDir.z * forward.z;	// 3Dベクトル同士の内積 = x1*x2 + y1*y2 + z1*z2
	
	// clamp互換処理
	if (dot < -1.0f)
	{
		dot = -1.0f;
	}
	if (dot > 1.0f)
	{
		dot = 1.0f;
	}

	// acosfで角度を算出（弧度法→度数法へ変換）
	float angle = acosf(dot) * 180.0f / DX_PI;

	//printfDx("angle=%.2f, searchAngle=%.2f\n", angle, m_SearchAngle);

	// 視野角の半分以内なら「見えている」かつChase範囲内なら
	if (angle <= m_SearchAngle * 0.5f && dist <= m_ChaseRange)
	{
		//printfDx("→ プレイヤー発見!\n");

		return true;
	}
	return false;
}


// Enemyの攻撃範囲内
bool Enemy::AttackRange() const
{
	// Playerが存在しない or 死亡しているなら索敵不可
	if (!player || player->PlayerDead || player->IsDead())
	{
		return false;
	}

	VECTOR EnemyPos  = GetPos();				    // EnemyのPosition
	VECTOR PlayerPos = player->GetPos();			// PlayerのPosition
	float dist = VSize(VSub(PlayerPos, EnemyPos));	// Playerの向き

	if (dist <= m_AttackRange)
	{
		return true;
	}

	return false;
}


// 周囲を見回す（Idle中の索敵動作）
void Enemy::LookAround()
{
	const float LOOK_SPEED = 0.02f;        // 首振り速度
	const float MAX_ANGLE = DX_PI / 6.0f; // ±30度
	const int   LOOK_WAIT = 30;             // 端で止まる時間（約0.5秒）

	
	// 真ん中に戻すフェーズ
	if (m_returnCenter)
	{
		if (fabsf(m_lookAngle) <= LOOK_SPEED)
		{
			// 真ん中到達
			m_lookAngle = 0.0f;

			// 1セット完了
			m_lookTurnCount++;

			m_returnCenter = false;

			// 次の索敵準備
			m_lookRight = true;
			m_lookWaitTimer = LOOK_WAIT;
		}
		else
		{
			m_lookAngle += (m_lookAngle > 0.0f) ? -LOOK_SPEED : LOOK_SPEED;
		}

		SetRot(VGet(0.0f, m_idleBaseRotY + m_lookAngle, 0.0f));
		return;
	}

	// --- 端で停止中 ---
	if (m_lookWaitTimer > 0)
	{
		m_lookWaitTimer--;
		SetRot(VGet(0.0f, m_idleBaseRotY + m_lookAngle, 0.0f));
		return;
	}

	// 角度を増減
	if (m_lookRight)
	{
		m_lookAngle += LOOK_SPEED;
		if (m_lookAngle >= MAX_ANGLE)
		{
			m_lookAngle = MAX_ANGLE;
			m_lookRight = false; // 左へ切り替え
			m_lookWaitTimer = LOOK_WAIT;
		}
	}
	else
	{
		m_lookAngle -= LOOK_SPEED;
		if (m_lookAngle <= -MAX_ANGLE)
		{
			m_lookAngle = -MAX_ANGLE;
			m_returnCenter = true;
			m_lookWaitTimer = LOOK_WAIT;
		}
	}

	// Idle開始時の向きを基準に首だけ振る
	SetRot(VGet(0.0f, m_idleBaseRotY + m_lookAngle, 0.0f));
}

// RotをDirに適応させる。
void Enemy::NextPatrolDir()
{
	// 現在の向きY
	float baseY = m_rot.y;

	// -90° / 0° / +90° のどれかを選ぶ（騎士っぽい）
	int r = GetRand(2) - 1; // -1, 0, 1
	float addY = r * (DX_PI / 2);

	float newY = baseY + addY;

	// 回転を確定
	SetRot(VGet(0.0f, newY, 0.0f));

	// 回転から移動方向を作る
	VECTOR dir;
	dir.x = -sinf(newY);
	dir.z = -cosf(newY);
	dir.y = 0.0f;

	SetDir(VNorm(dir));
}


// Idle（警戒）時間が終わったか
bool Enemy::IsAlertEnd(int maxLookTurn)
{
	if (m_lookTurnCount >= maxLookTurn)
	{
		m_lookTurnCount = 0;
		m_lookAngle = 0.0f;
		m_returnCenter = false;

		return true;
	}
	return false;
}

// Enemyの巡回
void Enemy::PatrolMove()
{
	m_patrolTimer++;

	// 壁に当たったらUターン（向きだけ変える）
	if (m_hitWall)
	{
		VECTOR dir = GetDir();
		dir.x = -dir.x;
		dir.z = -dir.z;
		SetDir(dir);

		float rotY = atan2f(-dir.x, -dir.z);
		SetRot(VGet(0.0f, rotY, 0.0f));

		m_patrolTimer = 0;
		return;
	}
}

void Enemy::FaceDirection(const VECTOR& dir)
{
	if (VSize(dir) == 0.0f)
	{
		return;
	}

	VECTOR n = VNorm(dir);
	SetDir(n);

	float rotY = atan2f(-n.x, -n.z);
	SetRot(VGet(0.0f, rotY, 0.0f));
}

// 巡回が一区切りついたか
bool Enemy::IsPatrolEnd()
{
	const int WALK_TIME = 120; // 少し歩く

	if (m_patrolTimer >= WALK_TIME)
	{
		m_patrolTimer = 0;
		return true;
	}
	return false;
}

//　Playerに向かって移動処理
void Enemy::PlayerChase()
{
	// Playerが存在しない or 死亡しているなら索敵不可
	if (!player || player->PlayerDead || IsDead())
	{
		return;
	}

	VECTOR EnemyPos  = GetPos();				// EnemyのPosition
	VECTOR PlayerPos = player->GetPos();			// PlayerのPosition
	VECTOR PlayerDir = VSub(PlayerPos, EnemyPos);	// Playerの向き
	
	// ゼロベクトル防止
	if (VSize(PlayerDir) == 0.0f)
	{
		return;
	}

	// 正規化して方向を確定
	PlayerDir = VNorm(PlayerDir);
	SetDir(PlayerDir);

	// モデルの向き（Y軸回転）を設定
	float rotY = atan2f(-m_dir.x, -m_dir.z);
	SetRot(VGet(0.0f, rotY, 0.0f));

	// 前進（単純な追従）
	m_pos = VAdd(m_pos, VScale(PlayerDir, GetSpeed()));
}

void Enemy::SetAttackMove(const VECTOR& move)
{
	m_attackMove = move;
	m_isAttackMove = true;
}

void Enemy::ClearAttackMove()
{
	m_attackMove = VGet(0, 0, 0);
	m_isAttackMove = false;
}

bool Enemy::IsAttackMove() const
{
	return m_isAttackMove;
}

//------------------------------------------------------------------------------------------------------------
// 移動処理
//------------------------------------------------------------------------------------------------------------
void Enemy::UpdateMove()
{
	VECTOR pos = GetPos();
	VECTOR dir = GetDir();
	float  spd = GetSpeed();

	// -----------------------------
	// 攻撃移動（回避がない場合）
	// -----------------------------
	if (m_isAttackMove)
	{
		// 壁判定
		if (m_hitWall)
		{
			ClearAttackMove();
		}
		else
		{
			// 踏み込み＋垂直移動（重力のみ）
			pos.x += m_attackMove.x;
			pos.z += m_attackMove.z;
			pos.y += m_velocityY;

			SetPos(pos);

			if (GetModel())
			{
				GetModel()->UpdateBoxTransform();
			}

			ClearAttackMove();
		}

		return; // 他の移動は完全に止める
	}

	// -----------------------------
	// 通常移動
	// -----------------------------

	// 壁ヒット時
	if (m_hitWall)
	{
		// 横移動を完全に止める
		spd = 0.0f;
	}

	// 垂直移動（重力結果を反映） 
	pos.y += m_velocityY;

	// 水平移動
	pos.x += dir.x * spd;
	pos.z += dir.z * spd;

	// 重力反映（ApplyGravityでYを更新している前提）
	SetPos(pos);

	// モデルボックス更新
	if (GetModel())
	{
		GetModel()->UpdateBoxTransform();
	}
}


//------------------------------------------------------------------------------------------------------------
// Enemyの攻撃判定
//------------------------------------------------------------------------------------------------------------
void Enemy::CheckAttackHit()
{
	// Playerが存在しない or 死亡しているなら索敵不可
	if (!player || player->PlayerDead || IsDead())
	{
		return;
	}

	// 状態マシンを取得
	m_fsm = GetFSM();

	// 現在の敵の状態を取得
	int m_state = m_fsm->GetCurrentState();

	bool NormalAttack = (m_state == ENEMY_STATE_NORMALATTACK1 || m_state == ENEMY_STATE_NORMALATTACK2
		|| m_state == ENEMY_STATE_NORMALATTACK3);

	if (!NormalAttack)
	{
		return;
	}

	// 攻撃情報を取得
	EnemyAttackInfo enemyinfo;

	//攻撃状態のアニメーション中だけ判定
	switch (m_state)
	{
	case ENEMY_STATE_NORMALATTACK1:
		enemyinfo = g_EnormalattackInfos[0];
		break;
	case ENEMY_STATE_NORMALATTACK2:
		enemyinfo = g_EnormalattackInfos[1];
		break;
	case ENEMY_STATE_NORMALATTACK3:
		enemyinfo = g_EnormalattackInfos[2];
		break;
	}

	// フレーム判定
	Animator* anim = GetAnimator();
	if (!anim)
	{
		return;
	}

	int attackFrame = anim->GetCurrentFrame();

	// ヒットフレーム判定
	if (attackFrame < enemyinfo.startFrame || attackFrame > enemyinfo.endFrame)
	{
		return;
	}

	// 既にこの攻撃IDでヒットしていたら無視
	if (m_hitTable[player] == enemyinfo.AttackID)
	{
		return;
	}

	// プレイヤーの位置と半径を取得して、敵の剣と当たり判定
	if (!m_weapon.CheckHitEnemy(player->GetPos(), player->GetHitRadius()))
	{
		return;
	}

	// 初ヒット確定
	m_hitTable[player] = enemyinfo.AttackID;

	// 攻撃方向（敵 → プレイヤー）
	VECTOR hitDir = VNorm(VSub(player->GetPos(), GetPos()));

	//ヒット結果を Enemy に記録
	m_hitSuccess = true;
	m_lastAttackInfo = &enemyinfo;
	m_lastHitDir = hitDir;

	// コンボ猶予が無ければ「コンボ切れ」

	m_comboBroken = true;
	
	if (player->GetGuarding())
	{
		player->TakeDamage(enemyinfo.damage / 2, enemyinfo.invincibleTime / 2, hitDir);

		// ノックバック開始（info.maxKnockBackで威力を設定）
		player->StartKnockback(hitDir, enemyinfo.maxKnockBack / 2, 30);

		SoundManager::Instance().PlaySE("Resource/Sound/GameMain/PlayerSE/PGuard_Hit.mp3"); // GuardHitSE 
	}
	else
	{
		// ダメージ処理（TakeDamage = ダメージ10、無敵フレーム60、ノックバック方向）
		player->TakeDamage(enemyinfo.damage, enemyinfo.invincibleTime, hitDir);

		// ノックバック開始（info.maxKnockBackで威力を設定）
		player->StartKnockback(hitDir, enemyinfo.maxKnockBack, 60);

		// ヒット時に敵を点滅させる（演出）
		player->StartBlink(enemyinfo.Blibk);
	}
}


// 攻撃開始処理
void Enemy::StartAttack(int attackIndex)
{
	assert(attackIndex >= 1 && attackIndex <= 3);

	m_attackTimer = 0;
	m_isAttacking = true;
	m_attackIndex = attackIndex;

	m_hitTable.clear();
	ResetAttackResult();

	// 安全チェック
	if (attackIndex < 1 || attackIndex > 3)
	{
		m_lastAttackInfo = nullptr;
		return;
	}

	m_lastAttackInfo = &g_EnormalattackInfos[attackIndex - 1];
	
	//m_nextCoolDownTime = m_lastAttackInfo->CoolDownTime;
}

// 攻撃終了処理
void Enemy::EndAttack()
{
	SetIdleBaseRotY(GetRot().y);
	m_attackTimer = 0;
	m_isAttacking = false;
}

void Enemy::ResetAttackResult()
{
	m_hitSuccess = false;
	m_comboBroken = false;
}

void Enemy::ClearLastAttackInfo()
{
	m_lastAttackInfo = nullptr;
}


// 攻撃アニメーション更新
void Enemy::UpdateAttack()
{
	// 攻撃中でなければ処理しない
	if (!m_isAttacking)
	{
		return;
	}

	// 攻撃タイマーを進める
	m_attackTimer++;


	// アニメーター取得
	Animator* animator = GetAnimator();

	// animatorが設定されていなかったら
	if (!animator)
	{
		//printfDx("！Animator が設定されていません！。\n");
		return;
	}

	// アニメーションクリップを取得
	AnimationClip* clip = nullptr;

	// もし攻撃1なら
	if (m_attackIndex == 1)
	{
		clip = animator->GetAnimationClip("ENormalAttack1");
	}
	// もし攻撃2なら
	else if (m_attackIndex == 2)
	{
		clip = animator->GetAnimationClip("ENormalAttack2");
	}
	// もし攻撃3なら
	else if (m_attackIndex == 3)
	{
		clip = animator->GetAnimationClip("ENormalAttack3");
	}

	// もしAnimationClipがなかったら
	if (!clip)
	{
		//printfDx("攻撃アニメなし\n");
		return;
	}

	int endFrame = static_cast<int>(clip->GetEndFrame());

	if (m_attackTimer >= endFrame)
	{
		EndAttack();
		//printfDx("→Attack%d 終了\n", m_attackIndex);
	}
}

// コンボ予約
void Enemy::SetComboTime(float combo_grace)
{
	if (m_comboGraceTimer > 0)
	{
		return;
	}

	m_comboGraceTimer = combo_grace;
}

// 猶予の更新
void Enemy::UpdateVComboTime()
{
	if (m_comboGraceTimer > 0)
	{
		m_comboGraceTimer--;
	}
}

// 次段の攻撃に移行できるか
bool Enemy::CanComboContinue()
{
	return m_comboGraceTimer > 0;
}

// m_comboGraceTimern
void Enemy::ResetCombo()
{
	m_comboGraceTimer = 0;
}

// 構えを何フレーム行うか
void Enemy::SetReadyTime(float Ready)
{
	if (m_readyTime > 0)
	{
		return;
	}

	m_readyTime = Ready;
}

void Enemy::UpdateReadyTime()
{
	if (m_readyTime > 0)
	{
		m_readyTime--;
	}
}

bool Enemy::IsReadyFinished() const
{
	return m_readyTime <= 0;
}

// 攻撃状態かどうか返す
bool Enemy::IsAttacking() const
{
	return m_isAttacking;
}

//---------------------------------------------------------------------------------------------------------
// EnemyHPの処理
//-------------------------------------------------------------------------------------------------------- 

// EnemyのHPバーを頭上に描画
void Enemy::WorldToScreen()
{
	// HP割合
	float hpRate = (float)m_currenthp / (float)m_maxHp;


	// カメラ取得
	VECTOR camPos = GetCameraPosition();
	VECTOR camDir = GetCameraFrontVector(); // カメラの向き（正規化されたベクトル）


	// 頭上の3D座標を取得
	VECTOR headPos = GetPos();
	headPos.y += 80.0f;   // ← ここで高さ調整（敵の身長によって変える）


	// カメラ → 敵 の方向ベクトル、距離
	VECTOR toEnemy = VSub(headPos, camPos);
	float dist = VSize(toEnemy);
	toEnemy = VNorm(toEnemy);

	// カメラ → 敵 の方向ベクトル、距離
	VECTOR toHPDraw = VSub(headPos, player->GetPos());
	float HPdist = VSize(toHPDraw);
	toHPDraw = VNorm(toHPDraw);

	// ----------------------------------------
	//  HPゲージを表示しない条件
	// ----------------------------------------

	// HPゲージを描画する範囲外なら 
	if (HPdist > m_SearchHpRange)
	{
		return;
	}

	// 敵がカメラの前にいない
	float dot = VDot(camDir, toEnemy);
	if (dot <= 0.0f)
	{
		// カメラの後ろにいるので描画しない！
		return;
	}

	// 3D座標 → 2Dスクリーン座標へ変換
	VECTOR screenPos = ConvWorldPosToScreenPos(headPos);

	// 描画範囲チェック（画面外なら描画しない）
	if (screenPos.x < 0 || screenPos.x > 1920 ||
		screenPos.y < 0 || screenPos.y > 1080)
	{
		return;
	}

	// 以下、描画

	// HPゲージ描画（横長バー)
	const int barW = 120;     // ゲージ横幅
	const int barH = 16;      // ゲージ高さ
	const int offsetY = 40;  // 頭上からの距離

	// 枠（黒）
	DrawBox((int)(screenPos.x - barW / 2), (int)(screenPos.y - barH - offsetY), (int)(screenPos.x + barW / 2),
		(int)(screenPos.y - offsetY), GetColor(80, 200, 255), FALSE);

	// 色を決定
	int barColor = GetColor(0, 255, 0);   // 緑

	if (hpRate <= 0.50f && hpRate > 0.10f)
	{
		barColor = GetColor(255, 255, 0); // 黄色
	}

	if (hpRate <= 0.10f)
	{
		barColor = GetColor(255, 0, 0);   // 赤
	}

	// 本体部分描画
	DrawBox(
		(int)(screenPos.x - barW / 2),
		(int)(screenPos.y - barH - offsetY),
		(int)(screenPos.x - barW / 2 + barW * hpRate),
		(int)(screenPos.y - offsetY),
		barColor,
		TRUE
	);
}


//------------------------------------------------------------------------------------------------------------
// 【地面判定】左右の足(Box)を使った正確な接地判定
//------------------------------------------------------------------------------------------------------------
void Enemy::CheckGround()
{
	// ジャンプ上昇中は絶対に接地させない
	if (m_velocityY > 0.0f)
	{
		m_isGround = false;
		return;
	}

	// 右足・左足のモデル取得
	DxlibBox* rleg = PSwordsman.GetModel("rleg");
	DxlibBox* lleg = PSwordsman.GetModel("lleg");

	if (!rleg || !lleg)
	{
		m_isGround = false;
		return;
	}

	// ワールド行列取得
	MATRIX* rMat = rleg->GetMatrix();
	MATRIX* lMat = lleg->GetMatrix();

	if (!rMat || !lMat)
	{
		m_isGround = false;
		return;
	}

	const float legHeight = 150.0f;

	float rFootY = rMat->m[3][1] - legHeight / 2;
	float lFootY = lMat->m[3][1] - legHeight / 2;

	// 平均 or 最小（※おすすめは最小）
	float footY = min(rFootY, lFootY);

	CheckGroundByFootY(footY);
}

//------------------------------------------------------------------------------------------------------------
// 【壁判定】Modelの各部位から飛ばすRay地点を取得
//------------------------------------------------------------------------------------------------------------
void Enemy::CheckWall()
{
	// 使用する部位モデル
	DxlibBox* rleg = PSwordsman.GetModel("rleg");
	DxlibBox* lleg = PSwordsman.GetModel("lleg");
	DxlibBox* body = PSwordsman.GetModel("body");
	DxlibBox* head = PSwordsman.GetModel("head");

	// 足、胴体、頭がなければWall判定しない
	if (!rleg || !lleg || !body || !head)
	{
		m_hitWall = false;
		return;
	}

	// ワールド行列取得
	MATRIX* rLegMat = rleg->GetMatrix();
	MATRIX* lLegMat = lleg->GetMatrix();
	MATRIX* bodyMat = body->GetMatrix();
	MATRIX* headMat = head->GetMatrix();

	if (!rLegMat || !lLegMat || !bodyMat || !headMat)
	{
		m_hitWall = false;
		return;
	}

	// 各部位の高さ（CreateModel と一致させる）
	const float legHeight = 150.0f;
	const float bodyHeight = 150.0f;
	const float headHeight = 100.0f;

	// 各部位の前方の面の位置
	const float legDepth = 50.0f;
	const float bodyDepth = 50.0f;
	const float headDepth = 100.0f;

	// 足元（左右の足の底）
	float rFootY = rLegMat->m[3][1] - legHeight * 0.5f;
	float lFootY = lLegMat->m[3][1] - legHeight * 0.5f;
	float footY = min(rFootY, lFootY);

	// 腰（body 下寄り）
	float waistY = bodyMat->m[3][1] - bodyHeight * 0.35f;

	// 腰（body中心）
	float bodyY = bodyMat->m[3][1];

	// 頭（head中心 + 半分）
	float headY = headMat->m[3][1] + headHeight * 0.5f;

	MoveWithFieldCollision(footY, waistY, bodyY, headY);
}

//----------------------------------------------------------------------------------------------------------
// 更新処理
//----------------------------------------------------------------------------------------------------------
int Enemy::Update()
{
	// ブリンク更新
	UpdateBlink();

	// フェードアウト更新
	UpdateFadeOut();

	// ノックバック更新
	UpdateKnockback();

	// 無敵状態の更新
	CharaBase::UpdateInvincible();

	
	// ノックバック中は FSM 更新と移動をスキップ
	if (!IsKnockback())
	{
		// 重力
		ApplyGravity();

		// 状態管理（FSM）
		if (m_fsm)
		{
			m_fsm->Update(this);
		}

		// 移動処理
		UpdateMove();
	}

	// 地面・坂判定（接地）
	CheckGround();

	// 壁判定
	CheckWall();

	// アニメーション更新
	m_animator.Update();

	DeadUpdate();

	TakeHitUpdate();

	// モデルの位置と回転を同期
	DxlibBox* body = PSwordsman.GetModel("body");
	if (body)
	{
		body->SetPos(m_pos.x, m_pos.y, m_pos.z);
		body->SetRot(m_rot.x, m_rot.y, m_rot.z);
	}

	// ワールド行列の反映
	PSwordsman.UpdateBoxTransform();

	// 剣の更新
	UpdateWeapon();

	// モデル更新
	PSwordsman.Update();

	// SE更新
	UpdateMoveSE();

	return 0;
}

//------------------------------------------------------------------------------------------------------------
// 描画処理
//------------------------------------------------------------------------------------------------------------
void Enemy::Draw()
{
	std::string animName ="Enemy:"; 
	animName += m_animator.GetCurrentntAnimationClip() + "\n";
	//printfDx(animName.c_str());

	// 現在のHPを左上に描画
	//printfDx("Enemy HP: %d\n", m_currenthp);

	// 点滅中なら色変更
	if (m_isBlink)
	{
		SetDrawBright(255, 0, 0); // 赤っぽく点滅
	}
	else
	{
		SetDrawBright(255, 255, 255);
	}

	// アルファ値を描画ブレンドに反映
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, (int)m_alpha);

	UpdateFadeOut();

	// モデルを描画
	PSwordsman.Draw();

	//CreateModel();
	// 剣の描画
	m_weapon.Draw();

	// 頭上ビルボードHP
	WorldToScreen();

	SetDrawBright(255, 255, 255); // リセット
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);


	///--- デバッグ用の描画 ---///

	// Enemyの当たり判定
	//DrawSphere3D(GetPos(), m_hitRadius, 8, GetColor(0, 0, 255), GetColor(0, 0, 255), false);

	// Enemyの索敵範囲
	//DrawSphere3D(GetPos(), m_ChaseRange, 16, GetColor(0, 255, 0), GetColor(0, 255, 0), FALSE);

	// Enemyの攻撃範囲
	//DrawSphere3D(GetPos(), m_AttackRange, 16, GetColor(0, 0, 0), GetColor(0, 0, 0), FALSE);

	// EnemyのHP描画範囲（headPos を中心に描画）
	VECTOR headPos = GetPos();
	headPos.y += 80.0f;

	// EnemyのHP描画範囲
	//DrawSphere3D(headPos, m_SearchHpRange, 16, GetColor(255, 255, 255), GetColor(255, 255, 255), FALSE);

	// Playerと各Enemyの距離
	//DrawLine3D(player->GetPos(), GetPos(), GetColor(255.0f, 255.0f, 0.0f));
	
}

void Enemy::UpdateMoveSE()
{
	EMoveSE nextSE = EMoveSE::None;

	if (m_isMoving)
	{
		nextSE = m_isRun ? EMoveSE::Run : EMoveSE::Walk;
	}

	// 状態が同じなら何もしない
	if (nextSE == m_currentMoveSE)
	{
		return;
	}

	// 一旦すべて止める
	SoundManager::Instance().StopSE("Resource/Sound/GameMain/EnemySE/EWalk.mp3");
	SoundManager::Instance().StopSE("Resource/Sound/GameMain/EnemySE/ERun.mp3");

	// 必要なSEだけ鳴らす
	switch (nextSE)
	{
	case EMoveSE::Walk:
		SoundManager::Instance().PlaySE("Resource/Sound/GameMain/EnemySE/EWalk.mp3");
		break;

	case EMoveSE::Run:
		SoundManager::Instance().PlaySE("Resource/Sound/GameMain/EnemySE/ERun.mp3");
		break;

	case EMoveSE::None:
	default:
		break;
	}

	m_currentMoveSE = nextSE;
}



//--------------------------------------------------------------------------------------------
// 被ダメージ処理
//----------------------------------------------------------------------------------------------------------
void Enemy::TriggerAlertByHit(const VECTOR& hitDir)
{
	m_alertByHit = true;
	m_alertWaitTimer = 0;

	// ヒット方向を正規化して保存
	m_alertLookDir = VNorm(VScale(hitDir, -1.0f));
	//m_alertLookDir = hitDir;
}

void Enemy::UpdateAlertWait()
{
	m_alertWaitTimer++;
}

bool Enemy::IsAlertWaitFinished() const
{
	return m_alertWaitTimer > 60; // 0.5秒（60fps想定）
}

void Enemy::OnHitByPlayer(const VECTOR& hitDir)
{
	// プレイヤーが視界外かどうかを確認
	if (!SearchPlayer())
	{
		// 視界外攻撃なら ALERT 遷移用フラグを立てる
		TriggerAlertByHit(hitDir);
	}
}

// EnemyがPlayerの剣によって攻撃されたらHPをdamage分減らす。
void Enemy::TakeDamage(int damage, int invincibleTimer, const VECTOR& hitDir)
{
	// すでに死亡していたら何もしないまたは、無敵中なら
	if (EnemyDead || IsInvincible())
	{
		return;
	}

	// 共通のHP減少
	CharaBase::TakeDamage(damage, invincibleTimer, hitDir);

	// 視界外攻撃判定
	OnHitByPlayer(hitDir);

	if (m_currenthp > 0)
	{
		// 被弾アニメ再生
		GetAnimator()->SetAnimation("Hit");
		hitDamage = true;
	}
	else
	{
		// HP0なら死亡処理
		isDead();
	}
	// 敵専用の追加処理（任意）
}


// 被弾更新（Updateで毎フレーム呼ぶ）
void Enemy::TakeHitUpdate()

{
	if (!hitDamage || EnemyDead)
		return;

	Animator* anim = GetAnimator();
	int endAnim = anim->GetAnimationClip("Hit")->GetEndFrame();
	int currentFrame = anim->GetCurrentFrame();

	if (currentFrame >= endAnim)
	{
		ClearHitFlag();
		GetAnimator()->SetAnimation("Idle");
	}
}

void Enemy::ClearHitFlag()
{
	hitDamage = false;
}

//--------------------------------------------------------------------------------------------
// 死亡処理
//----------------------------------------------------------------------------------------------------------
void Enemy::isDead()
{
	if (EnemyDead)
	{ 
		return;
	}

	EnemyDead = true;

	// 死亡アニメ再生
	GetAnimator()->SetAnimation("Dead");

	SetSpeed(0.0f);

	// Hitフラグクリア
	ClearHitFlag();
}

// 死亡更新（Updateで毎フレーム呼ぶ）
void Enemy::DeadUpdate()
{
	if (!EnemyDead)
	{
		return;
	}

	Animator* anim = GetAnimator();
	int endAnim = anim->GetAnimationClip("Dead")->GetEndFrame();
	int currentFrame = anim->GetCurrentFrame();

	// 死亡アニメ終了 → フェード開始
	if (!m_fadeStarted && currentFrame >= endAnim)
	{
		m_fadeStarted = true;
		StartFadeOut();
	}

	// フェード終了 → オブジェクト削除
	if (m_fadeStarted && !IsFadeOut())
	{
        // Enemy削除フラグON(GameSceneで処理)
		EnemyRemove = true;

		return ;

		// 必要に応じてスコア加算やドロップ処理をここに追加
	}
}

//---------------------------------------------------------------------------------------------------------
// 解放処理
//----------------------------------------------------------------------------------------------------------
void Enemy::Uninit()
{
	SAFE_DELETE(m_fsm);
}


//------------------------------------------------------------------------------------------------------------
// アニメーション設定
//------------------------------------------------------------------------------------------------------------
void Enemy::PlayerAllAnim(void)
{
	////////////--- アニメーションの初期化 ---/////////////

	///--- 歩きアニメーション（警戒歩き） - ---///
	AnimationClip ewalk;
	{// rarm（軽く前後に振る）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(DX_PI / 12, 0.0f, 0.0f)));     // 後ろ
		anim.AddKeyFrame(KeyFrame(40, VGet(-DX_PI / 12, 0.0f, 0.0f)));   // 前
		anim.AddKeyFrame(KeyFrame(80, VGet(DX_PI / 12, 0.0f, 0.0f)));    // 後ろ
		anim.AddKeyFrame(KeyFrame(120, VGet(-DX_PI / 12, 0.0f, 0.0f)));  // 前
		anim.AddKeyFrame(KeyFrame(160, VGet(DX_PI / 12, 0.0f, 0.0f)));   // 戻す
		anim.SetTag("rarm");
		ewalk.AddAnimation(anim);
	}
	{// larm（剣を構えて小さく揺らす）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(-DX_PI / 18, DX_PI / 24, 0.0f)));   // 前
		anim.AddKeyFrame(KeyFrame(40, VGet(-DX_PI / 24, DX_PI / 16, 0.0f)));  // 少し戻す
		anim.AddKeyFrame(KeyFrame(80, VGet(-DX_PI / 18, DX_PI / 24, 0.0f)));  // 前
		anim.AddKeyFrame(KeyFrame(120, VGet(-DX_PI / 24, DX_PI / 16, 0.0f))); // 戻す
		anim.AddKeyFrame(KeyFrame(160, VGet(-DX_PI / 18, DX_PI / 24, 0.0f))); // 前
		anim.SetTag("larm");
		ewalk.AddAnimation(anim);
	}
	{// rleg
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(-DX_PI / 14, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(40, VGet(DX_PI / 14, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(80, VGet(-DX_PI / 14, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(120, VGet(DX_PI / 14, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(160, VGet(-DX_PI / 14, 0.0f, 0.0f)));
		anim.SetTag("rleg");
		ewalk.AddAnimation(anim);
	}
	{// lleg
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(DX_PI / 14, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(40, VGet(-DX_PI / 14, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(80, VGet(DX_PI / 14, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(120, VGet(-DX_PI / 14, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(160, VGet(DX_PI / 14, 0.0f, 0.0f)));
		anim.SetTag("lleg");
		ewalk.AddAnimation(anim);
	}
	ewalk.SetEndFrame(160.0f);
	ewalk.SetLoop(true);
	m_animator.AddAnimationClip("EWalk", ewalk);


	///--- 追跡歩きアニメーション（剣構え歩き） ---///
	AnimationClip eChaseWalk;
	{
		// 右腕（軽く前後に振る）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(DX_PI / 12, 0.0f, 0.0f)));     // 後ろ
		anim.AddKeyFrame(KeyFrame(40, VGet(-DX_PI / 12, 0.0f, 0.0f)));   // 前
		anim.AddKeyFrame(KeyFrame(80, VGet(DX_PI / 12, 0.0f, 0.0f)));    // 後ろ
		anim.AddKeyFrame(KeyFrame(120, VGet(-DX_PI / 12, 0.0f, 0.0f)));  // 前
		anim.AddKeyFrame(KeyFrame(160, VGet(DX_PI / 12, 0.0f, 0.0f)));   // 戻す
		anim.SetTag("rarm");
		eChaseWalk.AddAnimation(anim);
	}

	{
		// 左腕（剣を構えた姿勢で揺らす）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(-DX_PI / 8, DX_PI / 8, 0.0f)));     // 前構え
		anim.AddKeyFrame(KeyFrame(40, VGet(-DX_PI / 9, DX_PI / 6, 0.0f)));    // 少し戻す
		anim.AddKeyFrame(KeyFrame(80, VGet(-DX_PI / 8, DX_PI / 8, 0.0f)));    // 前構え
		anim.AddKeyFrame(KeyFrame(120, VGet(-DX_PI / 9, DX_PI / 6, 0.0f)));   // 戻す
		anim.AddKeyFrame(KeyFrame(160, VGet(-DX_PI / 8, DX_PI / 8, 0.0f)));   // 前構え
		anim.SetTag("larm");
		eChaseWalk.AddAnimation(anim);
	}

	{
		// 右脚（歩行に合わせて前後）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(-DX_PI / 14, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(40, VGet(DX_PI / 14, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(80, VGet(-DX_PI / 14, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(120, VGet(DX_PI / 14, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(160, VGet(-DX_PI / 14, 0.0f, 0.0f)));
		anim.SetTag("rleg");
		eChaseWalk.AddAnimation(anim);
	}

	{
		// 左脚（右脚と逆位相）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(DX_PI / 14, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(40, VGet(-DX_PI / 14, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(80, VGet(DX_PI / 14, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(120, VGet(-DX_PI / 14, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(160, VGet(DX_PI / 14, 0.0f, 0.0f)));
		anim.SetTag("lleg");
		eChaseWalk.AddAnimation(anim);
	}

	// アニメーション終了フレームとループ設定
	eChaseWalk.SetEndFrame(160.0f);
	eChaseWalk.SetLoop(true);

	// Animatorに登録
	m_animator.AddAnimationClip("EChaseWalk", eChaseWalk);


		
	///--- 走りアニメーション ---///
	AnimationClip erun;
	{// rarm
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(DX_PI / 6, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(20, VGet(-DX_PI / 6, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(40, VGet(DX_PI / 6, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(60, VGet(-DX_PI / 6, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(80, VGet(DX_PI / 6, 0.0f, 0.0f)));
		anim.SetTag("rarm");
		erun.AddAnimation(anim);
	}
	{// larm（剣を振らないよう安定させつつ走る）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(-DX_PI / 12, DX_PI / 18, 0.0f)));
		anim.AddKeyFrame(KeyFrame(40, VGet(-DX_PI / 18, DX_PI / 24, 0.0f)));
		anim.AddKeyFrame(KeyFrame(80, VGet(-DX_PI / 12, DX_PI / 18, 0.0f)));
		anim.SetTag("larm");
		erun.AddAnimation(anim);
	}
	{// rleg
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(-DX_PI / 8, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(20, VGet(DX_PI / 8, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(40, VGet(-DX_PI / 8, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(60, VGet(DX_PI / 8, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(80, VGet(-DX_PI / 8, 0.0f, 0.0f)));
		anim.SetTag("rleg");
		erun.AddAnimation(anim);
	}
	{// lleg
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(DX_PI / 8, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(20, VGet(-DX_PI / 8, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(40, VGet(DX_PI / 8, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(60, VGet(-DX_PI / 8, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(80, VGet(DX_PI / 8, 0.0f, 0.0f)));
		anim.SetTag("lleg");
		erun.AddAnimation(anim);
	}
	erun.SetEndFrame(80.0f);
	erun.SetLoop(true);
	m_animator.AddAnimationClip("ERun", erun);

	///--- Attack1アニメーション ---///
	AnimationClip enormalattack1;
	{// rarm（バランスを取る）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(DX_PI / 8, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(20, VGet(-DX_PI / 12, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(40, VGet(DX_PI / 8, 0.0f, 0.0f)));
		anim.SetTag("rarm");
		enormalattack1.AddAnimation(anim);
	}
	{// larm（剣を振り下ろす）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(-DX_PI / 3, DX_PI / 6, 0.0f)));    // 構え
		anim.AddKeyFrame(KeyFrame(10, VGet(-DX_PI / 4, DX_PI / 4, 0.0f)));   // 上げる
		anim.AddKeyFrame(KeyFrame(20, VGet(DX_PI / 2, -DX_PI / 6, 0.0f)));   // 振り下ろし
		anim.AddKeyFrame(KeyFrame(40, VGet(-DX_PI / 6, DX_PI / 8, 0.0f)));   // 戻す
		anim.AddKeyFrame(KeyFrame(60, VGet(-DX_PI / 3, DX_PI / 6, 0.0f)));   // 構えに戻す
		anim.SetTag("larm");
		enormalattack1.AddAnimation(anim);
	}
	{// rleg（後ろ足：蹴り出し）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(DX_PI / 18, 0.0f, 0.0f)));       // 軽く前
		anim.AddKeyFrame(KeyFrame(10, VGet(DX_PI / 9, 0.0f, 0.0f)));       // 準備
		anim.AddKeyFrame(KeyFrame(20, VGet(-DX_PI / 6, 0.0f, 0.0f)));      // 蹴るように後ろへ
		anim.AddKeyFrame(KeyFrame(40, VGet(-DX_PI / 12, 0.0f, 0.0f)));     // 構えを維持
		anim.AddKeyFrame(KeyFrame(60, VGet(DX_PI / 18, 0.0f, 0.0f)));      // 戻す
		anim.SetTag("rleg");
		enormalattack1.AddAnimation(anim);
	}
	{// lleg（前足：踏み込み）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));             // 構え
		anim.AddKeyFrame(KeyFrame(10, VGet(-DX_PI / 18, 0.0f, 0.0f)));     // 軽く引く
		anim.AddKeyFrame(KeyFrame(20, VGet(DX_PI / 8, 0.0f, 0.0f)));       // 前に踏み込む
		anim.AddKeyFrame(KeyFrame(40, VGet(DX_PI / 12, 0.0f, 0.0f)));      // 前で支える
		anim.AddKeyFrame(KeyFrame(60, VGet(0.0f, 0.0f, 0.0f)));            // 戻す
		anim.SetTag("lleg");
		enormalattack1.AddAnimation(anim);
	}
	enormalattack1.SetEndFrame(60.0f);
	enormalattack1.SetLoop(false);
	m_animator.AddAnimationClip("ENormalAttack1", enormalattack1);
	

	///--- Attack2アニメーション（横薙ぎ・高さUP版） ---///
	AnimationClip enormalattack2;
	{// rarm（バランス・体ひねり）※ 少し上反り
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(DX_PI / 10, 0.0f, 0.0f)));        // Ready2終端
		anim.AddKeyFrame(KeyFrame(5, VGet(DX_PI / 9, DX_PI / 30, 0.0f))); // ゆっくり動き出す
		anim.AddKeyFrame(KeyFrame(15, VGet(DX_PI / 5, DX_PI / 12, 0.0f)));
		anim.AddKeyFrame(KeyFrame(30, VGet(-DX_PI / 10, -DX_PI / 6, 0.0f)));
		anim.AddKeyFrame(KeyFrame(45, VGet(DX_PI / 10, 0.0f, 0.0f)));
		anim.SetTag("rarm");
		enormalattack2.AddAnimation(anim);
	}
	{// larm（横薙ぎ）※ 高さを上げる主調整ポイント
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(-DX_PI / 6, DX_PI / 6, 0.0f)));
		anim.AddKeyFrame(KeyFrame(5, VGet(-DX_PI / 6, DX_PI / 4, 0.0f)));   // スロー始動
		anim.AddKeyFrame(KeyFrame(15, VGet(-DX_PI / 8, DX_PI / 3, 0.0f)));
		anim.AddKeyFrame(KeyFrame(30, VGet(DX_PI / 10, -DX_PI / 2, 0.0f))); // 本振り
		anim.AddKeyFrame(KeyFrame(45, VGet(-DX_PI / 6, DX_PI / 8, 0.0f)));
		anim.SetTag("larm");
		enormalattack2.AddAnimation(anim);
	}
	{// rleg（軸足）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(-DX_PI / 36, 0.0f, 0.0f))); // Readyの余韻
		anim.AddKeyFrame(KeyFrame(15, VGet(-DX_PI / 18, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(30, VGet(-DX_PI / 12, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(45, VGet(0.0f, 0.0f, 0.0f)));
		anim.SetTag("rleg");
		enormalattack2.AddAnimation(anim);
	}
	{// lleg（踏ん張り）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(DX_PI / 18, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(3, VGet(DX_PI / 18, 0.0f, 0.0f)));     // 溜め保持
		anim.AddKeyFrame(KeyFrame(12, VGet(DX_PI / 12, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(28, VGet(DX_PI / 6, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(45, VGet(0.0f, 0.0f, 0.0f)));
		anim.SetTag("lleg");
		enormalattack2.AddAnimation(anim);
	}

	enormalattack2.SetEndFrame(45.0f);
	enormalattack2.SetLoop(false);
	m_animator.AddAnimationClip("ENormalAttack2", enormalattack2);



	///--- Attack3アニメーション（フィニッシュ） ---///
	AnimationClip enormalattack3;
	{// rarm（大きく反動）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(DX_PI / 6, DX_PI / 16, 0.0f))); // ← Ready3 20f
		anim.AddKeyFrame(KeyFrame(10, VGet(-DX_PI / 4, 0.0f, 0.0f))); // 叩きつけ
		anim.AddKeyFrame(KeyFrame(18, VGet(0.0f, 0.0f, 0.0f))); // 収束
		anim.SetTag("rarm");
		enormalattack3.AddAnimation(anim);
	}
	{// larm（大振り叩きつけ）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(DX_PI * 2 / 3, DX_PI / 10, 0.0f))); // ← Ready3 20f
		anim.AddKeyFrame(KeyFrame(10, VGet(-DX_PI / 2, 0.0f, 0.0f))); // フィニッシュ
		anim.AddKeyFrame(KeyFrame(18, VGet(-DX_PI / 6, 0.0f, 0.0f))); // 余韻
		anim.SetTag("larm");
		enormalattack3.AddAnimation(anim);
	}
	{// rleg（踏み込み）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(-DX_PI / 12, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(10, VGet(DX_PI / 8, 0.0f, 0.0f)));  // 強踏み込み
		anim.AddKeyFrame(KeyFrame(18, VGet(0.0f, 0.0f, 0.0f)));
		anim.SetTag("rleg");
		enormalattack3.AddAnimation(anim);
	}
	{// lleg（全体重）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(DX_PI / 6, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(10, VGet(-DX_PI / 8, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(18, VGet(0.0f, 0.0f, 0.0f)));
		anim.SetTag("lleg");
		enormalattack3.AddAnimation(anim);
	}
	enormalattack3.SetEndFrame(18.0f);
	enormalattack3.SetLoop(false);
	m_animator.AddAnimationClip("ENormalAttack3", enormalattack3);


	///--- AttackReady1 アニメーション（攻撃前の溜め） ---///
	AnimationClip eattackready1;
	{// rarm（バランス用：少し後ろへ）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(DX_PI / 10, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(15, VGet(DX_PI / 6, 0.0f, 0.0f)));   // 構えを強調
		anim.SetTag("rarm");
		eattackready1.AddAnimation(anim);
	}

	{// larm（剣を構える：上に引きつける）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(-DX_PI / 6, DX_PI / 8, 0.0f)));
		anim.AddKeyFrame(KeyFrame(15, VGet(-DX_PI / 3, DX_PI / 6, 0.0f))); // Attack1の初期姿勢
		anim.SetTag("larm");
		eattackready1.AddAnimation(anim);
	}

	{// rleg（後ろ足：踏ん張り）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(15, VGet(-DX_PI / 12, 0.0f, 0.0f)));   // 踏ん張る
		anim.SetTag("rleg");
		eattackready1.AddAnimation(anim);
	}

	{// lleg（前足：軽く前へ）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(15, VGet(DX_PI / 12, 0.0f, 0.0f)));    // 体重移動
		anim.SetTag("lleg");
		eattackready1.AddAnimation(anim);
	}

	eattackready1.SetEndFrame(15.0f);
	eattackready1.SetLoop(false);
	m_animator.AddAnimationClip("EAttackReady1", eattackready1);


	///--- Attack2 予備動作アニメーション（横薙ぎの溜め） ---///
	AnimationClip eattackready2;
	{// rarm（体のひねり補助）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(DX_PI / 12, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(6, VGet(DX_PI / 6, DX_PI / 10, 0.0f)));
		anim.AddKeyFrame(KeyFrame(9, VGet(DX_PI / 9, DX_PI / 20, 0.0f))); // 減速
		anim.AddKeyFrame(KeyFrame(12, VGet(DX_PI / 10, 0.0f, 0.0f)));      // Attack2 0f一致
		anim.SetTag("rarm");
		eattackready2.AddAnimation(anim);
	}

	{// larm（剣を横に大きく引く）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(-DX_PI / 6, DX_PI / 8, 0.0f)));
		anim.AddKeyFrame(KeyFrame(6, VGet(-DX_PI / 4, DX_PI / 2.5f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(9, VGet(-DX_PI / 5, DX_PI / 3.5f, 0.0f))); // 減速
		anim.AddKeyFrame(KeyFrame(12, VGet(-DX_PI / 6, DX_PI / 6, 0.0f)));    // Attack2 0f一致
		anim.SetTag("larm");
		eattackready2.AddAnimation(anim);
	}

	{// rleg（軸足：踏ん張り）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(6, VGet(-DX_PI / 18, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(12, VGet(-DX_PI / 36, 0.0f, 0.0f))); 
		anim.SetTag("rleg");
		eattackready2.AddAnimation(anim);
	}

	{// lleg（体重移動）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(DX_PI / 18, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(6, VGet(DX_PI / 8, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(12, VGet(DX_PI / 18, 0.0f, 0.0f))); // Attack2 0fと一致
		anim.SetTag("lleg");
		eattackready2.AddAnimation(anim);
	}

	eattackready2.SetEndFrame(12.0f);   // 短くキレ良く
	eattackready2.SetLoop(false);
	m_animator.AddAnimationClip("EAttackReady2", eattackready2);


	///--- Attack3 予備動作アニメーション（大技フィニッシュの溜め） ---///
	AnimationClip eattackready3;
	{// rarm（大きく後ろへ引き、体を反らす）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(DX_PI / 10, 0.0f, 0.0f)));          // 通常
		anim.AddKeyFrame(KeyFrame(12, VGet(DX_PI / 3, DX_PI / 10, 0.0f)));   // 最大溜め
		anim.AddKeyFrame(KeyFrame(20, VGet(DX_PI / 6, DX_PI / 16, 0.0f)));   // Attack3 0f（固定）
		anim.SetTag("rarm");
		eattackready3.AddAnimation(anim);
	}

	{// larm（剣を頭上まで振り上げる）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(DX_PI / 8, DX_PI / 10, 0.0f)));
		anim.AddKeyFrame(KeyFrame(12, VGet(DX_PI * 2 / 3, DX_PI / 8, 0.0f))); // 最大溜め
		anim.AddKeyFrame(KeyFrame(20, VGet(DX_PI * 2 / 3, DX_PI / 10, 0.0f))); // Attack3 0f
		anim.SetTag("larm");
		eattackready3.AddAnimation(anim);
	}

	{// rleg（深く沈み込む）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(12, VGet(-DX_PI / 6, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(20, VGet(-DX_PI / 12, 0.0f, 0.0f)));
		anim.SetTag("rleg");
		eattackready3.AddAnimation(anim);
	}

	{// lleg（全体重を前足に）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(DX_PI / 12, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(12, VGet(DX_PI / 3, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(20, VGet(DX_PI / 6, 0.0f, 0.0f)));         // Attack3 0f
		anim.SetTag("lleg");
		eattackready3.AddAnimation(anim);
	}

	eattackready3.SetEndFrame(20.0f);   // しっかり「溜め」を見せる
	eattackready3.SetLoop(false);
	m_animator.AddAnimationClip("EAttackReady3", eattackready3);


	///--- クールダウンアニメーション （疲れ・待機）---///
	AnimationClip ecooldown;
	{// rarm（肩で息をしている感じ）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(DX_PI / 9, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(60, VGet(DX_PI / 7, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(120, VGet(DX_PI / 9, 0.0f, 0.0f)));
		anim.SetTag("rarm");
		ecooldown.AddAnimation(anim);
	}
	{// larm（剣を下げて休む）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(-DX_PI / 4, DX_PI / 12, 0.0f)));
		anim.AddKeyFrame(KeyFrame(60, VGet(-DX_PI / 3.5f, DX_PI / 10, 0.0f)));
		anim.AddKeyFrame(KeyFrame(120, VGet(-DX_PI / 4, DX_PI / 12, 0.0f)));
		anim.SetTag("larm");
		ecooldown.AddAnimation(anim);
	}
	{// rleg（交互に重心移動）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(DX_PI / 24, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(60, VGet(0.0f, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(120, VGet(DX_PI / 24, 0.0f, 0.0f)));
		anim.SetTag("rleg");
		ecooldown.AddAnimation(anim);
	}
	{// lleg（体重移動で少し屈伸）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(60, VGet(DX_PI / 24, 0.0f, 0.0f)));   // わずかに曲げる
		anim.AddKeyFrame(KeyFrame(120, VGet(0.0f, 0.0f, 0.0f)));       // 戻す
		anim.SetTag("lleg");
		ecooldown.AddAnimation(anim);
	}
	ecooldown.SetEndFrame(120.0f);
	ecooldown.SetLoop(true);
	m_animator.AddAnimationClip("ECoolDown", ecooldown);

	///--- 死亡アニメーション ---///
	AnimationClip dead;
	{ // body（前に倒れる）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));         // 通常姿勢
		anim.AddKeyFrame(KeyFrame(5, VGet(-DX_PI / 18, 0.0f, 0.0f)));  // 少し前傾
		anim.AddKeyFrame(KeyFrame(10, VGet(-DX_PI / 6, 0.0f, 0.0f)));  // 前に倒れ始め
		anim.AddKeyFrame(KeyFrame(15, VGet(-DX_PI / 3, 0.0f, 0.0f)));  // 倒れる途中
		anim.AddKeyFrame(KeyFrame(20, VGet(-DX_PI / 2, 0.0f, 0.0f)));  // 完全に倒れる
		anim.SetTag("body");
		dead.AddAnimation(anim);
	}
	{  // rarm（右腕：体に沿って倒れる）
		Animation rarm;
		rarm.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		rarm.AddKeyFrame(KeyFrame(5, VGet(-DX_PI / 12, DX_PI / 18, 0.0f)));
		rarm.AddKeyFrame(KeyFrame(10, VGet(-DX_PI / 6, DX_PI / 12, 0.0f)));
		rarm.AddKeyFrame(KeyFrame(15, VGet(-DX_PI / 4, DX_PI / 18, 0.0f)));
		rarm.AddKeyFrame(KeyFrame(20, VGet(-DX_PI / 3, 0.0f, 0.0f)));
		rarm.SetTag("rarm");
		dead.AddAnimation(rarm);
	}
	{ // larm（左腕：剣や武器を持っている場合も倒れる）
		Animation larm;
		larm.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		larm.AddKeyFrame(KeyFrame(5, VGet(-DX_PI / 10, -DX_PI / 12, 0.0f)));
		larm.AddKeyFrame(KeyFrame(10, VGet(-DX_PI / 6, -DX_PI / 10, 0.0f)));
		larm.AddKeyFrame(KeyFrame(15, VGet(-DX_PI / 4, -DX_PI / 18, 0.0f)));
		larm.AddKeyFrame(KeyFrame(20, VGet(-DX_PI / 3, 0.0f, 0.0f)));
		larm.SetTag("larm");
		dead.AddAnimation(larm);
	}
	{    // rleg（右脚：倒れる際に少し浮かせる）
		Animation rleg;
		rleg.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		rleg.AddKeyFrame(KeyFrame(5, VGet(DX_PI / 18, 0.0f, 0.0f)));
		rleg.AddKeyFrame(KeyFrame(10, VGet(DX_PI / 12, 0.0f, 0.0f)));
		rleg.AddKeyFrame(KeyFrame(15, VGet(DX_PI / 8, 0.0f, 0.0f)));
		rleg.AddKeyFrame(KeyFrame(20, VGet(DX_PI / 6, 0.0f, 0.0f)));
		rleg.SetTag("rleg");
		dead.AddAnimation(rleg);
	}
	{ // lleg（左脚：バランスを取る）
		Animation lleg;
		lleg.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		lleg.AddKeyFrame(KeyFrame(5, VGet(-DX_PI / 18, 0.0f, 0.0f)));
		lleg.AddKeyFrame(KeyFrame(10, VGet(-DX_PI / 12, 0.0f, 0.0f)));
		lleg.AddKeyFrame(KeyFrame(15, VGet(-DX_PI / 10, 0.0f, 0.0f)));
		lleg.AddKeyFrame(KeyFrame(20, VGet(-DX_PI / 8, 0.0f, 0.0f)));
		lleg.SetTag("lleg");
		dead.AddAnimation(lleg);
	}
	// アニメーション設定
	dead.SetEndFrame(20.0f);
	dead.SetLoop(false);
	m_animator.AddAnimationClip("Dead", dead);

	/// 攻撃ヒット　---///
	AnimationClip hit;
	{// body（少し後ろにのけぞる）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));           // 通常姿勢
		anim.AddKeyFrame(KeyFrame(2, VGet(DX_PI / 18, 0.0f, 0.0f)));     // 軽く後ろに傾く
		anim.AddKeyFrame(KeyFrame(4, VGet(DX_PI / 12, 0.0f, 0.0f)));     // のけぞり最大
		anim.AddKeyFrame(KeyFrame(6, VGet(DX_PI / 18, 0.0f, 0.0f)));     // 戻り始め
		anim.AddKeyFrame(KeyFrame(8, VGet(0.0f, 0.0f, 0.0f)));          // 元の姿勢に復帰
		anim.SetTag("body");
		hit.AddAnimation(anim);
	}
	{// rarm（右腕：後ろに流れる）
		Animation rarm;
		rarm.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		rarm.AddKeyFrame(KeyFrame(2, VGet(-DX_PI / 12, DX_PI / 18, 0.0f)));
		rarm.AddKeyFrame(KeyFrame(4, VGet(-DX_PI / 8, DX_PI / 12, 0.0f)));
		rarm.AddKeyFrame(KeyFrame(6, VGet(-DX_PI / 12, DX_PI / 18, 0.0f)));
		rarm.AddKeyFrame(KeyFrame(8, VGet(0.0f, 0.0f, 0.0f)));
		rarm.SetTag("rarm");
		hit.AddAnimation(rarm);

	}
	{// larm（左腕：武器を持つ場合も軽く後ろに
		Animation larm;
		larm.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		larm.AddKeyFrame(KeyFrame(2, VGet(-DX_PI / 10, -DX_PI / 12, 0.0f)));
		larm.AddKeyFrame(KeyFrame(4, VGet(-DX_PI / 8, -DX_PI / 10, 0.0f)));
		larm.AddKeyFrame(KeyFrame(6, VGet(-DX_PI / 12, -DX_PI / 12, 0.0f)));
		larm.AddKeyFrame(KeyFrame(8, VGet(0.0f, 0.0f, 0.0f)));
		larm.SetTag("larm");
		hit.AddAnimation(larm);
	}
	{// rleg（右脚：少し浮かせる）
		Animation rleg;
		rleg.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		rleg.AddKeyFrame(KeyFrame(2, VGet(DX_PI / 24, 0.0f, 0.0f)));
		rleg.AddKeyFrame(KeyFrame(4, VGet(DX_PI / 18, 0.0f, 0.0f)));
		rleg.AddKeyFrame(KeyFrame(6, VGet(DX_PI / 24, 0.0f, 0.0f)));
		rleg.AddKeyFrame(KeyFrame(8, VGet(0.0f, 0.0f, 0.0f)));
		rleg.SetTag("rleg");
		hit.AddAnimation(rleg);
	}
	{	// lleg（左脚：バランスを取る）

		Animation lleg;
		lleg.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		lleg.AddKeyFrame(KeyFrame(2, VGet(-DX_PI / 24, 0.0f, 0.0f)));
		lleg.AddKeyFrame(KeyFrame(4, VGet(-DX_PI / 18, 0.0f, 0.0f)));
		lleg.AddKeyFrame(KeyFrame(6, VGet(-DX_PI / 24, 0.0f, 0.0f)));
		lleg.AddKeyFrame(KeyFrame(8, VGet(0.0f, 0.0f, 0.0f)));
		lleg.SetTag("lleg");
		hit.AddAnimation(lleg);
	}

	// アニメーション設定
	hit.SetEndFrame(8.0f);
	hit.SetLoop(false);
	m_animator.AddAnimationClip("Hit", hit);

    ///--- 待機アニメーション ---///
	AnimationClip eidle;
	{// rarm
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		anim.SetTag("rarm");
		eidle.AddAnimation(anim);
	}
	{// larm
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		anim.SetTag("larm");
		eidle.AddAnimation(anim);
	}
	{// rleg
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		anim.SetTag("rleg");
		eidle.AddAnimation(anim);
	}
	{//lleg
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		anim.SetTag("lleg");
		eidle.AddAnimation(anim);
	}
	eidle.SetEndFrame(0.0f);
	eidle.IsLoop();

	// モデルとAnimatorを紐付け 
	m_animator.SetModel(&PSwordsman);

	// 初期状態はIdleに
	m_animator.SetAnimation("EIdle");
	m_animator.AddAnimationClip("EIdle", eidle);
}



//------------------------------------------------------------------------------------------------------------
// 状態管理のセット
//------------------------------------------------------------------------------------------------------------
void Enemy::SetFSM(FSM* fsm)
{
	assert(fsm);

	m_fsm = fsm;
}

