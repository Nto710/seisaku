#include "game_enemystate.h"
#include "Master.h"
#include "game_enemy.h"
#include <cmath>
#include "SoundManager.h"
#include "EffectManager.h"

//---------------------------------------------
// 【共通関数】攻撃の共通関数
//---------------------------------------------
void UpdateMoveSkillEnemy(GameObject* parent, float moveAmount)
{
	// Enemy型か確認
	Enemy* enemy = dynamic_cast<Enemy*>(parent);
	if (!enemy)
	{
		return;
	}

	// Enemyの向き（Y回転）を取得
	float enemyY = parent->GetRot().y;

	// 向きに沿った移動ベクトルを計算
	VECTOR moveDir;
	moveDir.x = sinf(enemyY);
	moveDir.z = cosf(enemyY);
	moveDir.y = 0.0f;

	// 正規化
	moveDir = VNorm(moveDir);

	// 移動量をかける（踏み込み方向は前方）
	VECTOR skillMove;
	skillMove.x = -moveDir.x * moveAmount;
	skillMove.y = 0.0f;
	skillMove.z = -moveDir.z * moveAmount;

	// Enemyに踏み込み移動をセット
	enemy->SetAttackMove(skillMove);
}

//-----------------------------------------------------------------------------------------
// Idle（待機）状態
//-----------------------------------------------------------------------------------------
void ESIdle::OnEnter(GameObject* parent)
{
	// Enemy型にキャスト（Animatorにアクセスするため）
	Enemy* enemy = dynamic_cast<Enemy*>(parent);
	if (!enemy)
	{
		return;
	}

	enemy->SetMoving(false);
	enemy->SetRun(false);

	// 待機アニメーションを再生
	enemy->GetAnimator()->SetAnimation("EIdle");

	// スピードを0にしてその場に停止
	parent->SetSpeed(0.0f);

	// Idle開始時の向きを保存（首振りの基準）
	enemy->SetIdleBaseRotY(parent->GetRot().y);

	enemy->SetResetLookCount(0);

	// 首振り角度をリセット
	enemy->SetResetLookAngle(0.0f);

	
}

void ESIdle::OnExit(GameObject* parent)
{
	// 特に処理なし
}


int ESIdle::Update(GameObject* parent)
{

	Enemy* enemy = dynamic_cast<Enemy*>(parent);
	if (!enemy)
	{
		return ENEMY_STATE_IDLE;	 // キャスト失敗時は安全に待機継続
	}

	// 視界外攻撃されたら ALERT 遷移
	if (enemy->IsAlertTriggeredByHit())
	{
		return ENEMY_STATE_ALERT;
	}

	// 首振り索敵
	enemy->LookAround();

	// 扇形視野内にプレイヤーがいる場合、追跡状態へ移行
	if (enemy->SearchPlayer())
	{
		printfDx("Chase状態に遷移！\n");

		return ENEMY_STATE_CHASE;
	}

	// 二回首振り警戒したら巡回へ
	if (enemy->IsAlertEnd(1))
	{
		enemy->NextPatrolDir();
		return ENEMY_STATE_PATROL;
	}

	// それ以外は待機状態を継続
	return ENEMY_STATE_IDLE;
}

//-----------------------------------------------------------------------------------------
// 見逃し警戒状態
//-----------------------------------------------------------------------------------------
void ESAlert::OnEnter(GameObject* parent)
{
	Enemy* enemy = dynamic_cast<Enemy*>(parent);
	if (!enemy)
	{
		return;
	}

	enemy->GetAnimator()->SetAnimation("EIdle");
	parent->SetSpeed(0.0f);

	// 視界外攻撃で ALERT に入ったなら即振り向く
	if (enemy->IsAlertTriggeredByHit())
	{
		enemy->FaceDirection(enemy->GetLastHitDir());
	}

	enemy->SetMoving(false);
	enemy->SetRun(false);

	// 見失い専用の首振り初期化
	enemy->SetIdleBaseRotY(parent->GetRot().y);
	enemy->SetResetLookCount(0);
	enemy->SetResetLookAngle(0.0f);	// 首振り角度をリセット
}

