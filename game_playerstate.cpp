#include "game_playerstate.h"
#include "Master.h"
#include "game_player.h"
#include "game_enemy.h"
#include "InputManager.h"
#include <cmath>
#include "SoundManager.h"
#include "EffectManager.h"

//---------------------------------------------
// 【共通関数】入力に応じて移動処理を行う
//---------------------------------------------
void PUpdateMove(GameObject* parent, float speed, bool requireDash)
{
	// GameObject内のPlayerを判別する。
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}

	///--- ダッシュ条件チェック ---///
	if (requireDash)
	{
		// ダッシュ必須なのにダッシュ入力がない → 移動しない
		if (!InputManager::IsDashPress())
		{
			parent->SetSpeed(0.0f);
			return;
		}
	}
	
	///--- 移動入力取得（キーボード + パッド統合）---///
	VECTOR inputDir = InputManager::GetMoveDir();
	player->SetMoving(VSize(inputDir) > 0.001f);

	///--- カメラ取得 ---///
	GameObject* camera = Master::objectManager->GetObjectByTag("camera");
	if (!camera)
	{
		return;
	}

	float camY = camera->GetRot().y;

	// 現在の移動方向（入力なし時の向き保持用）
	VECTOR moveDir = parent->GetDir();

	
	// 入力がある場合：移動処理
	if (player->GetMoving())
	{
		// 入力方向を正規化
		inputDir = VNorm(inputDir);

		// カメラ基準に変換
		moveDir.x = inputDir.x * cosf(camY) + inputDir.z * sinf(camY);
		moveDir.z = -inputDir.x * sinf(camY) + inputDir.z * cosf(camY);
		moveDir.y = 0.0f;

		// 向き・速度反映
		parent->SetDir(moveDir);
		parent->SetSpeed(speed);
	}
	else
	{
		// 入力なし → 停止（向きは維持）
		parent->SetSpeed(0.0f);
	}

	
	///--- 向き制御 ---///
	if (player->IsLockOn() && player->GetLockOnTarget())
	{
		// ロックオン中は常にターゲット方向
		player->LockOnDir();
	}
	else
	{
		// 非ロックオン時：移動方向に向く
		if (VSize(moveDir) > 0.001f)
		{
			float rotY = atan2(-moveDir.x, -moveDir.z);
			parent->SetRot(VGet(0.0f, rotY, 0.0f));
		}
	}
}

//----------------------------------------------
// 【共通関数】ロックオン中の移動処理
//------------------------------------------------
bool UpdateMoveLockOn(GameObject* parent, float speed, bool requireDash)
{
	Player* player = dynamic_cast<Player*>(parent);
	
	if (!player)
	{
		return false;
	}

	///--- ロックオン対象チェック ---///
	GameObject* target = player->GetLockOnTarget();
	if (!target)
	{
		parent->SetSpeed(0.0f);
		return false;
	}

	///--- ダッシュ条件チェック ---///
	if (requireDash)
	{
		if (!InputManager::IsDashPress())
		{
			parent->SetSpeed(0.0f);
			return false;
		}
	}

	///--- 移動入力取得（WASD + パッド統合）---///
	VECTOR inputDir = InputManager::GetMoveDir();
	if (VSize(inputDir) <= 0.001f)
	{
		parent->SetSpeed(0.0f);
		return false;
	}

	
	///--- 敵方向を基準に移動方向を変換 ---///
	VECTOR playerPos = player->GetPos();
	VECTOR enemyPos = target->GetPos();

	// 敵方向（Y回転）
	float enemyDirY = atan2f(enemyPos.x - playerPos.x, enemyPos.z - playerPos.z);

	// 入力方向を敵基準で回転
	VECTOR moveDir;
	moveDir.x = inputDir.x * cosf(enemyDirY) + inputDir.z * sinf(enemyDirY);
	moveDir.z = -inputDir.x * sinf(enemyDirY) + inputDir.z * cosf(enemyDirY);
	moveDir.y = 0.0f;

	// 移動反映
	parent->SetDir(moveDir);
	parent->SetSpeed(speed);

	// 向きは常に敵方向
	player->LockOnDir();

	
	///--- モデル更新---///
	if (player->GetModel())
	{
		player->GetModel()->UpdateBoxTransform();
	}

	return true; // 移動あり
}

//----------------------------------------------
// 【共通関数】スキルの移動
//------------------------------------------------
void UpdateMoveSkill(GameObject* parent, float moveAmount)
{
	// Player確認
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}

	// FSM確認
	FSM* fsm = player->GetFSM();
	if (!fsm)
	{
		return;
	}

	// 壁ヒット時は回避中断
	if (player->GetHitWall())
	{
		player->ClearAttackMove();
		return;
	}

	// スキル前方固定 
	//VECTOR dir = VGet(0, 0, 1);

	// プレイヤーの向いている方向を基準にする
	float playerY = parent->GetRot().y;

	VECTOR moveDir;
	moveDir.x = sinf(playerY);
	moveDir.z = cosf(playerY);
	moveDir.y = 0.0f;

	// 正規化
	moveDir = VNorm(moveDir);

	VECTOR skillMove;
	skillMove.x = -moveDir.x * moveAmount;
	skillMove.y = 0.0f;
	skillMove.z = -moveDir.z * moveAmount;

	player->SetAttackMove(skillMove);

	// ロックオン中は常に敵方向を向く
	if (player->IsLockOn() && player->GetLockOnTarget())
	{
		player->LockOnDir();
	}
}

//---------------------------------------------
// 【共通関数】入力に応じて回避処理を行う
//---------------------------------------------
int UpdateAvoid(GameObject* parent, VECTOR inputDir, float speed)
{
	// Player / FSM / Camera チェック
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return PLAYER_STATE_IDLE;
	}

	FSM* fsm = player->GetFSM();
	if (!fsm)
	{
		return PLAYER_STATE_IDLE;
	}

	GameObject* cameraObj = Master::objectManager->GetObjectByTag("camera");
	if (!cameraObj)
	{
		return PLAYER_STATE_IDLE;
	}


	// スキル入力ブロック（1フレーム）
	if (player->IsSkillInputBlocked())
	{
		parent->SetSpeed(0.0f);
		player->ClearSkillInputBlock(); // 1フレームだけブロック
		return PLAYER_STATE_IDLE;
	}

	// 壁ヒット時は回避中断
	if (player->GetHitWall())
	{
		player->ClearAvoidMove();
		return PLAYER_STATE_IDLE;
	}


	// 回避方向決定
	VECTOR dir = inputDir;

	// 入力なし → 前方回避（カメラ背面方向）
	if (fabsf(dir.x) < 0.001f && fabsf(dir.z) < 0.001f)
	{
		float camY = cameraObj->GetRot().y;
		dir.x = -sinf(camY);
		dir.z = -cosf(camY);
		dir.y = 0.0f;
	}

	// 正規化
	dir = VNorm(dir);

	// カメラY回転に基づき移動方向をワールド座標で計算
	float camY = cameraObj->GetRot().y;

	VECTOR moveDir;
	moveDir.x = dir.x * cosf(camY) + dir.z * sinf(camY);
	moveDir.z = -dir.x * sinf(camY) + dir.z * cosf(camY);
	moveDir.y = 0.0f;


	// プレイヤーの向きベクトルとしてセット
	player->SetDir(moveDir);


	// アニメーションフレーム管理
	float* animCount = nullptr;
	int currentState = fsm->GetCurrentState();


	switch (currentState)
	{
	case PLAYER_STATE_FORWARDSTEP:
		animCount = &(player->GetForwardStepAnimCount());
		break;

	case PLAYER_STATE_BACKSTEP:
		animCount = &(player->GetBackStepAnimCount());
		break;

	case PLAYER_STATE_RIGHTSTEP:
		animCount = &(player->GetRightStepAnimCount());
		break;

	case PLAYER_STATE_LEFTSTEP:
		animCount = &(player->GetLeftStepAnimCount());
		break;

	default:
		break;
	}
	float moveAmount = 0.0f;

	if (animCount)
	{
		// フレームを1進める
		(*animCount)++;

		// 瞬間回避速度調整
		// 3フレーム目だけ大きく動かし、それ以外は遅く
		moveAmount = (*animCount == 3) ? 350.0f : 30.0f;

		/*
		   // 瞬間回避速度調整（if-else版）
		   // 3フレーム目だけ高速、それ以外は低速
		   if (*animCount == 3)
		   {
			   moveSpeed = 2000.0f; // 瞬間的に大きく移動
		   }
		   else
		   {
			   moveSpeed = 200.0f;  // それ以外は遅く移動
		   }
		*/

		// アニメ終了判定
		AnimationClip* clip = nullptr;

		switch (currentState)
		{
		case PLAYER_STATE_FORWARDSTEP:
			clip = player->GetAnimator()->GetAnimationClip("ForwardStep");
			break;

		case PLAYER_STATE_BACKSTEP:
			clip = player->GetAnimator()->GetAnimationClip("BackStep");
			break;

		case PLAYER_STATE_RIGHTSTEP:
			clip = player->GetAnimator()->GetAnimationClip("RightStep");
			break;

		case PLAYER_STATE_LEFTSTEP:
			clip = player->GetAnimator()->GetAnimationClip("LeftStep");
			break;

		default: break;
		}

		if (clip && *animCount >= clip->GetEndFrame())
		{
			player->ClearAvoidMove();
			return PLAYER_STATE_IDLE;	// アニメ終了でIdleに戻す
		}
	}

	// 回避移動をセット
	VECTOR avoidMove;
	avoidMove.x = moveDir.x * moveAmount;
	avoidMove.y = 0.0f;
	avoidMove.z = moveDir.z * moveAmount;

	player->SetAvoidMove(avoidMove);


	///--- 向き更新（カメラ基準）---///
	float rotY = cameraObj->GetRot().y; // デフォルトはカメラ向き

	switch (currentState)
	{
	case PLAYER_STATE_FORWARDSTEP:
		// 前方回避 → カメラ向き
		rotY = cameraObj->GetRot().y + DX_PI;;
		break;

	case PLAYER_STATE_BACKSTEP:
		// 後方回避 → カメラ背面
		rotY = cameraObj->GetRot().y; // 180度反転
		break;

	case PLAYER_STATE_RIGHTSTEP:
		// 右回避 → カメラ右方向
		rotY = cameraObj->GetRot().y - DX_PI / 2.0f;
		break;

	case PLAYER_STATE_LEFTSTEP:
		// 左回避 → カメラ左方向
		rotY = cameraObj->GetRot().y + DX_PI / 2.0f;
		break;

	default:
		break;
	}

	player->SetRot(VGet(0.0f, rotY, 0.0f));

	return currentState;
}


