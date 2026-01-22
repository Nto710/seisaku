#include "game_playerstate.h"
#include "Master.h"
#include "game_player.h"
#include "game_enemy.h"
#include "InputManager.h"
#include <cmath>

//---------------------------------------------
// 【共通関数】入力に応じて移動処理を行う
//---------------------------------------------
void PUpdateMove(GameObject* parent, float speed, bool requireShift)
{
	// GameObject内のPlayerを判別する。
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}

	// 入力方向ベクトル
	VECTOR dir = VGet(0.0f, 0.0f, 0.0f);
	bool isMoving = false;

	///--- 入力受付(Shiftが必要な場合（走り）なら押しているときのみ移動許可) ---///
	if (!requireShift || InputManager::CheckHitKeyPress(KEY_INPUT_LSHIFT))
	{
		if (InputManager::CheckHitKeyPress(KEY_INPUT_A))
		{
			dir.x -= 1.0f;
			isMoving = true;
		}

		if (InputManager::CheckHitKeyPress(KEY_INPUT_D))
		{
			dir.x += 1.0f;
			isMoving = true;
		}

		if (InputManager::CheckHitKeyPress(KEY_INPUT_W))
		{
			dir.z += 1.0f;
			isMoving = true;
		}

		if (InputManager::CheckHitKeyPress(KEY_INPUT_S))
		{ 
			dir.z -= 1.0f;
			isMoving = true;
		}
	}

	///--- カメラ方向を取得して移動ベクトルをカメラ基準に変換 ---///
	GameObject* camera = Master::objectManager->GetObjectByTag("camera");
	
	if (!camera)
	{
		return;
	}
	float camY = camera->GetRot().y;

	
	
	// 現在の向き（入力なし時はこれを使う）
	VECTOR moveDir = parent->GetDir();

	if (isMoving)
	{
		dir = VNorm(dir);
	
		moveDir.x = dir.x * cosf(camY) + dir.z * sinf(camY);
		moveDir.z = -dir.x * sinf(camY) + dir.z * cosf(camY);
		moveDir.y = 0.0f;

		///--- 移動方向(移動方向に向きを合わせる) ---///
		parent->SetDir(moveDir);
		parent->SetSpeed(speed);
	}
	else
	{
		// 入力なし → 向きは維持、速度のみ0
		parent->SetSpeed(0.0f);
	}


	if (player->m_isLockOn && player->GetLockOnTarget())
	{
		player->LockOnDir();
	}
	else if (!player->m_isLockOn && !player->GetLockOnTarget())
	{
		// --- 向き調整 ---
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
bool UpdateMoveLockOn(GameObject* parent, float speed, bool requireShift)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return false;
	}

	// 入力ベクトル
	VECTOR dir = VGet(0.0f, 0.0f, 0.0f);
	bool isMoving = false;

	///--- 入力受付(Shiftが必要な場合（走り）なら押しているときのみ移動許可) ---///
	if (!requireShift || InputManager::CheckHitKeyPress(KEY_INPUT_LSHIFT))
	{
		if (InputManager::CheckHitKeyPress(KEY_INPUT_A))
		{
			dir.x -= 1.0f;
			isMoving = true;
		}

		if (InputManager::CheckHitKeyPress(KEY_INPUT_D))
		{
			dir.x += 1.0f;
			isMoving = true;
		}

		if (InputManager::CheckHitKeyPress(KEY_INPUT_W))
		{
			dir.z += 1.0f;
			isMoving = true;
		}

		if (InputManager::CheckHitKeyPress(KEY_INPUT_S))
		{
			dir.z -= 1.0f;
			isMoving = true;
		}
	}

	// 入力なし → 停止
	if (!isMoving)
	{
		parent->SetSpeed(0.0f);
		return false;
	}

	// 正規化（斜め移動補正）
	dir = VNorm(dir);

	//---------------------------------------------
	// 敵方向（ロックオン対象）を基準に変換
	//---------------------------------------------
	auto target = player->GetLockOnTarget();
	if (!target)
	{
		return false;
	}

	VECTOR PlayerPos = player->GetPos();
	VECTOR EnemyPos = target->GetPos();

	// 敵方向の角度
	float enemyDirY = atan2f(EnemyPos.x - PlayerPos.x, EnemyPos.z - PlayerPos.z);

	// 入力方向を敵方向を基準に回転変換
	VECTOR moveDir;
	moveDir.x = dir.x * cosf(enemyDirY) + dir.z * sinf(enemyDirY);
	moveDir.z = -dir.x * sinf(enemyDirY) + dir.z * cosf(enemyDirY);
	moveDir.y = 0.0f;

	//---------------------------------------------
	// 移動意思の反映（実移動はしない）
	//---------------------------------------------
	parent->SetSpeed(speed);
	parent->SetDir(moveDir);

	//---------------------------------------------
	// 向き（常に敵方向）
	//---------------------------------------------
	player->LockOnDir(); // ← 敵の方向に体を向ける（先ほどの関数）

	//---------------------------------------------
	// モデル更新（見た目の反映）
	//---------------------------------------------
	if (player->GetModel())
	{
		player->GetModel()->UpdateBoxTransform();
	}

	return true; // 移動した
}