void ESAlert::OnExit(GameObject* parent)
{
	// 特になし
}

int ESAlert::Update(GameObject* parent)
{
	Enemy* enemy = dynamic_cast<Enemy*>(parent);
	if (!enemy)
	{
		return ENEMY_STATE_IDLE;
	}

	// 視界外攻撃 ALERT 優先処理
	if (enemy->IsAlertTriggeredByHit())
	{
		// ビックリ待ち時間更新
		enemy->UpdateAlertWait();

		// 待ち時間が終わったら追跡開始
		if (enemy->IsAlertWaitFinished())
		{
			enemy->ResetAlertByHit();
			return ENEMY_STATE_CHASE;
		}

		// 待っている間は ALERT 継続
		return ENEMY_STATE_ALERT;
	}

	enemy->LookAround();

	// 再発見！
	if (enemy->SearchPlayer())
	{
		return ENEMY_STATE_CHASE;
	}

	// 2往復確認してダメなら諦める
	if (enemy->IsAlertEnd(2))
	{
		enemy->NextPatrolDir();
		return ENEMY_STATE_PATROL;
	}

	return ENEMY_STATE_ALERT;
}

//-----------------------------------------------------------------------------------------
// パトロール（巡回）状態
//-----------------------------------------------------------------------------------------
void ESPatrol::OnEnter(GameObject* parent)
{
	Enemy* enemy = dynamic_cast<Enemy*>(parent);
	if (!enemy)
	{
		return;
	}
	enemy->GetAnimator()->SetAnimation("EWalk");

	parent->SetSpeed(2.0f);   // 歩き（騎士）

	enemy->SetMoving(true);
	enemy->SetRun(false);
}

void ESPatrol::OnExit(GameObject* parent)
{
	Enemy* enemy = dynamic_cast<Enemy*>(parent);
	if (!enemy)
	{
		return;
	}

	enemy->SetMoving(false);
	enemy->SetRun(false);
}

int ESPatrol::Update(GameObject* parent)
{
	Enemy* enemy = dynamic_cast<Enemy*>(parent);
	if (!enemy)
	{
		return ENEMY_STATE_PATROL;
	}

	enemy->SetMoving(true);
	enemy->SetRun(false);

	// 視界外攻撃されたら ALERT 遷移
	if (enemy->IsAlertTriggeredByHit())
	{
		return ENEMY_STATE_ALERT;
	}

	// 前進＋壁ならUターン（Enemy側で処理）
	enemy->PatrolMove();

	// プレイヤーを見つけたら追跡
	if (enemy->SearchPlayer())
	{
		return ENEMY_STATE_CHASE;
	}

	// 一定距離 or 時間で警戒停止
	if (enemy->IsPatrolEnd())
	{
		return ENEMY_STATE_IDLE;
	}


	return ENEMY_STATE_PATROL;
}


//-----------------------------------------------------------------------------------------
// チェイス（追従）状態
//-----------------------------------------------------------------------------------------
void ESChase::OnEnter(GameObject* parent)
{
	// Enemy型にキャスト（Animatorにアクセスするため）
	Enemy* enemy = dynamic_cast<Enemy*>(parent);
	if (!enemy)
	{
		return;
	}
	// 歩きアニメーションを再生
	enemy->GetAnimator()->SetAnimation("EChaseWalk");

	// 追跡スピードを設定
	parent->SetSpeed(4.0f);

	enemy->SetMoving(true);
	enemy->SetRun(true);

	// 見失いタイマー初期化
	m_lostPlayerTimer = 0;
}

void ESChase::OnExit(GameObject* parent)
{
	Enemy* enemy = dynamic_cast<Enemy*>(parent);
	if (!enemy)
	{
		return;
	}

	enemy->SetMoving(false);
	enemy->SetRun(false);
}