//-----------------------------------------------------------------------------------------
// Idle（待機）状態
//-----------------------------------------------------------------------------------------
void PSIdle::OnEnter(GameObject* parent)
{
	// Player型にキャスト（Animatorにアクセスするため）
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}

	// 待機アニメーションを再生
	player->GetAnimator()->SetAnimation("Idle");

	// スピードのセット
	parent->SetSpeed(0.0f);
}

void PSIdle::OnExit(GameObject* parent)
{
	// 特に処理なし
}


int PSIdle::Update(GameObject* parent)
{
	// --- 入力チェック --- //
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return PLAYER_STATE_IDLE;
	}

	///--- 回避処理 ---///
	if (InputManager::IsAvoidDown())
	{
		VECTOR dir = InputManager::GetMoveDir();

		// 入力方向で回避方向を決定
		if (fabsf(dir.x) < 0.01f && fabsf(dir.z) < 0.01f)
		{
			return PLAYER_STATE_FORWARDSTEP;
		}
		else if (fabsf(dir.z) > fabsf(dir.x))
		{
			return (dir.z > 0) ? PLAYER_STATE_FORWARDSTEP : PLAYER_STATE_BACKSTEP;
		}
		else
		{
			return (dir.x > 0) ? PLAYER_STATE_RIGHTSTEP : PLAYER_STATE_LEFTSTEP;
		}
	}


	///--- Attack関係 ---///

	// Xキーが押されていたらAttack1状態へ遷移
	if (InputManager::IsRightAttackDown())
	{
		return PLAYER_STATE_RIGHTATTACK1;
	}

	// 強攻撃派生用 Z キー
	if (InputManager::IsHeavyAttackDown())
	{
		return PLAYER_STATE_HEAVYATTACK1;
	}

	///--- スキル関係 ---///
	if (InputManager::IsChargeSkillDown())
	{
		return PLAYER_STATE_CHATGEATTACK;
	}

	if (InputManager::IsWideSkillDown())
	{
		return PLAYER_STATE_WIDEATTACK;
	}

	///--- ガード ---///
	if (InputManager::IsGuardPress())
	{
		return PLAYER_STATE_GUARD;
	}

	///--- ジャンプ ---///
	if (InputManager::IsJumpPress())
	{
		return PLAYER_STATE_JUMPUP;
	}


	///--- ロックオン ---///
	if (InputManager::IsLockOnDown())
	{
		player->UpdateEnemiesInRange();
		if (player->HasEnemiesInRange())
		{
			return PLAYER_STATE_LOCKON;
		}
	}

	///--- 移動 ---///
	if (InputManager::IsMove())
	{
		if (InputManager::IsDashPress())
		{
			return PLAYER_STATE_RUN;
		}
		return PLAYER_STATE_WALK;
	}

	return PLAYER_STATE_IDLE;
}


//------------------------------------------------------------------------------------------
// Walk（歩き）状態
//------------------------------------------------------------------------------------------
void PSWalk::OnEnter(GameObject* parent)
{
	// Player型にキャストしてアニメーション再生
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}

	//SoundManager::Instance().PlaySE("Resource/Sound/GameMain/PlayerSE/PWalk.mp3");// WalkSE 

	player->GetAnimator()->SetAnimation("Walk");

	// 歩き状態フラグ
	player->SetMoving(true);
	player->SetRun(false);
}

void PSWalk::OnExit(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}
	player->SetMoving(false);
	player->SetRun(false);

}

int PSWalk::Update(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{

		return PLAYER_STATE_IDLE;
	}

	// --- 入力が無ければIdleへ ---
	if (!InputManager::IsMove())
	{
		//SoundManager::Instance().StopSE("Resource/Sound/GameMain/PlayerSE/PWalk.mp3");// WalkSE 
		player->SetMoving(false);
		return PLAYER_STATE_IDLE;

	}

	// --- Shift押下でRunへ ---
	if (InputManager::IsDashPress())
	{
		return PLAYER_STATE_RUN;
	}

	// --- SpaceでJumpへ ---
	if (InputManager::IsJumpPress())
	{
		//SoundManager::Instance().StopSE("Resource/Sound/GameMain/PlayerSE/PWalk.mp3");// WalkSE 
		return PLAYER_STATE_JUMPUP;
	}

	///--- ロックオン ---///
	if (InputManager::IsLockOnDown())
	{
		player->UpdateEnemiesInRange();

		if (player->HasEnemiesInRange())
		{

			return PLAYER_STATE_LOCKON;
		}
	}

	///--- 回避処理 ---///
	if (InputManager::IsAvoidDown())
	{
		VECTOR dir = InputManager::GetMoveDir();

		if (fabsf(dir.x) < 0.01f && fabsf(dir.z) < 0.01f)
		{
			return PLAYER_STATE_FORWARDSTEP;
		}
		else if (fabsf(dir.z) > fabsf(dir.x))
		{
			return (dir.z > 0) ? PLAYER_STATE_FORWARDSTEP : PLAYER_STATE_BACKSTEP;
		}
		else
		{
			return (dir.x > 0) ? PLAYER_STATE_RIGHTSTEP : PLAYER_STATE_LEFTSTEP;
		}
	}

	///--- Attack関係 ---///
	if (InputManager::IsRightAttackDown())
	{
		parent->SetSpeed(0.0f);
		return PLAYER_STATE_RIGHTATTACK1;
	}

	if (InputManager::IsHeavyAttackDown())
	{
		parent->SetSpeed(0.0f);
		return PLAYER_STATE_HEAVYATTACK1;
	}

	///--- スキル関係 ---///
	if (InputManager::IsChargeSkillDown())
	{
		parent->SetSpeed(0.0f);
		return PLAYER_STATE_CHATGEATTACK;
	}

	if (InputManager::IsWideSkillDown())
	{
		parent->SetSpeed(0.0f);
		return PLAYER_STATE_WIDEATTACK;
	}

	///--- ガード処理 ---///
	if (InputManager::IsGuardPress())
	{
		parent->SetSpeed(0.0f);
		return PLAYER_STATE_GUARD;
	}


	// --- 移動更新 ---
	PUpdateMove(parent, 8.0f, false);

	player->SetMoving(true);
	player->SetRun(false);
   
	// 現在はWalk状態のまま
	return PLAYER_STATE_WALK;
}


//---------------------------------------------------------------------------------
// Run（走り）状態
//---------------------------------------------------------------------------------
void PSRun::OnEnter(GameObject* parent)
{
	// Player型にキャストしてアニメーション再生
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}
	
	player->SetRun(true);
	player->SetMoving(true);
	
	player->GetAnimator()->SetAnimation("Run");
}

void PSRun::OnExit(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}

	player->SetMoving(false);
	player->SetRun(false);
}