//----------------------------------------------
// 【共通関数】スキルの移動
//------------------------------------------------
void UpdateMoveSkill(GameObject* parent, float moveAmount)
{
	// Player型か確認
	Player* player = dynamic_cast<Player*>(parent);

	// FSM取得
	FSM* fsm = player->GetFSM();

	if (!player || !fsm)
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

	if (player->m_isLockOn && player->GetLockOnTarget())
	{
		player->LockOnDir();
	}
}

//---------------------------------------------
// 【共通関数】入力に応じて回避処理を行う
//---------------------------------------------
int UpdateAvoid(GameObject* parent, VECTOR inputDir, float speed)
{
	// Player型か確認
	Player* player = dynamic_cast<Player*>(parent);

	// FSM取得
	FSM* fsm = player->GetFSM();

	// カメラオブジェクト取得
	GameObject* cameraObj = Master::objectManager->GetObjectByTag("camera");

	if (!player || !fsm || !cameraObj)
	{
		return PLAYER_STATE_IDLE;
	}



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

	// 入力が無い場合は「前方回避としてカメラ背面方向」を向かせる
	if (dir.x == 0.0f && dir.y == 0.0f && dir.z == 0.0f)
	{
		float camY = cameraObj->GetRot().y;
		dir.x = -sinf(camY); // カメラ向きの背面方向X
		dir.y = 0.0f;
		dir.z = -cosf(camY); // カメラ向きの背面方向Z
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
	if (player)
	{
		// 待機アニメーションを再生
		player->GetAnimator()->SetAnimation("Idle");

		// スピードのセット
		parent->SetSpeed(0.0f);
	}
}

void PSIdle::OnExit(GameObject* parent)
{
	// 特に処理なし
}


int PSIdle::Update(GameObject* parent)
{
	// --- 入力チェック --- //

	///--- 回避処理 ---///

	// Uキーが押されていたら前方回避状態へ遷移
	if (InputManager::CheckHitKeyDown(KEY_INPUT_U))
	{
		return PLAYER_STATE_FORWARDSTEP;
	}

	// Sキーが押されていたら後方回避（BackStep）状態へ遷移
	if (InputManager::CheckHitKeyDown(KEY_INPUT_J))
	{
		return PLAYER_STATE_BACKSTEP;
	}

	// Aキーが押されていたら左方向に回避状態へ遷移
	if (InputManager::CheckHitKeyDown(KEY_INPUT_H))
	{
		return PLAYER_STATE_LEFTSTEP;
	}

	// Dキーが押されていたら右方向に回避状態へ遷移
	if (InputManager::CheckHitKeyDown(KEY_INPUT_K))
	{
		return PLAYER_STATE_RIGHTSTEP;
	}


	///--- Attack関係 ---///

	// Xキーが押されていたらAttack1状態へ遷移
	if (InputManager::CheckHitKeyDown(KEY_INPUT_X))
	{
		return PLAYER_STATE_RIGHTATTACK1;
	}

	// 強攻撃派生用 Z キー
	if (InputManager::CheckHitKeyDown(KEY_INPUT_Z))
	{
		return PLAYER_STATE_HEAVYATTACK1;
	}

	///--- スキル関係 ---///

	if (InputManager::CheckHitKeyPress(KEY_INPUT_RSHIFT))
	{
		if (InputManager::CheckHitKeyDown(KEY_INPUT_1))
		{
			return PLAYER_STATE_CHATGEATTACK;
		}

		if (InputManager::CheckHitKeyDown(KEY_INPUT_2))
		{
			return PLAYER_STATE_WIDEATTACK;
		}
	}

	///--- ガード処理 ---///

	// Gキーが押されていたらGuard状態へ遷移
	if (InputManager::CheckHitKeyPress(KEY_INPUT_G))
	{
		return PLAYER_STATE_GUARD;
	}


	///--- ジャンプ処理 ---///

	// SPACEキーが押されていたらJump状態へ遷移
	if (InputManager::CheckHitKeyDown(KEY_INPUT_SPACE))
	{
		return PLAYER_STATE_JUMPUP;
	}


	///--- 基本動作 ---///

	//入力受付( W/A/S/Dキーが押されていたら Walk 状態へ遷移)
	if (InputManager::CheckHitKeyPress(KEY_INPUT_W) || InputManager::CheckHitKeyPress(KEY_INPUT_A) ||
		InputManager::CheckHitKeyPress(KEY_INPUT_S) || InputManager::CheckHitKeyPress(KEY_INPUT_D))
	{
		// Shift押しで走り
		if (InputManager::CheckHitKeyPress(KEY_INPUT_LSHIFT))
		{
			return PLAYER_STATE_RUN;  
		}
		// 通常は歩き
		else
		{
			return PLAYER_STATE_WALK; 
		}
	}

	Player* player = dynamic_cast<Player*>(parent);

	///--- ロックオン関係 --///

	//　Rキーが押されていたらLockOn状態へ遷移
	if (InputManager::CheckHitKeyDown(KEY_INPUT_R))
	{
		return PLAYER_STATE_LOCKON;


	}



	if (!player)
	{
		return PLAYER_STATE_IDLE;
	}

	// 入力なしなら Idle のまま
	return PLAYER_STATE_IDLE;
}


//------------------------------------------------------------------------------------------
// Walk（歩き）状態
//------------------------------------------------------------------------------------------
void PSWalk::OnEnter(GameObject* parent)
{
	// Player型にキャストしてアニメーション再生
	Player* player = dynamic_cast<Player*>(parent);
	if (player)
	{
		player->GetAnimator()->SetAnimation("Walk");
	}
}

void PSWalk::OnExit(GameObject* parent)
{
	// 特に処理なし
}

int PSWalk::Update(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return PLAYER_STATE_IDLE;
	}

	// --- 入力が無ければIdleへ ---
	if (!InputManager::CheckHitKeyPress(KEY_INPUT_W) && !InputManager::CheckHitKeyPress(KEY_INPUT_A) &&
		!InputManager::CheckHitKeyPress(KEY_INPUT_S) && !InputManager::CheckHitKeyPress(KEY_INPUT_D))
	{
		return PLAYER_STATE_IDLE;
	}

	// --- Shift押下でRunへ ---
	if (InputManager::CheckHitKeyPress(KEY_INPUT_LSHIFT))
	{
		return PLAYER_STATE_RUN;
	}

	// --- SpaceでJumpへ ---
	if (InputManager::CheckHitKeyDown(KEY_INPUT_SPACE))
	{
		return PLAYER_STATE_JUMPUP;
	}

	// --- 移動更新 ---
	PUpdateMove(parent, 8.0f, false);

	//VECTOR rot = parent->GetRot();		// 現座の角度を取得
	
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
	if (player)
	{
		player->GetAnimator()->SetAnimation("Run");
	}
}