int ESChase::Update(GameObject* parent)
{
	Enemy* enemy = dynamic_cast<Enemy*>(parent);
	if (!enemy)
	{
		return ENEMY_STATE_IDLE;
	}

	// 追跡中は常に「移動中」
	enemy->SetMoving(true);
	enemy->SetRun(true);

	// 視界外攻撃されたら ALERT 遷移 
	if (enemy->IsAlertTriggeredByHit())
	{

		parent->SetSpeed(0.0f); // 移動停止
		return ENEMY_STATE_ALERT;
	}

	// 索敵範囲内ならプレイヤーを追跡
	enemy->PlayerChase();

	
	// 攻撃範囲に入ったら攻撃状態へ遷移
	if (enemy->AttackRange())
	{
		// 移動を止める
		parent->SetSpeed(0.0f);
		return ENEMY_STATE_ATTACKREADY1;
	}

	if (enemy->SearchPlayer())
	{
		// プレイヤーが見えている
		m_lostPlayerTimer = 0.0f; // 見えているならリセット
	}
	else
	{
		// 見失っている
		m_lostPlayerTimer++;


		if (m_lostPlayerTimer >= LOST_TIME)
		{
			// 完全に見失った
			parent->SetSpeed(0.0f);
			enemy->SetMoving(false);
			return ENEMY_STATE_ALERT; // 完全に見失ったら戻る
		}
	}

	// それ以外は追跡継続
	return ENEMY_STATE_CHASE;
}



//-----------------------------------------------------------------------------------------
// 通常攻撃１状態
//-----------------------------------------------------------------------------------------
void ESNormalAttack1::OnEnter(GameObject* parent)
{
	// Enemy型にキャスト（Animatorにアクセスするため）
	Enemy* enemy = dynamic_cast<Enemy*>(parent);
	if (!enemy)
	{
		return;
	}
	
	// 攻撃動作を開始
	enemy->StartAttack(1);

	// 攻撃開始時に一度だけコンボ予約
	if (enemy->AttackRange())
	{
		enemy->SetComboTime(20.0f);
	}

	enemy->SetMoving(false);
	enemy->SetRun(false);
	enemy->ResetEffectFlag();

	// 攻撃アニメーションを再生
	enemy->GetAnimator()->SetAnimation("ENormalAttack1");

	SoundManager::Instance().PlaySE("Resource/Sound/GameMain/EnemySE/ENormalAttack1.mp3");

	m_CurrentAnimCount = 0;

}

void ESNormalAttack1::OnExit(GameObject* parent)
{
	Enemy* enemy = dynamic_cast<Enemy*>(parent);
	if (!enemy)
	{
		return;
	}
	// 攻撃終了処理
	enemy->EndAttack();

	// 踏み込み移動リセット
	enemy->ClearAttackMove();

	enemy->ResetEffectFlag();
}