int PSRun::Update(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return PLAYER_STATE_IDLE;
	}

	///--- 回避処理 ---///
	if (InputManager::IsAvoidDown())
	{
		VECTOR dir = InputManager::GetMoveDir();

		if (fabsf(dir.x) < 0.01f && fabsf(dir.z) < 0.01f)
		{
			return PLAYER_STATE_FORWARDSTEP;
		}
		else if (fabsf(dir.z) > fabsf(dir.x))
		{
			return (dir.z > 0) ? PLAYER_STATE_FORWARDSTEP : PLAYER_STATE_BACKSTEP;
		}
		else
		{
			return (dir.x > 0) ? PLAYER_STATE_RIGHTSTEP : PLAYER_STATE_LEFTSTEP;
		}
	}

	///--- Attack関係 ---///
	if (InputManager::IsRightAttackDown())
	{
		return PLAYER_STATE_RIGHTATTACK1;
	}

	if (InputManager::IsHeavyAttackDown())
	{
		return PLAYER_STATE_HEAVYATTACK1;
	}

	///--- スキル関係 ---///
	if (InputManager::IsChargeSkillDown())
	{
		return PLAYER_STATE_CHATGEATTACK;
	}

	if (InputManager::IsWideSkillDown())
	{
		return PLAYER_STATE_WIDEATTACK;
	}

	///--- ガード処理 ---///
	if (InputManager::IsGuardPress())
	{
		return PLAYER_STATE_GUARD;
	}


	///--- ジャンプ処理 ---///
	if (InputManager::IsJumpPress())
	{
		return PLAYER_STATE_JUMPUP;
	}

	///--- 移動していなければ Idle ---///
	if (!InputManager::IsMove())
	{
		player->SetMoving(false);
		player->SetRun(false);
		return PLAYER_STATE_IDLE;
	}

	///--- ダッシュ解除 → Walk ---///
	if (!InputManager::IsDashPress())
	{
		player->SetRun(false);
		player->SetMoving(true);
		return PLAYER_STATE_WALK;
	}

	// --- 移動更新（Shift押し必須）---
	PUpdateMove(parent, 15.0f, true);

	player->SetRun(true);
	player->SetMoving(true);

	// 現在はWalk状態のまま
	return PLAYER_STATE_RUN;
}


//--------------------------------------------------------------------------
// JumpUP状態
//---------------------------------------------------------------------------
void PSJumpUp::OnEnter(GameObject* parent)
{
	// Player型にキャストしてアニメーション再生
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}

	player->GetAnimator()->SetAnimation("JumpUp");

	player->StartJump(15.0f);

	SoundManager::Instance().PlaySE("Resource/Sound/GameMain/PlayerSE/PJump_Up.mp3"); // JumpUpSE 
}


void PSJumpUp::OnExit(GameObject* parent)
{
	// 特に何もしない（拡張用に残しておく）
}


int PSJumpUp::Update(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return PLAYER_STATE_IDLE;
	}
	
	// 空中移動も許可
	PUpdateMove(parent, 5.0f, false);
	
	// 落下に入ったら（上昇が終わったら）
	if (player->GetVelocityY() <= 0.0f)
	{
		return PLAYER_STATE_JUMPFALL; // ← あれば
	}

	return PLAYER_STATE_JUMPUP;
}

//--------------------------------------------------------------------------
// JumpFall状態
//---------------------------------------------------------------------------
void  PSJumpFall::OnEnter(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}

	player->GetAnimator()->SetAnimation("JumpFall");


}

void  PSJumpFall::OnExit(GameObject* parent)
{
	// 何もしない（速度・位置に一切触らない）
}

int PSJumpFall::Update(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return PLAYER_STATE_IDLE;
	}

	// 空中制御（横移動のみ）
	PUpdateMove(parent, 5.0f, false);

	// 着地したら Idle
	if (player->GetGround())
	{
		SoundManager::Instance().PlaySE("Resource/Sound/GameMain/PlayerSE/PJump_Land.mp3"); // JumLandingpSE 

		return PLAYER_STATE_IDLE;
	}

	// 落下継続
	return PLAYER_STATE_JUMPFALL;
}


//------------------------------------------------------------------------
// 前方回避状態
//------------------------------------------------------------------------
void PSForwardStep::OnEnter(GameObject* parent)
{
	// Player型にキャストしてアニメーション再生
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return ;
	}

	player->GetAnimator()->SetAnimation("ForwardStep");

	// 無敵状態を設定（CharaBaseの関数をPlayerから呼ぶ）
	player->SetInvincible(20);

	// フレームカウントをリセット
	player->GetForwardStepAnimCount() = 0;

	SoundManager::Instance().PlaySE("Resource/Sound/GameMain/PlayerSE/PStep.mp3"); // StepSE 


}

void PSForwardStep::OnExit(GameObject* parent)
{
	// 回避フレームカウントをリセット
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}
	player->ClearAvoidMove();

	player->GetForwardStepAnimCount() = 0;
}

int PSForwardStep::Update(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return PLAYER_STATE_IDLE;
	}

	// 無敵時間更新
	player->UpdateInvincible();

	// 前方（カメラ基準）
	VECTOR dir = VGet(0.0f, 0.0f, 1.0f);

	// 回避処理
	int FStepState = UpdateAvoid(parent, dir, 0.0f);

	return FStepState;
}



//------------------------------------------------------------------------
// 後方回避状態
//------------------------------------------------------------------------
void PSBackStep::OnEnter(GameObject* parent)
{
	// Player型にキャストしてアニメーション再生
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}
	player->GetAnimator()->SetAnimation("BackStep");

	player->SetInvincible(20);

		// フレームカウントをリセット
	player->GetBackStepAnimCount() = 0;

	SoundManager::Instance().PlaySE("Resource/Sound/GameMain/PlayerSE/PStep.mp3"); // StepSE 
}

void PSBackStep::OnExit(GameObject* parent)
{
	// 回避フレームカウントをリセット
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}

	player->ClearAvoidMove();

	player->GetBackStepAnimCount() = 0;
}

int PSBackStep::Update(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return PLAYER_STATE_IDLE;
	}

	player->UpdateInvincible();

	// カメラ背面方向（プレイヤーから見て後方）に移動
	VECTOR dir = VGet(0.0f, 0.0f, -1.0f);

	// UpdateAvoid() で移動・回転・アニメフレーム管理・状態遷移までまとめて処理
	int BStepState = UpdateAvoid(parent, dir, 0.0f);

	return BStepState;
}

//------------------------------------------------------------------------
// 横回避（右）状態
//------------------------------------------------------------------------
void PSRightStep::OnEnter(GameObject* parent)
{
	// Player型にキャストしてアニメーション再生
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}
	player->GetAnimator()->SetAnimation("RightStep");

	player->SetInvincible(20);

	// フレームカウントをリセット
	player->GetBackStepAnimCount() = 0;

	SoundManager::Instance().PlaySE("Resource/Sound/GameMain/PlayerSE/PStep.mp3"); // StepSE 
}

void PSRightStep::OnExit(GameObject* parent)
{
	// 回避フレームカウントをリセット
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}

	player->ClearAvoidMove();

	player->GetRightStepAnimCount() = 0;
}

int PSRightStep::Update(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return PLAYER_STATE_IDLE;
	}

	player->UpdateInvincible();

	// プレイヤーから見た右方向（X=+1）を回避方向として指定
	VECTOR dir = VGet(1.0f, 0.0f, 0.0f);

	// UpdateAvoid() で移動・回転・アニメフレーム管理・状態遷移まで一括処理
	int RStepState = UpdateAvoid(parent, dir, 0.0f);

	return RStepState;
}


//------------------------------------------------------------------------
// 横回避（左）状態
//------------------------------------------------------------------------
void PSLeftStep::OnEnter(GameObject* parent)
{
	// Player型にキャストしてアニメーション再生
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}

	player->GetAnimator()->SetAnimation("LeftStep");

	player->SetInvincible(20);

	// フレームカウントをリセット
	player->GetLeftStepAnimCount() = 0;

	SoundManager::Instance().PlaySE("Resource/Sound/GameMain/PlayerSE/PStep.mp3"); // StepSE 
}

void PSLeftStep::OnExit(GameObject* parent)
{
	// 回避フレームカウントをリセット
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}

	player->ClearAvoidMove();

	player->GetLeftStepAnimCount() = 0;
}

int PSLeftStep::Update(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return PLAYER_STATE_IDLE;
	}


	player->UpdateInvincible();

	// プレイヤーから見た左方向（X=-1）を回避方向として指定
	VECTOR dir = VGet(-1.0f, 0.0f, 0.0f);

	int LStepState = UpdateAvoid(parent, dir, 0.0f);

	return LStepState;
}


//------------------------------------------------------------------------------------------------------------------
// Guard状態
//-------------------------------------------------------------------------------------------------------------------
void PSGuard::OnEnter(GameObject* parent)
{
	// Player型にキャストしてアニメーション再生
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}

	player->GetAnimator()->SetAnimation("Guard");

	player->SetGuarding(true);

	// ガード中は移動停止
	parent->SetSpeed(0.0f);

	SoundManager::Instance().PlaySE("Resource/Sound/GameMain/PlayerSE/PGuard_Assume.mp3"); // GuardAssumeSE(構え)
}

void PSGuard::OnExit(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}

	player->SetGuarding(false); // ガード解除
}

int PSGuard::Update(GameObject* parent)
{
	// parent が Player 型か確認
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return PLAYER_STATE_IDLE;
	}

	// playerじゃなくGキーが離されていたらIdel状態に戻る
	if (!InputManager::IsGuardPress())
	{
		return PLAYER_STATE_IDLE;
	}

	return PLAYER_STATE_GUARD; // 状態維持
}