void PSRun::OnExit(GameObject* parent)
{
	// 特に処理なし
}

int PSRun::Update(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);

	///--- 回避処理 ---///

	// Uキーが押されていたら前方回避状態へ遷移
	if (InputManager::CheckHitKeyDown(KEY_INPUT_U))
	{
		return PLAYER_STATE_FORWARDSTEP;
	}

	// Sキーが押されていたら後方回避（BackStep）状態へ遷移
	if (InputManager::CheckHitKeyDown(KEY_INPUT_J))
	{
		return PLAYER_STATE_BACKSTEP;
	}

	// Aキーが押されていたら左方向に回避状態へ遷移
	if (InputManager::CheckHitKeyDown(KEY_INPUT_H))
	{
		return PLAYER_STATE_LEFTSTEP;
	}

	// Dキーが押されていたら右方向に回避状態へ遷移
	if (InputManager::CheckHitKeyDown(KEY_INPUT_K))
	{
		return PLAYER_STATE_RIGHTSTEP;
	}

	///--- Attack関係 ---///

	// Xキーが押されていたらAttack1状態へ遷移
	if (InputManager::CheckHitKeyDown(KEY_INPUT_X))
	{
		return PLAYER_STATE_RIGHTATTACK1;
	}

	// 強攻撃派生用 Z キー
	if (InputManager::CheckHitKeyDown(KEY_INPUT_Z))
	{
		return PLAYER_STATE_HEAVYATTACK1;
	}
	///--- スキル関係 ---///

	if (InputManager::CheckHitKeyPress(KEY_INPUT_RSHIFT))
	{
		if (InputManager::CheckHitKeyDown(KEY_INPUT_1))
		{
			return PLAYER_STATE_CHATGEATTACK;
		}

		if (InputManager::CheckHitKeyDown(KEY_INPUT_2))
		{
			return PLAYER_STATE_WIDEATTACK;
		}
	}

	///--- ガード処理 ---///

	// Gキーが押されていたらGuard状態へ遷移
	if (InputManager::CheckHitKeyPress(KEY_INPUT_G))
	{
		return PLAYER_STATE_GUARD;
	}


	///--- ジャンプ処理 ---///

	// SPACEキーが押されていたらJump状態へ遷移
	if (InputManager::CheckHitKeyDown(KEY_INPUT_SPACE))
	{
		return PLAYER_STATE_JUMPUP;
	}


	// --- Shift離したらWalkへ ---
	if (!InputManager::CheckHitKeyPress(KEY_INPUT_LSHIFT))
	{
		return PLAYER_STATE_WALK;
	}
	
	// --- 入力無しならIdleへ ---
	if (!player || (!InputManager::CheckHitKeyPress(KEY_INPUT_W) && !InputManager::CheckHitKeyPress(KEY_INPUT_A) &&
		!InputManager::CheckHitKeyPress(KEY_INPUT_S) && !InputManager::CheckHitKeyPress(KEY_INPUT_D)))
	{
		return PLAYER_STATE_IDLE;
	}


	// --- 移動更新（Shift押し必須）---
	PUpdateMove(parent, 15.0f, true);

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
		return;
	}

	player->GetAnimator()->SetAnimation("ForwardStep");

	// 無敵状態を設定（CharaBaseの関数をPlayerから呼ぶ）
	player->SetInvincible(20);

	// フレームカウントをリセット
	player->GetForwardStepAnimCount() = 0;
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
	if (player)
	{
		player->GetAnimator()->SetAnimation("BackStep");

		player->SetInvincible(20);

		// フレームカウントをリセット
		player->GetBackStepAnimCount() = 0;
	}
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
	if (player)
	{
		player->GetAnimator()->SetAnimation("RightStep");

		player->SetInvincible(20);

		// フレームカウントをリセット
		player->GetBackStepAnimCount() = 0;
	}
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
	if (player)
	{
		player->GetAnimator()->SetAnimation("LeftStep");

		player->SetInvincible(20);

		// フレームカウントをリセット
		player->GetLeftStepAnimCount() = 0;
	}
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
	if (player)
	{
		player->GetAnimator()->SetAnimation("Guard");

		player->SetGuarding(true);

		// ガード中は移動停止
		parent->SetSpeed(0.0f);
	}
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

	// playerじゃなくGキーが離されていたらIdel状態に戻る
	if (!player || !InputManager::CheckHitKeyPress(KEY_INPUT_G))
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
	player->GetAnimator()->SetAnimation("Idel"); // ロックオン中は基本的にアイドルベース

	player->m_isLockOn = true;			// ロックオンフラグをtrue
}