int ESNormalAttack1::Update(GameObject* parent)
{
	Enemy* enemy = dynamic_cast<Enemy*>(parent);
	if (!enemy)
	{
		return ENEMY_STATE_IDLE;
	}

	// 攻撃アニメーション更新
	enemy->UpdateAttack();

	// 弱攻撃1の攻撃情報を取得
	const EnemyAttackInfo& normalAttackInfo1 = g_EnormalattackInfos[0];

	// 現在の攻撃フレーム取得
	m_CurrentAnimCount++;

	// アニメーションの終了フレームを取得
	int EndAnim = parent->GetAnimator()->GetAnimationClip("ENormalAttack1")->GetEndFrame();

	///--- 踏み込み処理 ---///
	const int StepStart  = normalAttackInfo1.stepStartFrame;
	const int StepEnd    = normalAttackInfo1.stepEndFrame;
	const float StepMove = normalAttackInfo1.stepMovePerFrame;

	if (m_CurrentAnimCount >= StepStart && m_CurrentAnimCount <= StepEnd)
	{
		 // Enemy用の踏み込み移動関数
        UpdateMoveSkillEnemy(parent, StepMove);
	}
	else
	{
		enemy->ClearAttackMove();
	}

	// 強攻撃1の当たり判定
	const int HitStart = normalAttackInfo1.startFrame;
	const int HitEnd = normalAttackInfo1.endFrame;

	if (m_CurrentAnimCount >= HitStart && m_CurrentAnimCount <= HitEnd)
	{
		enemy->CheckAttackHit();
	}

	///--- エフェクト再生 ---// effectFrame を追加するなら attackInfo に入れることも可能

// 攻撃が剣を振り抜くフレーム
	const int effectFrame = normalAttackInfo1.effectFrame;

	if (!enemy->IsEffectPlayed() && m_CurrentAnimCount == effectFrame)
	{
		VECTOR swordTipPos = enemy->GetWeapon()->GetTipWorldPos();// 剣先の位置

		// エフェクトパラメータ設定
		EffectParam param;
		param.pos = swordTipPos;

		// プレイヤーの向きに合わせる
		param.rot = enemy->GetRot();

		param.rot.z = DX_PI_F / 2;

		// Effekseer の向き補正（※エフェクトが上を向く問題の対策）
		param.rotOffset = VGet(0.0f, 0.0f, 100.0f);

		// 太さ・長さ調整（斬撃用）
		param.scale = VGet(70.0f, 70.0f, 70.0f);

		int res = EffectManager::Instance().PlayEffect("Resource/Effect/SwordEffect/Basic/PRightAttack.efkefc", param);

		if (res == -1)
		{
			MessageBox(NULL, "エフェクトの読み込みに失敗しました", "Error", MB_OK | MB_ICONERROR);
		}

		enemy->SetEffectPlayed();
	}

	// 攻撃中はこの状態を維持
	if (enemy->IsAttacking())
	{
		return ENEMY_STATE_NORMALATTACK1;
	}

	// 以下、攻撃終了後
	enemy->UpdateVComboTime();

	// コンボ猶予があれば次段へ
	if (enemy->CanComboContinue())
	{
		enemy->ResetAttackResult();   // 次段へ行くので結果クリア
		return ENEMY_STATE_ATTACKREADY2;
	}

	// それ以外は必ずクールダウン
	if (enemy->DidHitPlayer())
	{
		enemy->SetComboBroken(true);
	}

	enemy->ResetCombo();
	return ENEMY_STATE_COOLDOWN;
}


//-----------------------------------------------------------------------------------------
// 通常攻撃２状態
//-----------------------------------------------------------------------------------------
void ESNormalAttack2::OnEnter(GameObject* parent)
{
	// Enemy型にキャスト（Animatorにアクセスするため）
	Enemy* enemy = dynamic_cast<Enemy*>(parent);
	if (!enemy)
	{
		return;
	}

	enemy->SetMoving(false);
	enemy->SetRun(false);

	// Attack2 の情報をセット
	enemy->SetLastAttackInfo(&g_EnormalattackInfos[1]);

	// 攻撃開始
	enemy->StartAttack(2);

	// 攻撃開始時に一度だけコンボ予約（Attack3用）
	if (enemy->AttackRange())   // ← 45度＋距離判定
	{
		enemy->SetComboTime(18.0f);
	}

	// 攻撃アニメーションを再生
	enemy->GetAnimator()->SetAnimation("ENormalAttack2");

	SoundManager::Instance().PlaySE("Resource/Sound/GameMain/EnemySE/ENormalAttack2.mp3");

	m_CurrentAnimCount = 0;
}

void ESNormalAttack2::OnExit(GameObject* parent)
{
	Enemy* enemy = dynamic_cast<Enemy*>(parent);
	if (!enemy)
	{
		return;
	}
	// 攻撃終了処理
	enemy->EndAttack();

	// 踏み込み移動リセット
	enemy->ClearAttackMove();
}