// -------------------------------------------------------------------------------- -
// LockOn（ロックオン）状態
//---------------------------------------------------------------------------------
void PSLockOn::OnEnter(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}

	// ロックオン開始
	player->m_isLockOn = true;

	
	// 移動停止
	player->SetSpeed(0.0f);
	player->SetMoving(false);
	player->SetRun(false);

	// アニメーション
	player->GetAnimator()->SetAnimation("Idle");

	SoundManager::Instance().PlaySE("Resource/Sound/GameMain/PlayerSE/PLockOn.mp3"); // LockOnSE 

}

void PSLockOn::OnExit(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}

	// 念のため解除
	//player->m_isLockOn = false;
	

	// 解除時も滑り防止
	InputManager::ClearMoveInput();

	parent->SetSpeed(0.0f);
	player->SetMoving(false);
	player->SetRun(false);

	//SoundManager::Instance().StopSE("Resource/Sound/GameMain/PlayerSE/PWalk.mp3");// WalkSE 
	//SoundManager::Instance().StopSE("Resource/Sound/GameMain/PlayerSE/PRun.mp3"); // RunSE 
}

int PSLockOn::Update(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return PLAYER_STATE_IDLE;
	}



	///--- 攻撃入力（ロックオン中でも攻撃可能）---///
	// 弱攻撃
	if (InputManager::IsRightAttackDown())
	{
		return PLAYER_STATE_RIGHTATTACK1;
	}

	// 強攻撃
	if (InputManager::IsHeavyAttackDown())
	{
		return PLAYER_STATE_HEAVYATTACK1;
	}


	///--- 回避（方向は移動入力から）---///
	if (InputManager::IsAvoidDown())
	{
		VECTOR dir = InputManager::GetMoveDir();

		if (fabsf(dir.x) < 0.01f && fabsf(dir.z) < 0.01f)
		{
			return PLAYER_STATE_BACKSTEP; // 無入力は後方回避
		}
		else if (fabsf(dir.z) > fabsf(dir.x))
		{
			return (dir.z > 0) ? PLAYER_STATE_FORWARDSTEP : PLAYER_STATE_BACKSTEP;
		}
		else
		{
			return (dir.x > 0) ? PLAYER_STATE_RIGHTSTEP : PLAYER_STATE_LEFTSTEP;
		}
	}

	///--- ジャンプ入力（ロックオン中でもジャンプ可能）---///
	if (InputManager::IsJumpPress())
	{
		return PLAYER_STATE_JUMPUP;
	}

	///--- ガード ---///
	if (InputManager::IsGuardPress())
	{
		return PLAYER_STATE_GUARD;
	}


	///--- スキル ---///
	if (InputManager::IsChargeSkillDown())
	{
		return PLAYER_STATE_CHATGEATTACK;
	}

	if (InputManager::IsWideSkillDown())
	{
		return PLAYER_STATE_WIDEATTACK;
	}

	///--- ロックオン解除入力 ---///
	if (InputManager::IsLockOnDown())
	{
		player->m_releaseLockOn = true;
	}

	/// ターゲット管理
	player->UpdateEnemiesInRange();

	if (!player->GetLockOnTarget())
	{
		player->m_currentTargetIndex = 0;

		if (player->HasEnemiesInRange())
		{
			player->SetLockOnTarget(player->m_enemiesInRange[0]);
		}
	}

	///--- ターゲット切り替え ---///
	static int lockOnSwitchCool = 0;
	if (lockOnSwitchCool > 0)
	{
		lockOnSwitchCool--;
	}

	int switchDir = InputManager::GetLockOnChangeDown();

	if (switchDir != 0 && lockOnSwitchCool == 0)
	{
		player->SwitchLockOnTarget(switchDir);

		SoundManager::Instance().PlaySE("Resource/Sound/GameMain/PlayerSE/PLockOnChange.mp3");

		lockOnSwitchCool = 15; // 15フレームクール
	}


	// ロックオン維持判定
	player->UpdateLockOn();   // ← 解除判定「だけ」

	// UpdateLockOn の結果、解除されたら IDLE に戻す
	if (!player->IsLockOn())
	{
		// 強制解除でも移動を切る
		InputManager::ClearMoveInput();

		parent->SetSpeed(0.0f);
		player->SetMoving(false);
		player->SetRun(false);
		return PLAYER_STATE_IDLE;
	}

	///--- 移動（ロックオン専用）---///
	bool isRun = InputManager::IsDashPress();

	VECTOR move = InputManager::GetMoveDir();

	// デッドゾーン拡大（ドリフト対策）
	if (VSize(move) > 0.35f)
	{
		player->SetMoving(UpdateMoveLockOn(player, isRun ? 12.0f : 8.0f, false));
	}
	else
	{
		// 移動入力が小さい場合は完全停止
		player->SetSpeed(0.0f);
		player->SetMoving(false);
	}


	// 常にターゲット方向を向く
	player->LockOnDir();
	
	///--- アニメーション ---///
	if (player->GetAnimator())
	{
		if (player->GetMoving())
		{
			player->SetMoving(true);
			player->SetRun(isRun);

			const char* anim = isRun ? "Run" : "Walk";
			if (player->GetAnimator()->GetCurrentntAnimationClip() != anim)
			{
				player->GetAnimator()->SetAnimation(anim);
			}
		}
		else
		{
			player->SetMoving(false);
			player->SetRun(false);

			if (player->GetAnimator()->GetCurrentntAnimationClip() != "Idle")
			{
				player->GetAnimator()->SetAnimation("Idle");
			}
		}

		player->GetAnimator()->Update();
	}

	return PLAYER_STATE_LOCKON;
}


//-------------------------------------------
// 弱攻撃１（右振り）状態
//-------------------------------------------
void PSRightAttack1::OnEnter(GameObject* parent)
{
	// Player型にキャスト（Animatorにアクセスするため）
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}

	// 攻撃アニメーション再生
	player->GetAnimator()->SetAnimation("RightAttack1");

	// RightAttack1SE再生
	SoundManager::Instance().PlaySE("Resource/Sound/GameMain/PlayerSE/PRightAttack1.mp3"); 

	// 前の攻撃のヒット情報をクリア
	player->ClearHitTable();

	// クールダウン開始
	player->SetCoolDownTimer(60);

	m_CurrentAnimCount = 0;

	// 入力フラグ初期化
	isAttack1Pressed = false;

	player->ResetEffectFlag();
}


void PSRightAttack1::OnExit(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}

	// 踏み込み移動をリセット
	player->ClearAttackMove();

	m_CurrentAnimCount = 0;

	// 入力フラグ初期化
	isAttack1Pressed = false;

	// 攻撃中は移動停止
	parent->SetSpeed(0.0f);

	player->ResetEffectFlag();
}


int PSRightAttack1::Update(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return PLAYER_STATE_IDLE;
	}

	// クールダウン更新
	player->UpdateCoolDown();

	// 弱攻撃1の攻撃情報を取得
	const PlayerAttackInfo& rightAttackInfo1 = g_PrightattackInfos[0]; 

	///--- 入力受付 ---///

	// 次段弱攻撃入力
	if (InputManager::IsRightAttackDown())
	{
		isAttack1Pressed = true;
	}

	// 強攻撃派生（最優先）
	if (InputManager::IsHeavyAttackDown())
	{
		player->ClearAttackMove();
		return PLAYER_STATE_HEAVYATTACK1;
	}


	///--- アニメーション進行 ---///

	// 現在のアニメーションフレームのカウント
	m_CurrentAnimCount++;

	// アニメーションの終了フレームを取得
	int EndAnim = parent->GetAnimator()->GetAnimationClip("RightAttack1")->GetEndFrame();


	///--- 踏み込み処理 ---///

	// 弱攻撃1の踏み込みフレーム
	const int StepStart  = rightAttackInfo1.stepStartFrame;
	const int StepEnd    = rightAttackInfo1.stepEndFrame;
	const float StepMove = rightAttackInfo1.stepMovePerFrame;   // デバッグ用に大きめでOK

	if (m_CurrentAnimCount >= StepStart && m_CurrentAnimCount <= StepEnd)
	{
		UpdateMoveSkill(parent, StepMove);
	}
	else
	{
		player->ClearAttackMove();
	}

	// 弱攻撃1中の当たり判定
	const int HitStart = rightAttackInfo1.startFrame;
	const int HitEnd   = rightAttackInfo1.endFrame;

	if (m_CurrentAnimCount >= HitStart && m_CurrentAnimCount <= HitEnd)
	{
		player->CheckAttackHit();
	}

	///--- エフェクト再生 ---// effectFrame を追加するなら attackInfo に入れることも可能
	
	// 攻撃が剣を振り抜くフレーム
	const int effectFrame = rightAttackInfo1.effectFrame;

	if (!player->IsEffectPlayed() && m_CurrentAnimCount == effectFrame)
	{
		VECTOR swordTipPos = player->GetWeapon()->GetTipWorldPos();// 剣先の位置

		// エフェクトパラメータ設定
		EffectParam param;
		param.pos = swordTipPos;

		// プレイヤーの向きに合わせる
		param.rot = player->GetRot();

		// Effekseer の向き補正（※エフェクトが上を向く問題の対策）
		param.rotOffset = VGet(0.0f, 0.0f, 0.0f);

		// 太さ・長さ調整（斬撃用）
		param.scale = VGet(80.0f, 80.0f, 50.0f);

		int res = EffectManager::Instance().PlayEffect("Resource/Effect/SwordEffect/Basic/PRightAttack.efkefc", param);

		if (res == -1)
		{
			MessageBox(NULL, "エフェクトの読み込みに失敗しました", "Error", MB_OK | MB_ICONERROR);
		}
		player->SetEffectPlayed();
	}

	///--- コンボ判定 ---///

	// コンボ受付時間
	const int ComboStart = 10;   // ←ここからコンボ受付開始
	const int ComboEnd   = 38;   // ←ここまでに押したら次段へ繋がる

	// 現在のフレームがコンボ受付時間内かつ、現在のフレームがアニメーション終了フレーム以内
	if (m_CurrentAnimCount >= ComboStart && m_CurrentAnimCount <= ComboEnd && isAttack1Pressed == true)
	{	
		// クールダウンをリセット
		player->ResetCoolDown();

		return PLAYER_STATE_RIGHTATTACK2;
	}
	
	///--- キー入力判定　---///

	// 回避
	if (InputManager::IsAvoidDown())
	{
		player->ResetCoolDown();
		player->ClearAttackMove();

		VECTOR dir = InputManager::GetMoveDir();

		if (fabsf(dir.x) < 0.01f && fabsf(dir.z) < 0.01f)
		{
			return PLAYER_STATE_BACKSTEP;
		}
		else if (fabsf(dir.z) > fabsf(dir.x))
		{
			return (dir.z > 0) ? PLAYER_STATE_FORWARDSTEP : PLAYER_STATE_BACKSTEP;
		}
		else
		{
			return (dir.x > 0) ? PLAYER_STATE_RIGHTSTEP : PLAYER_STATE_LEFTSTEP;
		}
	}

	// ガード
	if (InputManager::IsGuardPress())
	{
		player->ResetCoolDown();
		player->ClearAttackMove();
		return PLAYER_STATE_GUARD;
	}


	/// --- アニメーション終了判定 ---///

	// アニメ終了時
	if (m_CurrentAnimCount >= EndAnim)
	{
		// 待機アニメーションを再生
		player->GetAnimator()->SetAnimation("Idle");
		player->ClearAttackMove();
		if (player->EndCoolDown())
		{
			return PLAYER_STATE_IDLE;
		}
	}

	// 入力なしなら Attack1 のまま
	return PLAYER_STATE_RIGHTATTACK1;
}