void PSLockOn::OnExit(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return;
	}

	// ロックオン完全解除
	//player->m_isLockOn = false;
	///player->SetLockOnTarget(nullptr);
}

int PSLockOn::Update(GameObject* parent)
{
	Player* player = dynamic_cast<Player*>(parent);
	if (!player)
	{
		return PLAYER_STATE_IDLE;
	}

	// 攻撃入力（ロックオン中でも攻撃可能）
	if (InputManager::CheckHitKeyDown(KEY_INPUT_X))
	{
		return PLAYER_STATE_RIGHTATTACK1;
	}

	// 強攻撃派生用 Z キー
	if (InputManager::CheckHitKeyDown(KEY_INPUT_Z))
	{
		return PLAYER_STATE_HEAVYATTACK1;
	}

	// 前方回避
	if (InputManager::CheckHitKeyDown(KEY_INPUT_U))
	{
		return PLAYER_STATE_FORWARDSTEP;
	}
	// 後方回避
	if (InputManager::CheckHitKeyDown(KEY_INPUT_K))
	{
		return PLAYER_STATE_BACKSTEP;
	}
	// 左方向回避
	if (InputManager::CheckHitKeyDown(KEY_INPUT_H))
	{
		return PLAYER_STATE_LEFTSTEP;
	}
	// 右方向回避
	if (InputManager::CheckHitKeyDown(KEY_INPUT_J))
	{
		return PLAYER_STATE_RIGHTSTEP;
	}

	// ジャンプ入力（ロックオン中でもジャンプ可能）
	if (InputManager::CheckHitKeyDown(KEY_INPUT_SPACE))
	{
		return PLAYER_STATE_JUMPUP;
	}

	// ガード
	if (InputManager::CheckHitKeyPress(KEY_INPUT_G))
	{
		return PLAYER_STATE_GUARD;
	}


	///--- スキル関係 ---///

	if (InputManager::CheckHitKeyPress(KEY_INPUT_RSHIFT))
	{
		// スキル1
		if (InputManager::CheckHitKeyDown(KEY_INPUT_1))
		{
			return PLAYER_STATE_CHATGEATTACK;
		}

		// スキル２
		if (InputManager::CheckHitKeyDown(KEY_INPUT_2))
		{
			return PLAYER_STATE_WIDEATTACK;
		}
	}

	// 移動処理（ロックオン中用） 
	bool isMoving = UpdateMoveLockOn(player, 8.0, false);

	// ターゲット管理（範囲内更新＋切り替え）
	if (!player->m_isLockOn) 
	{
		player->m_lockOnTarget = nullptr; // 範囲内敵なし
	}
	
	if (player->m_isLockOn)
	{
		player->UpdateEnemiesInRange();	 // 毎フレーム範囲内の敵を更新

		// 現在ターゲットが範囲外または死亡していたら切り替え
		if (!player->m_lockOnTarget ||
			std::find(player->m_enemiesInRange.begin(), player->m_enemiesInRange.end(), player->m_lockOnTarget)== player->m_enemiesInRange.end())
		{
			if (!player->m_enemiesInRange.empty())
			{
				player->m_currentTargetIndex = 0;
				player->SetLockOnTarget(player->m_enemiesInRange[player->m_currentTargetIndex]);
			}
			else
			{
				player->m_lockOnTarget = nullptr;
			}
		}

		// Q/Eでターゲット切り替え
		if (InputManager::CheckHitKeyDown(KEY_INPUT_Q))
		{
			player->SwitchLockOnTarget(-1);
		}
		else if (InputManager::CheckHitKeyDown(KEY_INPUT_E))
		{
			player->SwitchLockOnTarget(1);
		}
	}

	// アニメーション更新
	if (player->GetAnimator())
	{
		if (isMoving)
		{
			if(player->GetAnimator()->GetCurrentntAnimationClip() != "Walk") 
			{
				player->GetAnimator()->SetAnimation("Walk"); 
			}
		} 
		else 
		{
			if (player->GetAnimator()->GetCurrentntAnimationClip() != "Idle") 
			{
				player->GetAnimator()->SetAnimation("Idle");
			} 
		} 
		// 毎フレームUpdateで再生 
		player->GetAnimator()->Update();
	} 

	// ターゲットが見つかった場合のみ、ロックオン維持処理へ////////////////このあたりがわるさしている？
	auto target = player->GetLockOnTarget(); 

	if (target)
	{
		player->LockOnDir();

		// 敵方向へ体を向ける 
		player->UpdateLockOn();

		// 距離・死亡などによる解除判定 
	}
	else
	{ 
		// ターゲットがいない（見つからなかった or 解除済み）
		return PLAYER_STATE_IDLE; 
	} 

	// UpdateLockOnの結果で解除された場合（nullptrになった） 
	if (!player->GetLockOnTarget())
	{
		return PLAYER_STATE_IDLE;
	} 

	// 継続中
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

	// 前の攻撃のヒット情報をクリア
	player->ClearHitTable();

	// クールダウン開始
	player->SetCoolDownTimer(60);

	m_CurrentAnimCount = 0;

	// 入力フラグ初期化
	isAttack1Pressed = false;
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
	const PlayerAttackInfo& attackInfo = g_PrightattackInfos[0]; 

	///--- 入力受付 ---///

	// RightAttack1中にXキーが押されたら
	if (InputManager::CheckHitKeyDown(KEY_INPUT_X))
	{
		isAttack1Pressed = true;
	}

	// 強攻撃派生用 Z キー
	if (InputManager::CheckHitKeyDown(KEY_INPUT_Z))
	{
		player->ClearAttackMove();
		return PLAYER_STATE_HEAVYATTACK1;
	}

	// 現在のアニメーションフレームのカウント
	m_CurrentAnimCount++;

	// アニメーションの終了フレームを取得
	int EndAnim = parent->GetAnimator()->GetAnimationClip("RightAttack1")->GetEndFrame();


	///--- 踏み込み処理 ---///

	// 弱攻撃1の踏み込みフレーム
	const int StepStart  = attackInfo.stepStartFrame;
	const int StepEnd    = attackInfo.stepEndFrame;
	const float StepMove = attackInfo.stepMovePerFrame;   // デバッグ用に大きめでOK

	if (m_CurrentAnimCount >= StepStart && m_CurrentAnimCount <= StepEnd)
	{
		UpdateMoveSkill(parent, StepMove);
	}
	else
	{
		player->ClearAttackMove();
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

	//Wキーが押されていたら前方回避状態へ遷移
	if (InputManager::CheckHitKeyDown(KEY_INPUT_U))
	{
		// クールダウンをリセット
		player->ResetCoolDown();

		player->ClearAttackMove();

		return PLAYER_STATE_FORWARDSTEP;
	}

	// Sキーが押されていたら後方回避（BackStep）状態へ遷移
	if (InputManager::CheckHitKeyDown(KEY_INPUT_J))
	{
		// クールダウンをリセット
		player->ResetCoolDown();

		player->ClearAttackMove();

		return PLAYER_STATE_BACKSTEP;
	}

	// Aキーが押されていたら左方向に回避状態へ遷移
	if (InputManager::CheckHitKeyDown(KEY_INPUT_H))
	{
		// クールダウンをリセット
		player->ResetCoolDown();

		player->ClearAttackMove();

		return PLAYER_STATE_LEFTSTEP;
	}

	// Dキーが押されていたら右方向に回避状態へ遷移
	if (InputManager::CheckHitKeyDown(KEY_INPUT_K))
	{
		// クールダウンをリセット
		player->ResetCoolDown();

		player->ClearAttackMove();

		return PLAYER_STATE_RIGHTSTEP;
	}

	// Gキーが押されていたらガード状態へ遷移
	if (InputManager::CheckHitKeyDown(KEY_INPUT_G))
	{
		// クールダウンをリセット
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

	// Hitテーブルをリセット（Attack1→Attack2で再ヒットできるように）
	player->ClearHitTable();

	// 攻撃後硬直
	player->SetCoolDownTimer(60);

	// 攻撃中は移動停止
	parent->SetSpeed(0.0f);

	// フレーム管理初期化
	m_CurrentAnimCount = 0.0f;

	isAttack2Pressed = false;
}

void PSRightAttack2::OnExit(GameObject* parent)
{
	m_CurrentAnimCount = 0.0f;

	isAttack2Pressed = false;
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
	const PlayerAttackInfo& attackInfo = g_PrightattackInfos[1];

	// Xキーが押されたら
	if (InputManager::CheckHitKeyDown(KEY_INPUT_X))
	{
		isAttack2Pressed = true;
	}

	// 強攻撃派生用 Z キー
	if (InputManager::CheckHitKeyDown(KEY_INPUT_Z))
	{
		player->ClearAttackMove();
		return PLAYER_STATE_HEAVYATTACK1;
	}

	m_CurrentAnimCount++;

	// アニメ終了フレーム
	int EndAnim = parent->GetAnimator()->GetAnimationClip("RightAttack2")->GetEndFrame();

	///--- 踏み込み処理 ---///
	const int StepStart  = attackInfo.stepStartFrame;
	const int StepEnd    = attackInfo.stepEndFrame;
	const float StepMove = attackInfo.stepMovePerFrame;

	if (m_CurrentAnimCount >= StepStart && m_CurrentAnimCount <= StepEnd)
	{
		UpdateMoveSkill(parent, StepMove);
	}
	else
	{
		player->ClearAttackMove();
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

	//Wキーが押されていたら前方回避状態へ遷移
	if (InputManager::CheckHitKeyDown(KEY_INPUT_U))
	{
		// クールダウンをリセット
		player->ResetCoolDown();

		return PLAYER_STATE_FORWARDSTEP;
	}

	// Sキーが押されていたら後方回避（BackStep）状態へ遷移
	if (InputManager::CheckHitKeyDown(KEY_INPUT_J))
	{
		// クールダウンをリセット
		player->ResetCoolDown();

		return PLAYER_STATE_BACKSTEP;
	}

	// Aキーが押されていたら左方向に回避状態へ遷移
	if (InputManager::CheckHitKeyDown(KEY_INPUT_H))
	{
		// クールダウンをリセット
		player->ResetCoolDown();

		return PLAYER_STATE_LEFTSTEP;
	}

	// Dキーが押されていたら右方向に回避状態へ遷移
	if (InputManager::CheckHitKeyDown(KEY_INPUT_K))
	{
		// クールダウンをリセット
		player->ResetCoolDown();

		return PLAYER_STATE_RIGHTSTEP;
	}

	// Gキーが押されていたら右方向に回避状態へ遷移
	if (InputManager::CheckHitKeyDown(KEY_INPUT_G))
	{
		// クールダウンをリセット
		player->ResetCoolDown();

		return PLAYER_STATE_GUARD;
	}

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

	
	// Hitテーブルをリセット（Attack3単体終了後に次攻撃のため）
	player->ClearHitTable();

	// フィニッシュなので硬直長め
	player->SetCoolDownTimer(80);

	// 攻撃中は移動停止
	parent->SetSpeed(0.0f);

	m_CurrentAnimCount = 0.0f;
}

void PSRightAttack3::OnExit(GameObject* parent)
{
	m_CurrentAnimCount = 0.0f;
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
	const PlayerAttackInfo& attackInfo = g_PrightattackInfos[2];

	// 強攻撃派生用 Z キー
	if (InputManager::CheckHitKeyDown(KEY_INPUT_Z))
	{
		player->ClearAttackMove();
		return PLAYER_STATE_HEAVYATTACK1;
	}

	// アニメーションフレーム更新
	m_CurrentAnimCount++;

	int EndAnim = parent->GetAnimator()->GetAnimationClip("RightAttack3")->GetEndFrame();

	///--- フィニッシュ踏み込み処理 ---///
	const int StepStart  = attackInfo.stepStartFrame;
	const int StepEnd    = attackInfo.stepEndFrame;
	const float StepMove = attackInfo.stepMovePerFrame;

	if (m_CurrentAnimCount >= StepStart && m_CurrentAnimCount <= StepEnd)
	{
		UpdateMoveSkill(parent, StepMove);
	}
	else
	{
		player->ClearAttackMove();
	}

	///--- キー入力判定　---///

	//Wキーが押されていたら前方回避状態へ遷移
	if (InputManager::CheckHitKeyDown(KEY_INPUT_U))
	{
		// クールダウンをリセット
		player->ResetCoolDown();
		player->ClearAttackMove();

		return PLAYER_STATE_FORWARDSTEP;
	}

	// Sキーが押されていたら後方回避（BackStep）状態へ遷移
	if (InputManager::CheckHitKeyDown(KEY_INPUT_J))
	{
		// クールダウンをリセット
		player->ResetCoolDown();
		player->ClearAttackMove();

		return PLAYER_STATE_BACKSTEP;
	}

	// Aキーが押されていたら左方向に回避状態へ遷移
	if (InputManager::CheckHitKeyDown(KEY_INPUT_H))
	{
		// クールダウンをリセット
		player->ResetCoolDown();

		player->ClearAttackMove();
		return PLAYER_STATE_LEFTSTEP;
	}

	// Dキーが押されていたら右方向に回避状態へ遷移
	if (InputManager::CheckHitKeyDown(KEY_INPUT_K))
	{
		// クールダウンをリセット
		player->ResetCoolDown();
		player->ClearAttackMove();

		return PLAYER_STATE_RIGHTSTEP;
	}

	// Gキーが押されていたら右方向に回避状態へ遷移
	if (InputManager::CheckHitKeyDown(KEY_INPUT_G))
	{
		// クールダウンをリセット
		player->ResetCoolDown();
		player->ClearAttackMove();

		return PLAYER_STATE_GUARD;
	}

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

	// Hitテーブルリセット（再ヒット可能に）
	player->ClearHitTable();

	// 攻撃後硬直（弱攻撃より長めに設定）
	player->SetCoolDownTimer(90);

	// 攻撃中は移動停止
	parent->SetSpeed(0.0f);

	// フレームカウント初期化
	m_CurrentAnimCount = 0.0f;

	isHeavyAttack1Pressed = false;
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
	const PlayerAttackInfo& attackInfo = g_PheavyattackInfos[0];

	// 強攻撃の次段用キー（例：Zキー）入力チェック
	if (InputManager::CheckHitKeyDown(KEY_INPUT_Z))
	{
		isHeavyAttack1Pressed = true;
	}

	m_CurrentAnimCount++;

	// アニメ終了フレーム
	int EndAnim = parent->GetAnimator()->GetAnimationClip("HeavyAttack1")->GetEndFrame();


	///--- 踏み込み処理 ---///
	const int StepStart = attackInfo.stepStartFrame;
	const int StepEnd =   attackInfo.stepEndFrame;
	const float StepMove = attackInfo.stepMovePerFrame;

	if (m_CurrentAnimCount >= StepStart && m_CurrentAnimCount <= StepEnd)
	{
		UpdateMoveSkill(parent, StepMove);
	}
	else
	{
		player->ClearAttackMove();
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

	///--- 回避・ガード判定 ---///
	if (InputManager::CheckHitKeyDown(KEY_INPUT_U))
	{
		player->ResetCoolDown();
		return PLAYER_STATE_FORWARDSTEP;
	
	}

	if (InputManager::CheckHitKeyDown(KEY_INPUT_J)) 
	{
		player->ResetCoolDown(); 
		return PLAYER_STATE_BACKSTEP; 
	}

	if (InputManager::CheckHitKeyDown(KEY_INPUT_H)) 
	{
		player->ResetCoolDown();
		return PLAYER_STATE_LEFTSTEP; 
	}

	if (InputManager::CheckHitKeyDown(KEY_INPUT_K))
	{
		player->ResetCoolDown();
		return PLAYER_STATE_RIGHTSTEP; 
	}

	if (InputManager::CheckHitKeyDown(KEY_INPUT_G))
	{
		player->ResetCoolDown(); return PLAYER_STATE_GUARD; 
	}

	// アニメ終了時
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
	const PlayerAttackInfo& attackInfo = g_PheavyattackInfos[1];

	m_CurrentAnimCount++;

	int EndAnim = parent->GetAnimator()->GetAnimationClip("HeavyAttack2")->GetEndFrame();

	///--- 踏み込み処理 ---///
	const int StepStart  = attackInfo.stepStartFrame;
	const int StepEnd    = attackInfo.stepEndFrame;
	const float StepMove = attackInfo.stepMovePerFrame;

	if (m_CurrentAnimCount >= StepStart && m_CurrentAnimCount <= StepEnd)
	{
		UpdateMoveSkill(parent, StepMove);
	}
	else
	{
		player->ClearAttackMove();
	}


	// 回避・ガード判定
	if (InputManager::CheckHitKeyDown(KEY_INPUT_U)) 
	{
		player->ResetCoolDown(); 
		return PLAYER_STATE_FORWARDSTEP;
	}

	if (InputManager::CheckHitKeyDown(KEY_INPUT_J)) 
	{ 
		player->ResetCoolDown(); 
		return PLAYER_STATE_BACKSTEP; 
	}

	if (InputManager::CheckHitKeyDown(KEY_INPUT_H))
	{ 
		player->ResetCoolDown(); 
		return PLAYER_STATE_LEFTSTEP; 
	}

	if (InputManager::CheckHitKeyDown(KEY_INPUT_K)) 
	{ 
		player->ResetCoolDown();
		return PLAYER_STATE_RIGHTSTEP; 
	}

	if (InputManager::CheckHitKeyDown(KEY_INPUT_G)) 
	{ 
		player->ResetCoolDown(); 
		return PLAYER_STATE_GUARD;
	}

	// アニメ終了時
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

	// SP消費
	player->UseSP(cost);

	// カウンタ初期化
	m_CurrentAnimCount = 0.0f;

	// 突進可能かどうか
	m_isChargeMoving = false;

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
	const PlayerSkillInfo& skillInfo = g_PskillInfos[0];

	// アニメーションフレーム進行
	m_CurrentAnimCount++;

	///--- フィニッシュ踏み込み処理 ---///
	const int StepStart  = skillInfo.stepStartFrame;
	const int StepEnd    = skillInfo.stepEndFrame;
	const float StepMove = skillInfo.stepMovePerFrame;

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
		UpdateMoveSkill(parent, skillInfo.stepMovePerFrame);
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

	// スキル使用中フラグON
	player->SetUsingSkill(true);
	
	// 入力ロック
	//player->SetInputLocked(true);

	// アニメーション
	player->GetAnimator()->SetAnimation("WideAttack");

	// SP消費
	player->UseSP(cost);

	// フレームカウンタ初期化
	m_CurrentAnimCount = 0.0f;

	// 踏み込みフラグ初期化
	m_isWideMoving = false;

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

	// 移動リセット
	player->ClearAttackMove();

	// 入力ロック解除
	player->SetInputLocked(false);
	m_CurrentAnimCount = 0.0f;
	
	m_CurrentAnimCount = 0.0f;
	m_isWideMoving = false;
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
	const PlayerSkillInfo& skillInfo = g_PskillInfos[1];

	// アニメーションフレーム進行
	m_CurrentAnimCount++;


	///--- 踏み込み判定 ---///
	const int StepStart  = skillInfo.stepStartFrame;
	const int StepEnd    = skillInfo.stepEndFrame;
	const float StepMove = skillInfo.stepMovePerFrame;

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
		UpdateMoveSkill(parent, skillInfo.stepMovePerFrame);
	}
	else
	{
		player->ClearAttackMove();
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


			// 状態をIdleに戻す
			return PLAYER_STATE_IDLE;
		}

	}

	// 続行
	return PLAYER_STATE_WIDEATTACK;
}