int ESNormalAttack2::Update(GameObject* parent)
{
	Enemy* enemy = dynamic_cast<Enemy*>(parent);
	if (!enemy)
	{
		return ENEMY_STATE_IDLE;
	}

	// 攻撃アニメーション更新
	enemy->UpdateAttack();


	// 攻撃2の攻撃情報を取得
	const EnemyAttackInfo& normalAttackInfo2 = g_EnormalattackInfos[1];

	// 現在の攻撃フレーム
	m_CurrentAnimCount++;

	// アニメーション終了フレーム
	int EndAnim = parent->GetAnimator()->GetAnimationClip("ENormalAttack2")->GetEndFrame();

	///--- 踏み込み処理 ---///
	const int StepStart  = normalAttackInfo2.stepStartFrame;
	const int StepEnd    = normalAttackInfo2.stepEndFrame;
	const float StepMove = normalAttackInfo2.stepMovePerFrame;

	if (m_CurrentAnimCount >= StepStart && m_CurrentAnimCount <= StepEnd)
	{
		UpdateMoveSkillEnemy(parent, StepMove);
	}
	else
	{
		enemy->ClearAttackMove();
	}
	
	//  攻撃2の当たり判定
	const int HitStart = normalAttackInfo2.startFrame;
	const int HitEnd   = normalAttackInfo2.endFrame;

	if (m_CurrentAnimCount >= HitStart && m_CurrentAnimCount <= HitEnd)
	{
		enemy->CheckAttackHit();
	}

	///--- エフェクト再生 ---// effectFrame を追加するなら attackInfo に入れることも可能

// 攻撃が剣を振り抜くフレーム
	const int effectFrame = normalAttackInfo2.effectFrame;

	if (!enemy->IsEffectPlayed() && m_CurrentAnimCount == effectFrame)
	{
		VECTOR swordTipPos = enemy->GetWeapon()->GetTipWorldPos();// 剣先の位置

		// エフェクトパラメータ設定
		EffectParam param;
		param.pos = swordTipPos;

		// プレイヤーの向きに合わせる
		param.rot = enemy->GetRot();

		param.rot.z = DX_PI_F / 2;

		// Effekseer の向き補正（※エフェクトが上を向く問題の対策）
		param.rotOffset = VGet(0.0f, 0.0f, 100.0f);

		// 太さ・長さ調整（斬撃用）
		param.scale = VGet(70.0f, 70.0f, 70.0f);

		int res = EffectManager::Instance().PlayEffect("Resource/Effect/SwordEffect/Basic/PRightAttack.efkefc", param);

		if (res == -1)
		{
			MessageBox(NULL, "エフェクトの読み込みに失敗しました", "Error", MB_OK | MB_ICONERROR);
		}

		enemy->SetEffectPlayed();
	}
	
	// 攻撃が終わったらクールダウンへ 
	if (enemy->IsAttacking())
	{	
		return ENEMY_STATE_NORMALATTACK2;
	}

	// 攻撃終了後：猶予消費
	enemy->UpdateVComboTime();

	// 猶予が残っていれば最終段へ
	if (enemy->CanComboContinue())
	{
		enemy->ResetAttackResult();   // 次段へ行くので結果クリア
		return ENEMY_STATE_ATTACKREADY3;
	}

	if (enemy->DidHitPlayer())
	{
		enemy->SetComboBroken(true);
	}

	enemy->ResetCombo();
	return ENEMY_STATE_COOLDOWN;
}

//-----------------------------------------------------------------------------------------
// 通常攻撃３状態
//-----------------------------------------------------------------------------------------
void ESNormalAttack3::OnEnter(GameObject* parent)
{
	// Enemy型にキャスト（Animatorにアクセスするため）
	Enemy* enemy = dynamic_cast<Enemy*>(parent);
	if (!enemy)
	{
		return;
	}

	enemy->SetMoving(false);
	enemy->SetRun(false);

	// Attack3 の情報をセット
	enemy->SetLastAttackInfo(&g_EnormalattackInfos[2]);

	// 攻撃開始
	enemy->StartAttack(3);

	// 攻撃アニメーションを再生
	enemy->GetAnimator()->SetAnimation("ENormalAttack3");

	SoundManager::Instance().PlaySE("Resource/Sound/GameMain/EnemySE/ENormalAttack3.mp3");

	m_CurrentAnimCount = 0;
}

void ESNormalAttack3::OnExit(GameObject* parent)
{
	Enemy* enemy = dynamic_cast<Enemy*>(parent);
	if (!enemy)
	{
		return;
	}
	// 攻撃終了処理
	enemy->EndAttack();

	// 踏み込み移動リセット
	enemy->ClearAttackMove();

	// コンボはここで完全リセット
	enemy->ResetCombo();

}