//-------------------------------------------
// 弱攻撃2（右振り）状態
//-------------------------------------------
void PSRightAttack2::OnEnter(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}

	// アニメーション再生
	player->GetAnimator()->SetAnimation("RightAttack2");

	SoundManager::Instance().PlaySE("Resource/Sound/GameMain/PlayerSE/PRightAttack2.mp3"); // RightAttack1SE

	// Hitテーブルをリセット（Attack1→Attack2で再ヒットできるように）
	player->ClearHitTable();

	// 攻撃後硬直
	player->SetCoolDownTimer(60);

	// 攻撃中は移動停止
	parent->SetSpeed(0.0f);

	// フレーム管理初期化
	m_CurrentAnimCount = 0.0f;

	isAttack2Pressed = false;

	player->ResetEffectFlag();
}

void PSRightAttack2::OnExit(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}


	m_CurrentAnimCount = 0.0f;

	isAttack2Pressed = false;

	player->ResetEffectFlag();
}

int  PSRightAttack2::Update(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return PLAYER_STATE_IDLE;
	}

	// 攻撃アニメーション更新
	player->UpdateCoolDown();

	// 弱攻撃2の攻撃情報を取得
	const PlayerAttackInfo& rightAttackInfo2 = g_PrightattackInfos[1];


	///--- 入力受付 ---///
	if (InputManager::IsRightAttackDown())
	{
		isAttack2Pressed = true;
	}

	// 強攻撃派生
	if (InputManager::IsHeavyAttackDown())
	{
		player->ClearAttackMove();
		return PLAYER_STATE_HEAVYATTACK1;
	}


	///--- アニメーション ---///
	m_CurrentAnimCount++;

	// アニメ終了フレーム
	int EndAnim = parent->GetAnimator()->GetAnimationClip("RightAttack2")->GetEndFrame();

	///--- 踏み込み処理 ---///
	const int StepStart  = rightAttackInfo2.stepStartFrame;
	const int StepEnd    = rightAttackInfo2.stepEndFrame;
	const float StepMove = rightAttackInfo2.stepMovePerFrame;

	if (m_CurrentAnimCount >= StepStart && m_CurrentAnimCount <= StepEnd)
	{
		UpdateMoveSkill(parent, StepMove);
	}
	else
	{
		player->ClearAttackMove();
	}

	// 弱攻撃2中の当たり判定
	const int HitStart = rightAttackInfo2.startFrame;
	const int HitEnd   = rightAttackInfo2.endFrame;

	if (m_CurrentAnimCount >= HitStart && m_CurrentAnimCount <= HitEnd)
	{
		player->CheckAttackHit();
	}

   ///--- エフェクト再生 ---// 

   // 攻撃が剣を振り抜くフレーム
	const int effectFrame = rightAttackInfo2.effectFrame;

	if (!player->IsEffectPlayed() && m_CurrentAnimCount == effectFrame)
	{
		VECTOR swordTipPos = player->GetWeapon()->GetTipWorldPos();// 剣先の位置

		// エフェクトパラメータ設定
		EffectParam param;
		param.pos = swordTipPos;

		// プレイヤーの向きに合わせる
		param.rot = player->GetRot();
		
		// Effekseer の向き補正（※エフェクトが上を向く問題の対策）
		param.rotOffset = VGet(0.0f, 0.0f, 0.0f);

		// 太さ・長さ調整（斬撃用）
		param.scale = VGet(-80.0f, 80.0f, 50.0f);

		int res = EffectManager::Instance().PlayEffect("Resource/Effect/SwordEffect/Basic/PRightAttack.efkefc", param);

		if (res == -1)
		{
			MessageBox(NULL, "エフェクトの読み込みに失敗しました", "Error", MB_OK | MB_ICONERROR);
		}
		player->SetEffectPlayed();
	}
	
	///--- コンボ判定 ---///

	// コンボ受付時間
	const int ComboStart = 10;   // ←ここからコンボ受付開始
	const int ComboEnd = 36;   // ←ここまでに押したら次段へ繋がる

	// --- コンボ受付 --- //
	if (m_CurrentAnimCount >= ComboStart && m_CurrentAnimCount <= ComboEnd && isAttack2Pressed == true)
	{
		// クールダウンをリセット
		player->ResetCoolDown();

		return PLAYER_STATE_RIGHTATTACK3;
	}

	///--- キー入力判定　---///
	
	// 回避
	if (InputManager::IsAvoidDown())
	{
		player->ResetCoolDown();
		player->ClearAttackMove();

		VECTOR dir = InputManager::GetMoveDir();

		if (fabsf(dir.x) < 0.01f && fabsf(dir.z) < 0.01f)
		{
			return PLAYER_STATE_BACKSTEP;
		}
		else if (fabsf(dir.z) > fabsf(dir.x))
		{
			return (dir.z > 0) ? PLAYER_STATE_FORWARDSTEP : PLAYER_STATE_BACKSTEP;
		}
		else
		{
			return (dir.x > 0) ? PLAYER_STATE_RIGHTSTEP : PLAYER_STATE_LEFTSTEP;
		}
	}

	// ガード
	if (InputManager::IsGuardPress())
	{
		player->ResetCoolDown();
		player->ClearAttackMove();
		return PLAYER_STATE_GUARD;
	}

	///--- アニメ終了時 ---///
	if (m_CurrentAnimCount >= EndAnim)
	{
		// 待機アニメーションを再生
		player->GetAnimator()->SetAnimation("Idle");
		player->ClearAttackMove();

		if (player->EndCoolDown())
		{
			return PLAYER_STATE_IDLE;
		}
	}

	// 入力なしならAttack2継続
	return PLAYER_STATE_RIGHTATTACK2;
}


//-------------------------------------------
// 弱攻撃3（縦振り）状態
//-------------------------------------------
void PSRightAttack3::OnEnter(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}

	// アニメーション再生
	player->GetAnimator()->SetAnimation("RightAttack3");
	
	SoundManager::Instance().PlaySE("Resource/Sound/GameMain/PlayerSE/PRightAttack3.mp3"); // RightAttack1SE

	// Hitテーブルをリセット（Attack3単体終了後に次攻撃のため）
	player->ClearHitTable();

	// フィニッシュなので硬直長め
	player->SetCoolDownTimer(80);

	// 攻撃中は移動停止
	parent->SetSpeed(0.0f);

	m_CurrentAnimCount = 0.0f;

	player->ResetEffectFlag();
}

void PSRightAttack3::OnExit(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}

	m_CurrentAnimCount = 0.0f;

	player->ResetEffectFlag();
}

int  PSRightAttack3::Update(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return PLAYER_STATE_IDLE;
	}

	// 攻撃アニメーション更新
	player->UpdateCoolDown();

	// 弱攻撃3の攻撃情報を取得
	const PlayerAttackInfo& rightAttackInfo3 = g_PrightattackInfos[2];

	// 強攻撃派生用 Z キー
	/*if (InputManager::IsHeavyAttackDown())
	{
		player->ClearAttackMove();
		return PLAYER_STATE_HEAVYATTACK1;
	}*/

	// アニメーションフレーム更新
	m_CurrentAnimCount++;

	int EndAnim = parent->GetAnimator()->GetAnimationClip("RightAttack3")->GetEndFrame();

	///--- フィニッシュ踏み込み処理 ---///
	const int StepStart  = rightAttackInfo3.stepStartFrame;
	const int StepEnd    = rightAttackInfo3.stepEndFrame;
	const float StepMove = rightAttackInfo3.stepMovePerFrame;

	if (m_CurrentAnimCount >= StepStart && m_CurrentAnimCount <= StepEnd)
	{
		UpdateMoveSkill(parent, StepMove);
	}
	else
	{
		player->ClearAttackMove();
	}

	// 弱攻撃3中の当たり判定
	const int HitStart = rightAttackInfo3.startFrame;
	const int HitEnd   = rightAttackInfo3.endFrame;

	if (m_CurrentAnimCount >= HitStart && m_CurrentAnimCount <= HitEnd)
	{
		player->CheckAttackHit();
	}

	///--- エフェクト再生（三段目 右上→左下） ---///
	const int effectFrame = rightAttackInfo3.effectFrame;

	if (!player->IsEffectPlayed() && m_CurrentAnimCount == effectFrame)
	{
		VECTOR swordTipPos = player->GetWeapon()->GetTipWorldPos();

		EffectParam param;
		param.pos = swordTipPos;

		// プレイヤーの向きを基準にする
		param.rot = player->GetRot();

		// 左方向へ振る
		param.rot.y += DX_PI_F/ 16;

		// 上から下へ叩きつける
		param.rot.x += DX_PI_F / 16.0f;   // -45度（好みで調整）

		// Effekseer向き補正（必要なら）
		param.rotOffset = VGet(0.0f, 0.0f, 0.0f);

		// サイズ（太さ・長さ）
		param.scale = VGet(80.0f, 80.0f, 50.0f);

		int res = EffectManager::Instance().PlayEffect("Resource/Effect/SwordEffect/Basic/PRightAttack.efkefc",param);

		if (res == -1)
		{
			MessageBox(NULL, "エフェクトの読み込みに失敗しました", "Error", MB_OK | MB_ICONERROR);
		}

		player->SetEffectPlayed();
	}

	

	///--- キー入力判定　---///

	// 回避
	if (InputManager::IsAvoidDown())
	{
		player->ResetCoolDown();
		player->ClearAttackMove();

		VECTOR dir = InputManager::GetMoveDir();

		if (fabsf(dir.x) < 0.01f && fabsf(dir.z) < 0.01f)
		{
			return PLAYER_STATE_BACKSTEP;
		}
		else if (fabsf(dir.z) > fabsf(dir.x))
		{
			return (dir.z > 0) ? PLAYER_STATE_FORWARDSTEP : PLAYER_STATE_BACKSTEP;
		}
		else
		{
			return (dir.x > 0) ? PLAYER_STATE_RIGHTSTEP : PLAYER_STATE_LEFTSTEP;
		}
	}

	// ガード
	if (InputManager::IsGuardPress())
	{
		// クールダウンをリセット
		player->ResetCoolDown();
		player->ClearAttackMove();

		return PLAYER_STATE_GUARD;
	}

	///--- アニメ終了時 ---///
	if (m_CurrentAnimCount >= EndAnim)
	{
		// 待機アニメーションを再生
		player->GetAnimator()->SetAnimation("Idle");
		player->ClearAttackMove();

		if (player->EndCoolDown())
		{
			return PLAYER_STATE_IDLE;
		}
	}

	return PLAYER_STATE_RIGHTATTACK3;
}


//-------------------------------------------
// 強攻撃１状態
//-------------------------------------------
void PSHeavyAttack1::OnEnter(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}

	// アニメーション再生
	player->GetAnimator()->SetAnimation("HeavyAttack1");

	SoundManager::Instance().PlaySE("Resource/Sound/GameMain/PlayerSE/PHeavyAttack1.mp3"); // HeavyAttack1SE 

	// Hitテーブルリセット（再ヒット可能に）
	player->ClearHitTable();

	// 攻撃後硬直（弱攻撃より長めに設定）
	player->SetCoolDownTimer(90);

	// 攻撃中は移動停止
	parent->SetSpeed(0.0f);

	// フレームカウント初期化
	m_CurrentAnimCount = 0.0f;

	isHeavyAttack1Pressed = false;
	player->ResetEffectFlag();
}

void PSHeavyAttack1::OnExit(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (player)
	{
		// 攻撃移動・補正を完全リセット
		player->ClearAttackMove(); 
	}

	m_CurrentAnimCount = 0.0f;
	isHeavyAttack1Pressed = false;
	player->ResetEffectFlag();
}

int  PSHeavyAttack1::Update(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return PLAYER_STATE_IDLE;
	}

	// 攻撃アニメーション更新
	player->UpdateCoolDown();

	// 強攻撃1の攻撃情報を取得
	const PlayerAttackInfo& heavyAttackInfo1 = g_PheavyattackInfos[0];

	// 強攻撃の次段用キー（例：Zキー）入力チェック
	if (InputManager::IsHeavyAttackDown())
	{
		isHeavyAttack1Pressed = true;
	}

	m_CurrentAnimCount++;

	// アニメ終了フレーム
	int EndAnim = parent->GetAnimator()->GetAnimationClip("HeavyAttack1")->GetEndFrame();


	///--- 踏み込み処理 ---///
	const int StepStart  = heavyAttackInfo1.stepStartFrame;
	const int StepEnd    = heavyAttackInfo1.stepEndFrame;
	const float StepMove = heavyAttackInfo1.stepMovePerFrame;

	if (m_CurrentAnimCount >= StepStart && m_CurrentAnimCount <= StepEnd)
	{
		UpdateMoveSkill(parent, StepMove);
	}
	else
	{
		player->ClearAttackMove();
	}

	// 強攻撃1の当たり判定
	const int HitStart = heavyAttackInfo1.startFrame;
	const int HitEnd   = heavyAttackInfo1.endFrame;

	if (m_CurrentAnimCount >= HitStart && m_CurrentAnimCount <= HitEnd)
	{
		player->CheckAttackHit();
	}

	///--- エフェクト再生 ---// effectFrame を追加するなら attackInfo に入れることも可能

	// 攻撃が剣を振り抜くフレーム
	const int effectFrame = heavyAttackInfo1.effectFrame;

	if (!player->IsEffectPlayed() && m_CurrentAnimCount == effectFrame)
	{
		VECTOR swordTipPos = player->GetWeapon()->GetTipWorldPos();// 剣先の位置

		// エフェクトパラメータ設定
		EffectParam param;
		param.pos = swordTipPos;

		// プレイヤーの向きに合わせる
		param.rot = player->GetRot();

		// Effekseer の向き補正（※エフェクトが上を向く問題の対策）
		param.rotOffset = VGet(0.0f, 0.0f, 0.0f);

		// 太さ・長さ調整（斬撃用）
		param.scale = VGet(90.0f, 90.0f, 90.0f);

		int res = EffectManager::Instance().PlayEffect("Resource/Effect/SwordEffect/Basic/PHeavyAttack.efkefc", param);

		if (res == -1)
		{
			MessageBox(NULL, "エフェクトの読み込みに失敗しました", "Error", MB_OK | MB_ICONERROR);
		}
		player->SetEffectPlayed();
	}

	///--- コンボ判定 ---///
	const int ComboStart = 15; // コンボ受付開始
	const int ComboEnd = 45; // コンボ受付終了

	if (m_CurrentAnimCount >= ComboStart && m_CurrentAnimCount <= ComboEnd && isHeavyAttack1Pressed)
	{
		// クールダウンリセット
		player->ResetCoolDown();

		// 強攻撃2へ派生
		return PLAYER_STATE_HEAVYATTACK2;
	}

	///--- キー入力判定　---///

	// 回避
	if (InputManager::IsAvoidDown())
	{
		player->ResetCoolDown();
		player->ClearAttackMove();

		VECTOR dir = InputManager::GetMoveDir();

		if (fabsf(dir.x) < 0.01f && fabsf(dir.z) < 0.01f)
		{
			return PLAYER_STATE_BACKSTEP;
		}
		else if (fabsf(dir.z) > fabsf(dir.x))
		{
			return (dir.z > 0) ? PLAYER_STATE_FORWARDSTEP : PLAYER_STATE_BACKSTEP;
		}
		else
		{
			return (dir.x > 0) ? PLAYER_STATE_RIGHTSTEP : PLAYER_STATE_LEFTSTEP;
		}
	}

	// ガード
	if (InputManager::IsGuardPress())
	{
		player->ResetCoolDown();
		player->ClearAttackMove();
		return PLAYER_STATE_GUARD;
	}

	if (InputManager::IsRightAttackDown())
	{
		parent->SetSpeed(0.0f);
		return PLAYER_STATE_RIGHTATTACK1;
	}

	///--- アニメ終了時 ---///
	if (m_CurrentAnimCount >= EndAnim)
	{
		// 待機アニメーションを再生
		player->GetAnimator()->SetAnimation("Idle");

		if (player->EndCoolDown())
		{
			return PLAYER_STATE_IDLE;
		}
	}

	return PLAYER_STATE_HEAVYATTACK1;
}