int ESNormalAttack3::Update(GameObject* parent)
{
	Enemy* enemy = dynamic_cast<Enemy*>(parent);
	if (!enemy)
	{
		return ENEMY_STATE_IDLE;
	}

	// 攻撃アニメ更新
	enemy->UpdateAttack();

	// 攻撃3の攻撃情報を取得
	const EnemyAttackInfo& normalAttackInfo3 = g_EnormalattackInfos[2];

	// 現在の攻撃フレーム
	m_CurrentAnimCount++;

	// アニメーション終了フレーム
	int EndAnim = parent->GetAnimator()->GetAnimationClip("ENormalAttack3")->GetEndFrame();

	///--- 踏み込み処理 ---///
	const int StepStart = normalAttackInfo3.stepStartFrame;
	const int StepEnd = normalAttackInfo3.stepEndFrame;
	const float StepMove = normalAttackInfo3.stepMovePerFrame;

	if (m_CurrentAnimCount >= StepStart && m_CurrentAnimCount <= StepEnd)
	{
		// Enemy用の踏み込み移動
		UpdateMoveSkillEnemy(parent, StepMove);
	}
	else
	{
		enemy->ClearAttackMove();
	}


	//  攻撃2の当たり判定
	const int HitStart = normalAttackInfo3.startFrame;
	const int HitEnd = normalAttackInfo3.endFrame;

	if (m_CurrentAnimCount >= HitStart && m_CurrentAnimCount <= HitEnd)
	{
		enemy->CheckAttackHit();
	}

	// 攻撃中は維持
	if (enemy->IsAttacking())
	{
		return ENEMY_STATE_NORMALATTACK3;
	}

	// ヒットしていればノックバック
	if (enemy->DidHitPlayer())
	{
		enemy->SetComboBroken(true);
	}

	// 最終段は必ずクールダウン
	return ENEMY_STATE_COOLDOWN;
}

//-----------------------------------------------------------------------------------------
//  通常攻撃１の予備動作状態
//-----------------------------------------------------------------------------------------
void ESAttackReady1::OnEnter(GameObject* parent)
{
	// Enemy型にキャスト（Animatorにアクセスするため）
	Enemy* enemy = dynamic_cast<Enemy*>(parent);
	if (!enemy)
	{
		return;
	}

	enemy->SetMoving(false);
	enemy->SetRun(false);

	parent->SetSpeed(0.0f);

	enemy->SetReadyTime(15.0f); // 15フレーム溜め

	enemy->GetAnimator()->SetAnimation("EAttackReady1");
}

void ESAttackReady1::OnExit(GameObject* parent)
{
	// Enemy型にキャスト（Animatorにアクセスするため）
	Enemy* enemy = dynamic_cast<Enemy*>(parent);
	if (!enemy)
	{
		return;
	}
}

int ESAttackReady1::Update(GameObject* parent)
{
	Enemy* enemy = dynamic_cast<Enemy*>(parent);
	if (!enemy)
	{
		return ENEMY_STATE_IDLE;
	}

	enemy->UpdateReadyTime();

	// 途中で範囲外なら追従へ
	if (!enemy->AttackRange())
	{
		return ENEMY_STATE_COOLDOWN;
	}

	// 溜めが終わったら本攻撃
	if (enemy->IsReadyFinished())
	{
		return ENEMY_STATE_NORMALATTACK1;
	}

	return ENEMY_STATE_ATTACKREADY1;
}

//-----------------------------------------------------------------------------------------
//  通常攻撃２の予備動作状態
//-----------------------------------------------------------------------------------------
void ESAttackReady2::OnEnter(GameObject* parent)
{
	// Enemy型にキャスト（Animatorにアクセスするため）
	Enemy* enemy = dynamic_cast<Enemy*>(parent);
	if (!enemy)
	{
		return;
	}

	enemy->SetMoving(false);
	enemy->SetRun(false);

	parent->SetSpeed(0.0f);

	enemy->SetReadyTime(10.0f); // 15フレーム溜め

	enemy->GetAnimator()->SetAnimation("EAttackReady2");
}