//-------------------------------------------
// 強攻撃２状態
//-------------------------------------------
void PSHeavyAttack2::OnEnter(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}

	// アニメーション再生
	player->GetAnimator()->SetAnimation("HeavyAttack2");

	SoundManager::Instance().PlaySE("Resource/Sound/GameMain/PlayerSE/PHeavyAttack2.mp3"); // HeavyAttack2SE 

	player->ClearHitTable();
	player->SetCoolDownTimer(100);  // フィニッシュなので硬直長め
	parent->SetSpeed(0.0f);
	m_CurrentAnimCount = 0.0f;
}

void PSHeavyAttack2::OnExit(GameObject* parent)
{
	m_CurrentAnimCount = 0.0f;
}

int  PSHeavyAttack2::Update(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return PLAYER_STATE_IDLE;
	}

	// 攻撃アニメーション更新
	player->UpdateCoolDown();

	// 強攻撃2の攻撃情報を取得
	const PlayerAttackInfo& heavyAttackInfo2 = g_PheavyattackInfos[1];

	m_CurrentAnimCount++;

	int EndAnim = parent->GetAnimator()->GetAnimationClip("HeavyAttack2")->GetEndFrame();

	///--- 踏み込み処理 ---///
	const int StepStart  = heavyAttackInfo2.stepStartFrame;
	const int StepEnd    = heavyAttackInfo2.stepEndFrame;
	const float StepMove = heavyAttackInfo2.stepMovePerFrame;

	if (m_CurrentAnimCount >= StepStart && m_CurrentAnimCount <= StepEnd)
	{
		UpdateMoveSkill(parent, StepMove);
	}
	else
	{
		player->ClearAttackMove();
	}

	// 強攻撃1の当たり判定
	const int HitStart = heavyAttackInfo2.startFrame;
	const int HitEnd   = heavyAttackInfo2.endFrame;

	if (m_CurrentAnimCount >= HitStart && m_CurrentAnimCount <= HitEnd)
	{
		player->CheckAttackHit();
	}

	///--- エフェクト再生（三段目 右上→左下） ---///
	const int effectFrame = heavyAttackInfo2.effectFrame;

	if (!player->IsEffectPlayed() && m_CurrentAnimCount == effectFrame)
	{
		VECTOR swordTipPos = player->GetWeapon()->GetTipWorldPos();

		EffectParam param;
		param.pos = swordTipPos;

		// プレイヤーの向きを基準にする
		param.rot = player->GetRot();

		param.rot.z += DX_PI_F * 2.0f / 3.0f;

		// Effekseer向き補正（必要なら）
		param.rotOffset = VGet(0.0f, 0.0f, 0.0f);

		// サイズ（太さ・長さ）
		param.scale = VGet(90.0f, 90.0f, 90.0f);

		int res = EffectManager::Instance().PlayEffect("Resource/Effect/SwordEffect/Basic/PHeavyAttack.efkefc", param);

		if (res == -1)
		{
			MessageBox(NULL, "エフェクトの読み込みに失敗しました", "Error", MB_OK | MB_ICONERROR);
		}

		player->SetEffectPlayed();
	}


	///--- キー入力判定　---///

	// 回避
	if (InputManager::IsAvoidDown())
	{
		player->ResetCoolDown();
		player->ClearAttackMove();

		VECTOR dir = InputManager::GetMoveDir();

		if (fabsf(dir.x) < 0.01f && fabsf(dir.z) < 0.01f)
		{
			return PLAYER_STATE_BACKSTEP;
		}
		else if (fabsf(dir.z) > fabsf(dir.x))
		{
			return (dir.z > 0) ? PLAYER_STATE_FORWARDSTEP : PLAYER_STATE_BACKSTEP;
		}
		else
		{
			return (dir.x > 0) ? PLAYER_STATE_RIGHTSTEP : PLAYER_STATE_LEFTSTEP;
		}
	}

	// ガード
	if (InputManager::IsGuardPress())
	{
		player->ResetCoolDown();
		player->ClearAttackMove();
		return PLAYER_STATE_GUARD;
	}


	///--- アニメ終了時 ---///
	if (m_CurrentAnimCount >= EndAnim)
	{
		// 待機アニメーションを再生
		player->GetAnimator()->SetAnimation("Idle");

		if (player->EndCoolDown())
		{
			return PLAYER_STATE_IDLE;
		}
	}

	return PLAYER_STATE_HEAVYATTACK2;
}



//-------------------------------------------
// 突進攻撃(スキル１)状態
//-------------------------------------------
void PSChatgeAttack::OnEnter(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);

	// スキルクールタイム中なら発動できない
	if (!player)   // ←スキル1のCTチェック
	{
		return; // Idle のまま遷移しない
	}

	//  再使用不可なら「入力を潰す」
	if (!player->CanUseSkill(0) || !player->CanUseSP(cost))
	{
		player->BlockSkillInput();
		return;
	}

	// 再使用可能なら以下

	// スキル発動フラグON
	player->SetUsingSkill(true);

	// 入力ロック
	//player->SetInputLocked(true);

	// アニメーション
	player->GetAnimator()->SetAnimation("ChatgeAttack");

	SoundManager::Instance().PlaySE("Resource/Sound/GameMain/PlayerSE/PChargeAttack01.mp3"); // ChargeAttack01SE(風切り音) 
	SoundManager::Instance().PlaySE("Resource/Sound/GameMain/PlayerSE/PChargeAttack02.mp3"); // ChargeAttack02SE（剣振り） 

	// SP消費
	player->UseSP(cost);

	// カウンタ初期化
	m_CurrentAnimCount = 0.0f;

	// 攻撃中は移動停止
	parent->SetSpeed(0.0f);

	// 突進可能かどうか
	m_isChargeMoving = false;

	player->ResetEffectFlag();

	// クールタイム設定
	player->SetCoolDownTimer(CoolDownTime);

	GameUI* ui = player->GetUI();
	if (ui)
	{
		// スキルアイコンが黒くなる時間（再使用待機時間）
		ui->SetSkillCooldown(0, SkillColDown, SkillColDown);
	}
}

void PSChatgeAttack::OnExit(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}

	// スキル発動フラグOFF
	player->SetUsingSkill(false);

	// 移動リセット
	player->ClearAttackMove();

	// 入力ロック解除
	player->SetInputLocked(false);

	m_CurrentAnimCount = 0.0f;
	m_isChargeMoving = false;
	player->ResetEffectFlag();
}

int  PSChatgeAttack::Update(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return PLAYER_STATE_IDLE;
	}

	// スキル使用不可なら即Idleへ（ここが超重要）
	if (!player->IsUsingSkill())
	{
		player->ClearAttackMove();

		return PLAYER_STATE_IDLE;
	}

	// クールタイム更新
	player->UpdateCoolDown();

	// スキル1の攻撃情報を取得
	const PlayerSkillInfo& skillInfo1 = g_PskillInfos[0];

	// アニメーションフレーム進行
	m_CurrentAnimCount++;

	///--- フィニッシュ踏み込み処理 ---///
	const int StepStart  = skillInfo1.stepStartFrame;
	const int StepEnd    = skillInfo1.stepEndFrame;
	const float StepMove = skillInfo1.stepMovePerFrame;

	if (m_CurrentAnimCount >= StepStart && m_CurrentAnimCount <= StepEnd)
	{
		m_isChargeMoving = true;
	}
	else
	{
		m_isChargeMoving = false;
	}

	// 突進中の移動処理
	if (m_isChargeMoving)
	{
		UpdateMoveSkill(parent, skillInfo1.stepMovePerFrame);
	}

	// スキル1中の当たり判定
	const int HitStart = skillInfo1.startFrame;
	const int HitEnd = skillInfo1.endFrame;

	if (m_CurrentAnimCount >= HitStart && m_CurrentAnimCount <= HitEnd)
	{
		player->CheckAttackHit();
	}

	///--- エフェクト再生 ---///
	const int effectFrame = skillInfo1.effectFrame;

	if (!player->IsEffectPlayed() && m_CurrentAnimCount == effectFrame)
	{
		VECTOR swordTipPos = player->GetWeapon()->GetTipWorldPos();

		EffectParam param1;
		param1.pos = swordTipPos;

		// プレイヤーの向きを基準にする
		param1.rot = player->GetRot();

		param1.rot.z = DX_PI_F;

		// Effekseer向き補正（必要なら）
		param1.rotOffset = VGet(0.0f, 0.0f, 0.0f);

		// サイズ（太さ・長さ）
		param1.scale = VGet(90.0f, 90.0f, 90.0f);

		int res = EffectManager::Instance().PlayEffect("Resource/Effect/SwordEffect/Basic/PChargeAttack.efkefc", param1);
		//int res = EffectManager::Instance().PlayEffect("Resource/Effect/SwordEffect/Basic/SonicBoom.efkefc", param);

		if (res == -1)
		{
			MessageBox(NULL, "エフェクトの読み込みに失敗しました", "Error", MB_OK | MB_ICONERROR);
		}

		player->SetEffectPlayed();
	}

	// 現在のアニメーション終了フレームを取得
	int EndAnim = parent->GetAnimator()->GetAnimationClip("ChatgeAttack")->GetEndFrame();

	// アニメーション終了判定
	if (m_CurrentAnimCount >= EndAnim)
	{
		// アニメーションをIdleに戻す
		player->GetAnimator()->SetAnimation("Idle");

		// クールタイム終了判定
		if (player->EndCoolDown())
		{
			// 攻撃ヒット情報をクリア
			player->ClearHitTable();

			// スキル移動もリセット
			player->ClearAttackMove();

			// 状態をIdleに戻す
			return PLAYER_STATE_IDLE;
		}
	}
	// 続行
	return PLAYER_STATE_CHATGEATTACK;
}


//-------------------------------------------
//  広範囲攻撃(スキル２)状態 
//-------------------------------------------
void PSWideAttack::OnEnter(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}

	// スキル2再使用チェック
	if (!player->CanUseSkill(1) || !player->CanUseSP(cost))
	{
		player->BlockSkillInput(); // 1フレーム入力ブロック
		return;
	}

	// 再使用可能なら以下

	// スキル使用中フラグON
	player->SetUsingSkill(true);

	player->SetInputLocked(true);

	player->SetWideAttackActive(true);

	player->ClearHitTable();   // 多段ヒット防止

	// アニメーション
	player->GetAnimator()->SetAnimation("WideAttack");

	SoundManager::Instance().PlaySE("Resource/Sound/GameMain/PlayerSE/PWideAttack.mp3"); // WideAttack 

	// SP消費
	player->UseSP(cost);

	// フレームカウンタ初期化
	m_CurrentAnimCount = 0.0f;

	// 踏み込みフラグ初期化
	m_isWideMoving = false;

	player->ResetEffectFlag();

	// クールタイム設定
	player->SetCoolDownTimer(CoolDownTime);

	GameUI* ui = player->GetUI();
	if (ui)
	{
		ui->SetSkillCooldown(1, SkillColDown, SkillColDown);
	}

	
}

void PSWideAttack::OnExit(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}

	// 念のため停止
	parent->SetSpeed(0.0f);

	// スキル発動フラグOFF
	player->SetUsingSkill(false);

	player->SetWideAttackActive(false);

	player->ClearHitTable();

	// 移動リセット
	player->ClearAttackMove();

	// 入力ロック解除
	player->SetInputLocked(false);

	m_CurrentAnimCount = 0.0f;
	m_isWideMoving = false;
	player->ResetEffectFlag();
}

int  PSWideAttack::Update(GameObject* parent)
{

	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return PLAYER_STATE_IDLE;
	}

	// スキル状態でなければ即Idle
	if (!player->IsUsingSkill())
	{
		player->ClearAttackMove();
		return PLAYER_STATE_IDLE;
	}


	// クールタイム更新
	player->UpdateCoolDown();

	// スキル2の攻撃情報を取得
	const PlayerSkillInfo& skillInfo2 = g_PskillInfos[1];

	// アニメーションフレーム進行
	m_CurrentAnimCount++;


	///--- 踏み込み判定 ---///heavyAttackInfo2
	const int StepStart  = skillInfo2.stepStartFrame;
	const int StepEnd    = skillInfo2.stepEndFrame;
	const float StepMove = skillInfo2.stepMovePerFrame;

	if (m_CurrentAnimCount >= StepStart && m_CurrentAnimCount <= StepEnd)
	{
		m_isWideMoving = true;
	}
	else
	{
		m_isWideMoving = false;
	}

	// 踏み込み中のみ移動
	if (m_isWideMoving)
	{
		UpdateMoveSkill(parent, skillInfo2.stepMovePerFrame);
	}
	else
	{
		player->ClearAttackMove();
	}

	// スキル２中の当たり判定
	const int HitStart = skillInfo2.startFrame;
	const int HitEnd = skillInfo2.endFrame;

	if (m_CurrentAnimCount >= HitStart && m_CurrentAnimCount <= HitEnd)
	{
		player->CheckAttackHit();
	}

	///--- エフェクト再生（三段目 右上→左下） ---///
	const int effectFrame = skillInfo2.effectFrame;

	if (!player->IsEffectPlayed() && m_CurrentAnimCount == effectFrame)
	{
		VECTOR swordTipPos = player->GetWeapon()->GetTipWorldPos();

		EffectParam param;
		param.pos = swordTipPos;

		// プレイヤーの向きを基準にする
		param.rot = player->GetRot();

		// Effekseer向き補正（必要なら）
		param.rotOffset = VGet(0.0f, 0.0f, 0.0f);

		// サイズ（太さ・長さ）
		param.scale = VGet(-100.0f, 100.0f, 120.0f);

		int res = EffectManager::Instance().PlayEffect("Resource/Effect/SwordEffect/Basic/PWideAttack.efkefc", param);

		if (res == -1)
		{
			MessageBox(NULL, "エフェクトの読み込みに失敗しました", "Error", MB_OK | MB_ICONERROR);
		}

		player->SetEffectPlayed();
	}


	// 現在のアニメーション終了フレームを取得
	int EndAnim = parent->GetAnimator()->GetAnimationClip("WideAttack")->GetEndFrame();

	// アニメーション終了判定
	if (m_CurrentAnimCount >= EndAnim)
	{
		//ここで当たり判定を元に戻す
		player->GetAnimator()->SetAnimation("Idle");

		// クールタイム終了判定
		if (player->EndCoolDown())
		{
			// 攻撃ヒット情報をクリア
			player->ClearHitTable();
			player->ClearAttackMove();
			player->SetInputLocked(false);

			// まだロックオン中なら
			if (player->IsLockOn())
			{
				return PLAYER_STATE_LOCKON;
			}
			else
			{
				//状態をIdleに戻す
				return PLAYER_STATE_IDLE;
			}
		}

	}

	// 続行
	return PLAYER_STATE_WIDEATTACK;
}

/*
//-------------------------------------------
//  被攻撃状態 
//-------------------------------------------
void PSTakeDamage::OnEnter(GameObject* parent)
{
	Player* player = static_cast<Player*>(parent);
	if (!player)
	{
		return;
	}

	// アニメーション
	player->GetAnimator()->SetAnimation("Hit");

	// 移動停止
	player->SetSpeed(0.0f);

	// タイマー初期化
	m_CurrentAnimCount = 0.0f;
}

void PSTakeDamage::OnExit(GameObject* parent)
{
	Player* player = static_cast<Player*>(parent);
	if (!player || player->PlayerDead)
	{
		return;
	}

	// 念のためヒットフラグ解除
	player->ClearHitFlag();

	m_CurrentAnimCount = 0.0f;
}

int PSTakeDamage::Update(GameObject* parent)
{
	// もしPlayerがいなかったら
	Player* player = static_cast<Player*>(parent);
	if (!player)
	{
		return PLAYER_STATE_IDLE;
	}

	// PlayerDeadFragがtrueなら
	if (player->PlayerDead)
	{
		return PLAYER_STATE_DEAD;
	}

	// 現在のアニメーション終了フレームを取得
	int EndAnim = parent->GetAnimator()->GetAnimationClip("Hit")->GetEndFrame();

	m_CurrentAnimCount++;

	if (m_CurrentAnimCount >= EndAnim)
	{
		player->ClearHitFlag();

		return PLAYER_STATE_IDLE;
	}

	return PLAYER_STATE_TAKEDAMAGE;
}


//-------------------------------------------
//  被攻撃状態 
//-------------------------------------------
void PSDead::OnEnter(GameObject* parent)
{
	Player* player = static_cast<Player*>(parent);
	if (!player)
	{
		return;
	}

}

void PSDead::OnExit(GameObject* parent)
{
	Player* player = static_cast<Player*>(parent);
	if (!player || player->PlayerDead)
	{
		return;
	}

}

int PSDead::Update(GameObject* parent)
{
	// もしPlayerがいなかったら
	Player* player = static_cast<Player*>(parent);
	if (!player)
	{
		return PLAYER_STATE_IDLE;
	}

	// PlayerDeadFragがtrueなら
	if (player->PlayerDead)
	{
		return PLAYER_STATE_DEAD;
	}

	// 現在のアニメーション終了フレームを取得
	int EndAnim = parent->GetAnimator()->GetAnimationClip("Hit")->GetEndFrame();

	m_CurrentAnimCount++;

	if (m_CurrentAnimCount >= EndAnim)
	{
		player->ClearHitFlag();

		return PLAYER_STATE_IDLE;
	}

	return PLAYER_STATE_TAKEDAMAGE;
}


*/