void ESAttackReady2::OnExit(GameObject* parent)
{
	// Enemy型にキャスト（Animatorにアクセスするため）
	Enemy* enemy = dynamic_cast<Enemy*>(parent);
	if (!enemy)
	{
		return;
	}
}

int ESAttackReady2::Update(GameObject* parent)
{
	Enemy* enemy = dynamic_cast<Enemy*>(parent);
	if (!enemy)
	{
		return ENEMY_STATE_IDLE;
	}

	enemy->UpdateReadyTime();

	// 途中で範囲外なら索敵へ
	if (!enemy->AttackRange())
	{
		return ENEMY_STATE_COOLDOWN;
	}

	// 溜めが終わったら本攻撃
	if (enemy->IsReadyFinished())
	{
		return ENEMY_STATE_NORMALATTACK2;
	}

	return ENEMY_STATE_ATTACKREADY2;
}


//-----------------------------------------------------------------------------------------
//  通常攻撃３の予備動作状態
//-----------------------------------------------------------------------------------------
void ESAttackReady3::OnEnter(GameObject* parent)
{
	// Enemy型にキャスト（Animatorにアクセスするため）
	Enemy* enemy = dynamic_cast<Enemy*>(parent);
	if (!enemy)
	{
		return;
	}

	enemy->SetMoving(false);
	enemy->SetRun(false);

	parent->SetSpeed(0.0f);

	enemy->SetReadyTime(20.0f); // 15フレーム溜め

	enemy->GetAnimator()->SetAnimation("EAttackReady3");
}

void ESAttackReady3::OnExit(GameObject* parent)
{
	// Enemy型にキャスト（Animatorにアクセスするため）
	Enemy* enemy = dynamic_cast<Enemy*>(parent);
	if (!enemy)
	{
		return;
	}
}

int ESAttackReady3::Update(GameObject* parent)
{
	Enemy* enemy = dynamic_cast<Enemy*>(parent);
	if (!enemy)
	{
		return ENEMY_STATE_IDLE;
	}

	enemy->UpdateReadyTime();

	// 途中で範囲外なら索敵へ
	if (!enemy->AttackRange())
	{
		return ENEMY_STATE_COOLDOWN;
	}

	// 溜めが終わったら本攻撃
	if (enemy->IsReadyFinished())
	{
		return ENEMY_STATE_NORMALATTACK3;
	}

	return ENEMY_STATE_ATTACKREADY3;
}

//-----------------------------------------------------------------------------------------
// クールダウン状態
//-----------------------------------------------------------------------------------------
void ESCoolDown::OnEnter(GameObject* parent)
{
	// Enemy型にキャスト（Animatorにアクセスするため）
	Enemy* enemy = dynamic_cast<Enemy*>(parent);
	if (!enemy)
	{
		return;
	}

	enemy->SetMoving(false);
	enemy->SetRun(false);

	float coolTime = 20.0; // デフォルト


	if (const EnemyAttackInfo* info = enemy->GetLastAttackInfo())
	{
		if (info)
		{
			coolTime = info->CoolDownTime;
		}
	}

	// クールダウン時間をセット
	enemy->SetCoolDownTimer(coolTime);

	// クールダウン用アニメーションを再生
	enemy->GetAnimator()->SetAnimation("ECoolDown");

	parent->SetSpeed(0.0f);

	// 一度使った結果はリセット
	//enemy->ClearComboBroken();
	enemy->ResetAttackResult();
}

void ESCoolDown::OnExit(GameObject* parent)
{
	 Enemy* enemy = dynamic_cast<Enemy*>(parent);
    if (!enemy)
    {
        return;
    }

    enemy->ClearLastAttackInfo();
}

int ESCoolDown::Update(GameObject* parent)
{
	Enemy* enemy = dynamic_cast<Enemy*>(parent);
	if (!enemy)
	{
		return ENEMY_STATE_IDLE;
	}

	// クールダウン時間を更新
	enemy->UpdateCoolDown();

	// クールダウン終わったら待機へ
	if (enemy->EndCoolDown())
	{
		return ENEMY_STATE_IDLE;
	}

	// 継続
	return ENEMY_STATE_COOLDOWN;
}
