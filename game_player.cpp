// プレイヤー処理全般（モデル・攻撃・ロックオン・描画）
#include "Master.h"
#include "game_player.h"
#include "game_playerstate.h"
#include "game_enemy.h"
#include "game_filed.h"
#include "game_UI.h"
#include "game_MainCamera.h"
#include "DxLib.h"
#include <cassert>
#include <algorithm>
#include "InputManager.h"
#include "SoundManager.h"

//------------------------------------------------------------------------------------------------------------
//【構造体】キーフレーム構造体
//------------------------------------------------------------------------------------------------------------
struct KEYFRAME
{
	float  Key;	// 何フレーム目か（時間）
	VECTOR Rot; // このフレームでの回転角度
};


//------------------------------------------------------------------------------------------------------------
//【構造体】アニメーション1セット分
//------------------------------------------------------------------------------------------------------------
struct ANIMATION
{
	KEYFRAME rarm[5];  // 右腕の動き
	KEYFRAME larm[5];  // 左腕の動き
	KEYFRAME rleg[5];  // 右足の動き
	KEYFRAME lleg[5];  // 左足の動き
};


//------------------------------------------------------------------------------------------------------------
// ベクトル線形補間（start と end の間を t(0.0～1.0) で補間） 
//------------------------------------------------------------------------------------------------------------
//VECTOR DxlibLerp(VECTOR& start, VECTOR& end, float t)
//{
//	VECTOR ret;
//	ret = VAdd(start, VScale(VSub(end, start), t));	
//
//	return ret;
//}




//------------------------------------------------------------------------------------------------------------
// 【Playerクラス】コンストラクタ／デストラクタ
//------------------------------------------------------------------------------------------------------------
Player::Player()
{
	m_fsm = nullptr;

	m_field = nullptr;

	m_LockOnRange = 2000.0f;	//　ロックオンのできる範囲

	m_isJumpStart = false;

	m_isAvoid = false;

	m_attackMove = VGet(0.0f, 0.0f, 0.0f);

	m_isAttackMove = false;

	m_isLockOn = false;

	m_releaseLockOn = false;

	PlayerDead = false;

	m_lockOnTarget = nullptr;

	m_currentTargetIndex = 0;

	m_groundMargin = 0.0;

	m_fadeStarted = false;
}

Player::~Player()
{
	Uninit();
}

//------------------------------------------------------------------------------------------------------------
// 【初期化】プレイヤーのセットアップ（モデル・カメラ・アニメ設定）
//------------------------------------------------------------------------------------------------------------
void Player::Init()
{
	m_fsm = nullptr;

	// 3D描画設定（奥行き有効、ライティング無効など）
	SetUseZBuffer3D(TRUE);		// Zバッファ有効
	SetWriteZBuffer3D(TRUE);	// Zバッファ書き込み有効
	SetUseBackCulling(TRUE);	// 背後ポリゴンの
	SetBackgroundColor(128, 128, 128);
	
	// カメラ操作
	SetCameraPositionAndTarget_UpVecY
	(
		VGet(0.0f, 0.0f, -1000.0f),	// カメラ位置
		VGet(0.0f, 0.0f, 0.0f)				// 注視点
	);

	///---　right関係  ---///

	// ライティング有効
	SetUseLighting(true);
	SetLightEnable(TRUE);

	// アンビエントライト（全体の明るさ）
	SetGlobalAmbientLight(GetColorF(0.85f, 1.0f, 0.95f, 0.0f));

	// ディレクショナルライト（太陽光っぽく斜め上から）
	VECTOR lightDir = VNorm(VGet(0.3f, -1.0f, 0.4f));
	SetLightDirection(lightDir);

	// メインライト（光の色）
	SetLightDifColor(GetColorF(1.0f, 1.0f, 0.95f, 0.0f));

	// スペキュラ（反射光）を少し強めに
	SetLightSpcColor(GetColorF(1.0f, 1.0f, 1.0f, 0.0f));

	// ライト側環境光（影の柔らかさ）
	SetLightAmbColor(GetColorF(0.5f, 0.5f, 0.55f, 0.0f));

	MATERIALPARAM mat = { 0 };

	// モデルの基本色（Diffuse）
	mat.Diffuse = GetColorF(0.75f, 0.75f, 0.75f, 1.0f);

	// 環境光（Ambient）の受け取り具合（明るさを底上げ）
	mat.Ambient = GetColorF(0.35f, 0.35f, 0.35f, 1.0f);

	// ハイライトの色（Specular）
	mat.Specular = GetColorF(0.3f, 0.3f, 0.3f, 1.0f);

	// 自己発光（Emissive） ← 少しだけ入れると見やすくなる
	mat.Emissive = GetColorF(0.05f, 0.05f, 0.05f, 1.0f);

	// ハイライトの鋭さ（Power） ← 大きいほど金属っぽくキラッとになる
	mat.Power = 12.0f;

	// モデルにマテリアル反映
	SetMaterialParam(mat);
	

	// モデル作成
	CreateModel("Resource/Player/skins-body.png");
	
	// アニメーションまとめた関数
	PlayerAllAnim();
};


//------------------------------------------------------------------------------------------------------------
// モデル関係
//------------------------------------------------------------------------------------------------------------

// 【モデル作成】人型モデル作成 + 剣のアタッチ
void Player::CreateModel(const std::string& CharaTexName)
{

	//  共通人型モデルを作成（CharaBase）
	CharaBase::CreateModel("Resource/Player/skins-body.png");

	//  剣をWeaponクラスで作成
	m_weapon.CreateSword(SwordType::PlayerSword);

	//  Weapon 内の剣モデル（根本 Handle）を取得
	DxlibBox* m_swordModel = m_weapon.GetSwordHandle();

	// モデルが存在すればPlayer の右腕 "larm" に親子付けして登録
	if (m_swordModel)
	{
		PSwordsman.AddModel("m_sword", *m_swordModel, "larm");
	}
}


// 【武器更新】プレイヤー左腕の動きに剣モデルを追従させる
void Player::UpdateWeapon()
{
	// プレイヤーのモデルから「左腕（larm）」の部位を取得
	DxlibBox* larm = PSwordsman.GetModel("larm");

	// 左腕のモデルが存在なら
	if (larm)
	{
		// 左腕の現在の変換行列（位置・回転・スケール）を取得
		MATRIX* larmMat = larm->GetMatrix();

		// 左腕の行列が取得できた場合に武器を更新
		if (larmMat)
		{
			// 左腕の行列を基に武器の位置・向きを更新
			m_weapon.Update(*larmMat);
		}
	}
}

void Player::StartJump(float jumpPower)
{
	// ジャンプ開始フレーム用フラグ
	m_isJumpStart = true;

	// 地面から離れる
	m_isGround = false;

	// ジャンプ初速を与える
	m_velocityY = jumpPower;
}

void Player::SetAvoidMove(const VECTOR& move)
{
	m_avoidMove = move;
	m_isAvoid = true;
}

void Player::ClearAvoidMove()
{
	m_avoidMove = VGet(0.0f, 0.0f, 0.0f);
	m_isAvoid = false;
}

bool Player::IsAvoid() const
{
	return m_isAvoid;
}

void Player::SetAttackMove(const VECTOR& move)
{
	m_attackMove = move;
	m_isAttackMove = true;
}

void Player::ClearAttackMove()
{
	m_attackMove = VGet(0, 0, 0);
	m_isAttackMove = false;
}

bool Player::IsAttackMove() const
{
	return m_isAttackMove;
}

void Player::UpdateMove()
{
	VECTOR pos = GetPos();
	VECTOR dir = GetDir();
	float  spd = GetSpeed();

	if (IsKnockback() || PlayerDead)
	{
		return;
	}

	// -----------------------------
	// 回避移動（最優先）
	// -----------------------------
	if (m_isAvoid)
	{
		pos.x += m_avoidMove.x;
		pos.z += m_avoidMove.z;

		// Yは回避では触らない
		SetPos(pos);

		// モデルボックス更新
		if (GetModel())
		{
			GetModel()->UpdateBoxTransform();
		}

		// 毎フレーム必ずクリア
		ClearAvoidMove();

		return; // ← 他の移動を完全に止める
	}

	// -----------------------------
	// 攻撃移動（回避がない場合）
	// -----------------------------
	if (m_isAttackMove)
	{
		pos.x += m_attackMove.x;
		pos.z += m_attackMove.z;

		// Yはスキルでは触らない
		SetPos(pos);

		// モデルボックス更新
		if (GetModel())
		{
			GetModel()->UpdateBoxTransform();
		}

		// 毎フレーム必ずクリア
		ClearAttackMove();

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
// 攻撃判定関係
//-------------------------------------------------------------------------------------------------

// Player→Enemyの攻撃ヒット処理関数
void Player::CheckAttackHit()
{
	// 現在のFSM（状態機械）を取得
	m_fsm = GetFSM();

	// 現在のアニメーションを取得する
	int m_state = m_fsm->GetCurrentState();

	// 弱攻撃フラグ
	bool RightAttack = (m_state == PLAYER_STATE_RIGHTATTACK1 || m_state == PLAYER_STATE_RIGHTATTACK2    
						|| m_state == PLAYER_STATE_RIGHTATTACK3);  
	
	// 強攻撃フラグ
	bool HeavyAttack = (m_state == PLAYER_STATE_HEAVYATTACK1 || m_state == PLAYER_STATE_HEAVYATTACK2);

	// スキルフラグ
	bool SkillAttack = (m_state == PLAYER_STATE_CHATGEATTACK || m_state == PLAYER_STATE_WIDEATTACK);


	if (!RightAttack && !HeavyAttack && !SkillAttack)
	{
		return;
	}


	// 弱攻撃判定
	if (RightAttack)
	{
		// 攻撃情報を取得
		PlayerAttackInfo rightAttackinfoinfo;

		//攻撃状態のアニメーション中だけ判定
		switch (m_state)
		{
		case PLAYER_STATE_RIGHTATTACK1:
			rightAttackinfoinfo = g_PrightattackInfos[0];
			break;
		case PLAYER_STATE_RIGHTATTACK2:
			rightAttackinfoinfo = g_PrightattackInfos[1];
			break;
		case PLAYER_STATE_RIGHTATTACK3:
			rightAttackinfoinfo = g_PrightattackInfos[2];
			break;
		}

		// AttackID を確定
		int attackID = rightAttackinfoinfo.AttackID;

		// 弱攻撃のダメージ
		int Damage = rightAttackinfoinfo.damage;

		float Knockback = rightAttackinfoinfo.maxKnockBack;

		float Blink = rightAttackinfoinfo.Blink;

		float AddAttack = rightAttackinfoinfo.AddSP;

		// 敵リストを走査
		for (auto& enemy : g_enemyList)
		{
			// NULLチェック
			if (!enemy)
			{
				continue;
			}

			// この攻撃IDで既にヒットしていたらスキップ(同じ攻撃IDで既に当たっていないかチェック)
			if (m_hitTable[enemy] == attackID)
			{
				continue;
			}

			// 敵の位置と半径を取得して剣の刃部分との当たり判定
			if (m_weapon.CheckHitEnemy(enemy->GetPos(), enemy->GetHitRadius()))
			{
				// 初ヒット → 記録する
				m_hitTable[enemy] = attackID;

				// 攻撃方向（プレイヤー → 敵）を計算
				VECTOR hitDir = VNorm(VSub(enemy->GetPos(), GetPos()));

				// 無敵時間リセット 
				enemy->ResetInvincible();

				// 敵へのダメージ処理（ダメージ量、無敵判定フレーム、ノックバック方向）
				enemy->TakeDamage(Damage, 60, hitDir);

				// ノックバック開始（info.maxKnockBackで威力を設定）
				enemy->StartKnockback(hitDir, Knockback, 60);

				// ヒット時に敵を点滅させる（演出）
				enemy->StartBlink(Blink);

				// 弱攻撃が当たったら少しSPを回復
				AddSPByAttack(AddAttack);
			}
		}

	}
	// 強攻撃判定
	else if (HeavyAttack)
	{
		// 攻撃情報を取得
		PlayerAttackInfo heavyAttackinfo;

		//攻撃状態のアニメーション中だけ判定
		switch (m_state)
		{
		case PLAYER_STATE_HEAVYATTACK1:
			heavyAttackinfo = g_PheavyattackInfos[0];
			break;
		case PLAYER_STATE_HEAVYATTACK2:
			heavyAttackinfo = g_PheavyattackInfos[1];
			break;
		}

		// AttackID を確定
		int attackID = heavyAttackinfo.AttackID;

		// 弱攻撃のダメージ
		int Damage = heavyAttackinfo.damage;

		float Knockback = heavyAttackinfo.maxKnockBack;

		float Blink = heavyAttackinfo.Blink;

		float AddAttack = heavyAttackinfo.AddSP;

		// 敵リストを走査
		for (auto& enemy : g_enemyList)
		{
			// NULLチェック
			if (!enemy)
			{
				continue;
			}

			// この攻撃IDで既にヒットしていたらスキップ(同じ攻撃IDで既に当たっていないかチェック)
			if (m_hitTable[enemy] == attackID)
			{
				continue;
			}

			// 敵の位置と半径を取得して剣の刃部分との当たり判定
			if (m_weapon.CheckHitEnemy(enemy->GetPos(), enemy->GetHitRadius()))
			{
				// 初ヒット → 記録する
				m_hitTable[enemy] = attackID;

				// 攻撃方向（プレイヤー → 敵）を計算
				VECTOR hitDir = VNorm(VSub(enemy->GetPos(), GetPos()));

				// 無敵時間リセット 
				enemy->ResetInvincible();

				// 敵へのダメージ処理（ダメージ量、無敵判定フレーム、ノックバック方向）
				enemy->TakeDamage(Damage, 60, hitDir);

				// ノックバック開始（info.maxKnockBackで威力を設定）
				enemy->StartKnockback(hitDir, Knockback, 60);

				// ヒット時に敵を点滅させる（演出）
				enemy->StartBlink(Blink);

				// 弱攻撃が当たったら少しSPを回復
				AddSPByAttack(AddAttack);
			}
		}

	}
	else if (SkillAttack)
	{
		// 攻撃情報を取得
		PlayerSkillInfo PSkillinfo;

		//攻撃状態のアニメーション中だけ判定
		switch (m_state)
		{
		case PLAYER_STATE_CHATGEATTACK:	//(スキル１)
			PSkillinfo = g_PskillInfos[0];
			break;
		case PLAYER_STATE_WIDEATTACK:	// (スキル２)
			PSkillinfo = g_PskillInfos[1];
			break;
		}

		int skllID = PSkillinfo.SkillID;

		int Damage = PSkillinfo.damage;

		int KnockBack = PSkillinfo.maxKnockBack;

		int Blink = PSkillinfo.Blink;


		// 敵リストを走査
		for (auto& enemy : g_enemyList)
		{
			// NULLチェック
			if (!enemy)
			{
				continue;
			}


			// この攻撃IDで既にヒットしていたらスキップ(同じ攻撃IDで既に当たっていないかチェック)
			if (m_hitTable[enemy] == skllID)
			{
				continue;
			}

			// スキル別 当たり判定
			if (m_state == PLAYER_STATE_WIDEATTACK)
			{
				// スキル2：広範囲判定（後で実装）
				isHit = CheckWideRange(enemy, PSkillinfo);
			}
			else
			{
				// スキル1：敵の位置と半径を取得して剣の刃部分との当たり判定
				isHit = m_weapon.CheckHitEnemy(enemy->GetPos(), enemy->GetHitRadius());
			}

			if (!isHit)
			{
				continue;
			}

			// 初ヒット → 記録する
			m_hitTable[enemy] = skllID;

			// 攻撃方向（プレイヤー → 敵）を計算
			VECTOR hitDir = VNorm(VSub(enemy->GetPos(), GetPos()));

			// 無敵時間リセット 
			enemy->ResetInvincible();

			// 敵へのダメージ処理（ダメージ量、無敵判定フレーム、ノックバック方向）
			enemy->TakeDamage(Damage, 60, hitDir);

			// ノックバック開始（info.maxKnockBackで威力を設定）
			enemy->StartKnockback(hitDir, KnockBack, 60);

			// ヒット時に敵を点滅させる（演出）
			enemy->StartBlink(Blink);
		}		
	}
}

bool Player::CheckWideRange(Enemy* enemy, const PlayerSkillInfo& info)
{
	VECTOR PlayerPos = GetPos();
	VECTOR EnemyPos = enemy->GetPos();

	VECTOR toEnemy = VSub(EnemyPos, PlayerPos);

	float dist = VSize(toEnemy);

	// 半径判定（円形）
	if (dist > info.range)
	{
		return false;
	}

	// 向き判定（扇形にしたい場合）
	if (info.angle < 360.0f)
	{
		VECTOR dir = VNorm(GetDir());
		VECTOR toE = VNorm(toEnemy);

		float dot = VDot(dir, toE);
		float angle = acosf(dot) * 180.0f / DX_PI;

		if (angle > info.angle * 0.5f)
		{
			return false;
		}
	}

	return true;
}


// ヒットテーブルをクリア
void Player::ClearHitTable()
{
	m_hitTable.clear();
}


void Player::UpdateMoveSE()
{
	PMoveSE nextSE = PMoveSE::None;

	if (m_isMoving)
	{
		nextSE = m_isRun ? PMoveSE::Run : PMoveSE::Walk;
	}

	// 状態が同じなら何もしない（←超重要）
	if (nextSE == m_currentMoveSE)
	{
		return;
	}

	// 一旦すべて止める
	SoundManager::Instance().StopSE("Resource/Sound/GameMain/PlayerSE/PWalk.mp3");
	SoundManager::Instance().StopSE("Resource/Sound/GameMain/PlayerSE/PRun.mp3");

	// 必要なSEだけ鳴らす
	switch (nextSE)
	{
	case PMoveSE::Walk:
		SoundManager::Instance().PlaySE("Resource/Sound/GameMain/PlayerSE/PWalk.mp3");
		break;

	case PMoveSE::Run:
		SoundManager::Instance().PlaySE("Resource/Sound/GameMain/PlayerSE/PRun.mp3");
		break;

	case PMoveSE::None:
	default:
		break;

	}

	m_currentMoveSE = nextSE;
}



//----------------------------------------------------------------------------------------------------------	
// ロックオン関係
//----------------------------------------------------------------------------------------------------------

// プレイヤーのロックオン範囲内の敵リストを更新
void Player::UpdateEnemiesInRange()
{
	// まずリストをクリア
	m_enemiesInRange.clear();

	// 登録されている全敵をチェック
	for (auto& enemy : g_enemyList)
	{
		// Enemyが見当たらない、Enemyが死亡していたらスキップ
		if (enemy == nullptr || enemy->IsDead())
		{
			continue;
		}

		// プレイヤーと敵の距離を計算
		VECTOR EnemyPos = enemy->GetPos();
		VECTOR PlayerPos = GetPos();
		VECTOR EnemyDir = VSub(EnemyPos, PlayerPos);

		float dist = VSize(EnemyDir);

		// ロックオン範囲内なら候補に追加
		if (dist <= m_LockOnRange)
		{
			m_enemiesInRange.push_back(enemy);
		}
	}

	// 範囲内に敵がいなければロックオン解除
	if (m_enemiesInRange.empty())
	{
		if (!IsLockOn())
		{
			m_lockOnTarget = nullptr;
		}
		return;
	}

	// 近い順にソート
	std::sort(m_enemiesInRange.begin(), m_enemiesInRange.end(),
		[this](Enemy* a, Enemy* b)
		{ 
			return VSize(VSub(a->GetPos(), GetPos())) < VSize(VSub(b->GetPos(), GetPos()));
		});

	// 現在のターゲットが範囲外なら先頭に切り替える
	if (!m_lockOnTarget || std::find(m_enemiesInRange.begin(), m_enemiesInRange.end(), m_lockOnTarget) == m_enemiesInRange.end())
	{
		m_currentTargetIndex = 0;
		SetLockOnTarget(m_enemiesInRange[m_currentTargetIndex]);
	}
	else
	{
		// 現在ターゲットのインデックスを更新
		auto it = std::find(m_enemiesInRange.begin(), m_enemiesInRange.end(), m_lockOnTarget);
		m_currentTargetIndex = static_cast<int>(std::distance(m_enemiesInRange.begin(), it));
	}
}

// 【ロックオン切替】Q/E入力でロックオン対象を変更
void Player::SwitchLockOnTarget(int direction)
{
	if (m_enemiesInRange.size() < 2)
	{
		return; // 範囲内に2体以上いない場合は切り替え禁止
	}


	// 現在インデックスを進める
	m_currentTargetIndex += direction;

	// 範囲をループさせる
	if (m_currentTargetIndex < 0)
	{
		m_currentTargetIndex = (int)m_enemiesInRange.size() - 1;
	}
	else if (m_currentTargetIndex >= (int)m_enemiesInRange.size())
	{
		m_currentTargetIndex = 0;
	}

	// 新しいターゲットを設定
	SetLockOnTarget(m_enemiesInRange[m_currentTargetIndex]);
}


// ロックオンマーカーをEnemyの頭上に描画
void Player::DrawEnemyMarkers()
{
	// 現在のロックオンターゲットを取得
	Enemy* target = GetLockOnTarget();
	if (!target || target->IsDead())
	{
		return; // ターゲットがいない、または死亡しているなら描画しない
	}

	// ResourceManagerからマーカー画像を取得
	ResourceManager* rm = Master::resManager;
	int lockOnMarkerTex = rm->GetImage("Resource/Image/GameMain/TargetMarker.png");

	// 万が一まだロードされていなければ読み込む
	if (lockOnMarkerTex == -1)
	{
		lockOnMarkerTex = rm->LoadImageFromFile("Resource/Image/GameMain/TargetMarker.png");
	}


	// 敵リストを取得
	for (auto& enemy : g_enemyList)
	{
		if (!enemy || enemy->IsDead())// 死亡済みはスキップ
		{
			continue;
		}

		// 敵の頭上位置（オフセットはモデルに応じて調整）
		VECTOR enemyHeadPos = GetLockOnTarget()->GetPos();
		enemyHeadPos.y += 100.0f; // 敵の高さ分

		// 3D座標 → 2Dスクリーン座標に変換
		VECTOR screenPos = ConvWorldPosToScreenPos(enemyHeadPos);
		int screenX = static_cast<int>(screenPos.x);
		int screenY = static_cast<int>(screenPos.y);

		// 画像サイズ取得
		int texW, texH;
		GetGraphSize(lockOnMarkerTex, &texW, &texH);

		// 画面にマーカー描画
		DrawGraph(screenX - texW /2, screenY - texH / 2, lockOnMarkerTex, TRUE);
	}
}

// ロックオンされた敵だけ画面上に大きくHP表示
void Player::DrawLockedOnEnemyHP()
{
	Enemy* target = GetLockOnTarget();
	if (!target || target->IsDead())
	{
		return;
	}

	float hpRate = (float)target->GetHP() / target->GetMaxHP();

	int barW = 650;
	int barH = 55;

	// ---- 中央上に描画 ----
	
	// 現在のウィンドウの大きさを取得
	int screenW, screenH;
	GetWindowSize(&screenW, &screenH);

	int x = screenW / 2 - barW / 2;
	int y = 50;

	// 枠
	DrawBox(x, y, x + barW, y + barH, GetColor(0, 0, 0), FALSE);

	// 色
	int color;
	if (hpRate >= 0.5)
	{
		color = GetColor(0, 255, 0);
	}
	else if (hpRate >= 0.25)
	{

		color = GetColor(255, 255, 0);
	}
	else
	{
		color = GetColor(255, 0, 0);
	}

	// 本体
	DrawBox(x, y, x + barW * hpRate, y + barH, color, TRUE);
}

//  距離・キー入力・敵死亡でロックオン解除処理
void Player::UpdateLockOn()
{
	
	// ロックオンしていなければ何もしない
	if (!IsLockOn())
	{
		return;
	}

	// 現在のロックオンターゲットを取得
	Enemy* target = GetLockOnTarget();

	
	// targetがいなかったら
	if (target == nullptr)
	{
		return;
	}

	// ターゲット死亡時は即解除
	if (target->IsEnemyDead())
	{
		m_releaseLockOn = true;
	}

	// 距離チェック（ロックオン範囲外）
	VECTOR toEnemy = VSub(target->GetPos(), GetPos());
	float distToEnemy  = VSize(toEnemy);

	if (distToEnemy > m_LockOnRange)
	{
		m_releaseLockOn = true;
	}

	// ロック解除処理（ここに一本化）
	if (m_releaseLockOn)
	{
		SetLockOnTarget(nullptr);	// Player側のロックオン解除
		m_isLockOn = false;         // ロックオン状態をOFF
		m_releaseLockOn = false;    // フラグ初期化
	}
}

// プレイヤーをターゲット方向へ向ける
void Player::LockOnDir()
{
	// PlayerのPosとEnemyPO
	VECTOR PlayerPos = GetPos();

	VECTOR EnemyPos  = GetLockOnTarget()->GetPos();

	// 敵方向ベクトル（プレイヤー→敵）
	VECTOR EnemyDir = VSub(EnemyPos, PlayerPos);

	// 敵方向の角度を算出
	float targetAngleY = atan2f(EnemyDir.x, EnemyDir.z) + DX_PI;

	// 現在の回転角を取得
	VECTOR currentRot   = GetRot();
	float  currentAngleY = currentRot.y;
	
	// 角度差を正規化
	float delta = targetAngleY - currentAngleY;

	// 角度差を -π～π の範囲に正規化
	while (delta > DX_PI)  delta -= 2.0f  * DX_PI;
	while (delta < -DX_PI) delta += 2.0f * DX_PI;


	// スムーズに回転補間
	float turnSpeed = 0.15f; //(大きいほど速く向く）
	currentAngleY += delta * turnSpeed;

	// プレイヤーの回転を反映
	SetRot(VGet(currentRot.x, currentAngleY, currentRot.z));
}


// スキルクールダウン更新
void Player::UpdateSkillCoolDown(float delta, GameUI* ui)
{
	for (int i = 0; i < 2; i++)
	{
		if (ui->m_skillTimer[i] > 0.0f)
		{
			ui->m_skillTimer[i] -= delta;
			if (ui->m_skillTimer[i] < 0.0f)
			{
				ui->m_skillTimer[i] = 0.0f;
			}
		}
	}
}

// プレイヤーのステータス更新後などで呼ぶ
void Player::UpdateUI(GameUI* ui)
{
	if (!ui)
	{
		return;
	}

	// HP・SP の更新
	ui->SetHP(m_currenthp, m_maxHp);
	ui->SetSP(m_currentsp, m_maxSp);

	// スキルクールタイムをUIへ通知
	for (int i = 0; i < 2; i++)
	{
		ui->SetSkillCooldown(i, ui->m_skillTimer[i], ui->m_skillTimerMax[i]);
	}
}

// スキルが再び使えるようにする関数
bool Player::CanUseSkill(int index) const
{
	return m_ui->m_skillTimer[index] <= 0.0f;
}

void Player::BlockSkillInput()
{
	m_InputLock = true;
}

void Player::ClearSkillInputBlock()
{
	m_InputLock = false;
}

bool Player::IsSkillInputBlocked() const
{
	return m_InputLock;
}

//------------------------------------------------------------------------------------------------------------
// 【地面判定】左右の足(Box)を使った正確な接地判定
//------------------------------------------------------------------------------------------------------------
void Player::CheckGround()
{
	// ジャンプ上昇中は絶対に接地させない
	if (m_velocityY > 0.0f || m_isJumpStart)
	{
		m_isGround = false;
		m_isJumpStart = false; // 次フレームから有効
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

	// 平均 or 最小
	float footY = min(rFootY, lFootY);

	CheckGroundByFootY(footY);
}


//------------------------------------------------------------------------------------------------------------
// 【壁判定】Modelの各部位から飛ばすRay地点を取得
//------------------------------------------------------------------------------------------------------------
void Player::CheckWall()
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
	const float legDepth  = 50.0f;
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
// 更新関係
//----------------------------------------------------------------------------------------------------------

// 更新処理（アニメーション・状態遷移・ロックオン管理）
int Player::Update()
{
	
	//  死亡中はここで完全分岐
	if (PlayerDead)
	{
		// アニメーション更新だけは必要
		m_animator.Update();

		DeadUpdate();
		UpdateFadeOut();

		return 0; // ← FSM・入力・移動・ロックオン全部止める
	}

	///--- 入力状態取得 ---///

	// キー設定したクラスを使えるようにする。
	InputManager::Update();

	///--- 状態更新（FSM・ノックバックなど）---///
	UpdateBlink();

	UpdateFadeOut();

	UpdateKnockback();

	// 状態管理（FSM）
	if (m_fsm)
	{
		m_fsm->Update(this);
	}

	// 無敵状態の更新
	CharaBase::UpdateInvincible();

	///--- 物理処理（移動・当たり判定）---///

	// 物理前
	ApplyGravity();

	// 移動処理
	UpdateMove();

	// 地面・坂判定（接地）
	CheckGround();

	// 壁を考慮した水平移動（XZ）
	CheckWall();

	///--- 攻撃・武器・当たり判定 ---///

	// 剣の更新
	UpdateWeapon();


	///--- アニメーション更新 ---///

	// アニメーション更新
	m_animator.Update();

	// --- 死亡中の進行処理 ---
	TakeHitUpdate();


	///--- モデルへ最終位置を反映 ---///

	// 体のモデルの位置と回転を同期//////////////////////////////////ここを一回転など専用の奴に変える。
	DxlibBox* body = PSwordsman.GetModel("body");
	if (body)
	{
		// プレイヤーの位置と回転をモデルに反映
		body->SetPos(m_pos.x, m_pos.y, m_pos.z);
		body->SetRot(m_rot.x, m_rot.y, m_rot.z);
	}
	
	// ボーン(Box)のワールド行列確定
	PSwordsman.UpdateBoxTransform();

	// モデル更新
	PSwordsman.Update();


	///--- UI・数値更新 ---///

	// フレーム時間（delta）を仮に1.0fで計算
	const float dt = 1.0f;

	// スキルクールタイムを減らす
	UpdateSkillCoolDown(dt, m_ui);

	// UI更新
	UpdateUI(m_ui);

	// SP自然回復を毎フレーム更新
	UpdateSP();  // ←ここで毎フレーム呼ぶ

	UpdateMoveSE();

	return 0;
}


void Player::DebugPadInput()
{
	//int padState = InputManager::padNow;

	//// ボタンごとの表示
	//printfDx("Pad State: 0x%08X", padState);

	//printfDx("A  : %d", InputManager::PressPad(PAD_INPUT_A));
	//printfDx("B  : %d", InputManager::PressPad(PAD_INPUT_B));
	//printfDx("X  : %d", InputManager::PressPad(PAD_INPUT_X));
	//printfDx("Y  : %d", InputManager::PressPad(PAD_INPUT_Y));
	//printfDx("L  : %d", InputManager::PressPad(PAD_INPUT_L));
	//printfDx("R  : %d", InputManager::PressPad(PAD_INPUT_R));
	//printfDx("LL : %d", InputManager::PressPad(PAD_INPUT_LL)); // L2
	//printfDx("RR : %d", InputManager::PressPad(PAD_INPUT_RR)); // R2
	//printfDx("Start : %d", InputManager::PressPad(PAD_INPUT_START));
	//printfDx("Up    : %d", InputManager::PressPad(PAD_INPUT_UP));
	//printfDx("Down  : %d", InputManager::PressPad(PAD_INPUT_DOWN));
	//printfDx("Left  : %d", InputManager::PressPad(PAD_INPUT_LEFT));
	//printfDx("Right : %d", InputManager::PressPad(PAD_INPUT_RIGHT));

	
}

//------------------------------------------------------------------------------------------------------------
// 描画処理関係
//------------------------------------------------------------------------------------------------------------

// 描画処理（モデル描画・ロックオンマーカー・デバッグ可視化）
void Player::Draw()
{
	// 現在再生中のアニメーション名をDxLib上に描画
	std::string animName = "Player:";
	animName += m_animator.GetCurrentntAnimationClip() + "\n";
	//printfDx(animName.c_str());

	// 現在のHPを左上に描画
	//printfDx("Player HP: %d\n", m_currenthp);

	// 現在のSPを左上に描画
	//printfDx("Player SP: %d\n", m_currentsp);

	DebugPadInput();

	// ロックオン中のEnemy
	if (m_lockOnTarget) 
	{
		//printfDx("TargetEnemy:%s\n", GetLockOnTarget()->GetTag().c_str());
	}

	VECTOR pos = GetPos();

	//printfDx("groundY=%.2f\n", groundY);
	//printfDx("posX=%.2f", pos.x);
	//printfDx("posY=%.2f", pos.y);
	//printfDx("posZ=%.2f\n", pos.z);
	//printfDx("footY=%.2f\n", lowestFootY);
	//printfDx("grav=%.2f\n", m_gravity);
	//printfDx("HitWall=%d\n ", m_hitWall);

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

    // フォールバック（UnityChan未ロード時）
	PSwordsman.Draw();

	// 剣の描画
	m_weapon.Draw();

	SetDrawBright(255, 255, 255); // リセット
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);


	// ロックオンされていれば画面下にデカHP表示
	if (IsLockOn())
	{
		DrawLockedOnEnemyHP();
	}



	// デバッグ用の赤い球を描画(当たり判定：仮)
	//DrawSphere3D(GetPos(), m_hitRadius, 8, GetColor(255, 0, 0), GetColor(255, 0, 0), false);

	// Playerのロックオン可能範囲
	//DrawSphere3D(GetPos(), m_LockOnRange, 16, GetColor(0, 255, 0), GetColor(0, 255, 0), FALSE);

	//ロックオン中の敵マーカーを描画 
	DrawEnemyMarkers();

	if (m_ui)
	{
		m_ui->Draw();
	}
}

//--------------------------------------------------------------------------------------------
// 被ダメージ処理
//----------------------------------------------------------------------------------------------------------

// PlayerがEnemyの剣によって攻撃されたらHPをdamage分減らす。
void Player::TakeDamage(int damage, int invincibleTimer, const VECTOR& hitDir)
{
	// すでに死亡していたら何もしないまたは、無敵中なら
	if (PlayerDead || IsDead() || IsInvincible())
	{
		return;
	}
	
	// 共通のHP減少
	CharaBase::TakeDamage(damage, invincibleTimer, hitDir);

	// 被弾したときにSPゲージ回復
	AddSPOnDamaged(5);

	if (!GetGuarding())
	{
		if (m_currenthp > 0)
		{
			// 被弾アニメ再生
			GetAnimator()->SetAnimation("Hit");

			SoundManager::Instance().PlaySE("Resource/Sound/GameMain/PlayerSE/PAttack_ByHit.mp3"); // AttackHitSE 

			hitDamage = true;
		}
		else
		{
			// HP0なら死亡処理
			isDead();
		}
	}
}

// 被弾更新
void Player::TakeHitUpdate()
{
	if (!hitDamage || PlayerDead || IsDead())
	{
		return;
	}

	// 現在のアニメーション終了フレームを取得
	EndAnim = m_animator.GetAnimationClip("Hit")->GetEndFrame();

	currentFrame = m_animator.GetCurrentFrame();

	// 死亡アニメ終了 → フェード開始
	if (currentFrame >= EndAnim && hitDamage)
	{
		ClearHitFlag();

		GetAnimator()->SetAnimation("Idle");
	}
}


void Player::ClearHitFlag()
{
	hitDamage = false;
}

//--------------------------------------------------------------------------------------------
// 死亡処理
//----------------------------------------------------------------------------------------------------------

// HPが0でフェードアウト開始
void Player::isDead()
{
	if (PlayerDead || IsDead())
	{
		return;
	}

	PlayerDead = true;

	// 死亡アニメ再生
	GetAnimator()->SetAnimation("Dead");
	SoundManager::Instance().PlaySE("Resource/Sound/GameMain/PlayerSE/PDead.mp3"); // DeadSE 
	SetSpeed(0.0f);

	// Hitフラグクリア
	ClearHitFlag();
}


void Player::DeadUpdate()
{
	if (!PlayerDead || IsDead())
	{
		return;
	}

	// 現在のアニメーション終了フレームを取得
	EndAnim = m_animator.GetAnimationClip("Dead")->GetEndFrame();

	currentFrame = m_animator.GetCurrentFrame();

	// 死亡アニメ終了 → フェード開始
	if (!m_fadeStarted && currentFrame >= EndAnim)
	{
		m_fadeStarted = true;
		StartFadeOut();
	}

	// フェード終了 → リザルトへ
	if (m_fadeStarted && !IsFadeOut())
	{
		//Master::objectManager->RemoveObjectByTag("player");

		clsDx();
		Master::sceneManager->SetScene("GAMEOVER");
	}
}

//------------------------------------------------------------------------------------------------------------
// アニメーションまとめた関数(いずれまとめる.cppとかに移行する)
//------------------------------------------------------------------------------------------------------------
void Player::PlayerAllAnim(void)
{
	////////////--- アニメーションの初期化 ---/////////////

	///---  Walkアニメーション  ---///
	AnimationClip walk;
	{//rarm
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0,   VGet(DX_PI / 9, 0.0f, 0.0f)));    // 少し後ろ
		anim.AddKeyFrame(KeyFrame(40, VGet(-DX_PI / 9, 0.0f, 0.0f)));    // 前に振る
		anim.AddKeyFrame(KeyFrame(80, VGet(DX_PI / 9, 0.0f, 0.0f)));    // 後ろへ戻す
		anim.AddKeyFrame(KeyFrame(120, VGet(-DX_PI / 9, 0.0f, 0.0f)));    // 前
		anim.AddKeyFrame(KeyFrame(160, VGet(DX_PI / 9, 0.0f, 0.0f)));    // 後ろ
		anim.SetTag("rarm");
		walk.AddAnimation(anim);
	}
	{//larm
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(-DX_PI / 9, 0.0f, 0.0f)));    // 前に
		anim.AddKeyFrame(KeyFrame(40, VGet(DX_PI / 9, 0.0f, 0.0f)));    // 後ろに
		anim.AddKeyFrame(KeyFrame(80, VGet(-DX_PI / 9, 0.0f, 0.0f)));    // 前に
		anim.AddKeyFrame(KeyFrame(120, VGet(DX_PI / 9, 0.0f, 0.0f)));    // 後ろ
		anim.AddKeyFrame(KeyFrame(160, VGet(-DX_PI / 9, 0.0f, 0.0f)));    // 前
		anim.SetTag("larm");
		walk.AddAnimation(anim);
	}
	{//rleg
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(-DX_PI / 12, 0.0f, 0.0f)));   // 前へ
		anim.AddKeyFrame(KeyFrame(40, VGet(DX_PI / 12, 0.0f, 0.0f)));   // 後ろへ
		anim.AddKeyFrame(KeyFrame(80, VGet(-DX_PI / 12, 0.0f, 0.0f)));   // 前に戻す
		anim.AddKeyFrame(KeyFrame(120, VGet(DX_PI / 12, 0.0f, 0.0f)));   // 後ろ
		anim.AddKeyFrame(KeyFrame(160, VGet(-DX_PI / 12, 0.0f, 0.0f)));   // 前
		anim.SetTag("rleg");
		walk.AddAnimation(anim);
	}
	{//lleg
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(DX_PI / 12, 0.0f, 0.0f)));   // 後ろへ
		anim.AddKeyFrame(KeyFrame(40, VGet(-DX_PI / 12, 0.0f, 0.0f)));   // 前へ
		anim.AddKeyFrame(KeyFrame(80, VGet(DX_PI / 12, 0.0f, 0.0f)));   // 後ろへ戻す
		anim.AddKeyFrame(KeyFrame(120, VGet(-DX_PI / 12, 0.0f, 0.0f)));   // 前
		anim.AddKeyFrame(KeyFrame(160, VGet(DX_PI / 12, 0.0f, 0.0f)));   // 後ろ
		anim.SetTag("lleg");
		walk.AddAnimation(anim);
	}
	// アニメーション設定
	walk.SetEndFrame(120.0f);
	walk.SetLoop(true);
	m_animator.AddAnimationClip("Walk", walk);

	///---  Runアニメーション  ---///
	AnimationClip run;
	{// 右腕
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(DX_PI / 6, 0.0f, 0.0f)));   // 少し後ろ
		anim.AddKeyFrame(KeyFrame(15, VGet(-DX_PI / 6, 0.0f, 0.0f)));   // 前に振る
		anim.AddKeyFrame(KeyFrame(30, VGet(DX_PI / 6, 0.0f, 0.0f)));   // 後ろへ戻す
		anim.AddKeyFrame(KeyFrame(45, VGet(-DX_PI / 6, 0.0f, 0.0f)));   // 前
		anim.AddKeyFrame(KeyFrame(60, VGet(DX_PI / 6, 0.0f, 0.0f)));   // 後ろ
		anim.SetTag("rarm");
		run.AddAnimation(anim);
	}
	{// 左腕
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(-DX_PI / 6, 0.0f, 0.0f)));   // 前に
		anim.AddKeyFrame(KeyFrame(15, VGet(DX_PI / 6, 0.0f, 0.0f)));   // 後ろに
		anim.AddKeyFrame(KeyFrame(30, VGet(-DX_PI / 6, 0.0f, 0.0f)));   // 前に
		anim.AddKeyFrame(KeyFrame(45, VGet(DX_PI / 6, 0.0f, 0.0f)));   // 後ろ
		anim.AddKeyFrame(KeyFrame(60, VGet(-DX_PI / 6, 0.0f, 0.0f)));   // 前
		anim.SetTag("larm");
		run.AddAnimation(anim);
	}
	{// 右脚
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(-DX_PI / 8, 0.0f, 0.0f)));   // 前へ
		anim.AddKeyFrame(KeyFrame(15, VGet(DX_PI / 8, 0.0f, 0.0f)));   // 後ろへ
		anim.AddKeyFrame(KeyFrame(30, VGet(-DX_PI / 8, 0.0f, 0.0f)));   // 前に戻す
		anim.AddKeyFrame(KeyFrame(45, VGet(DX_PI / 8, 0.0f, 0.0f)));   // 後ろ
		anim.AddKeyFrame(KeyFrame(60, VGet(-DX_PI / 8, 0.0f, 0.0f)));   // 前
		anim.SetTag("rleg");
		run.AddAnimation(anim);
	}
	{// 左脚
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(DX_PI / 8, 0.0f, 0.0f)));   // 後ろへ
		anim.AddKeyFrame(KeyFrame(15, VGet(-DX_PI / 8, 0.0f, 0.0f)));   // 前へ
		anim.AddKeyFrame(KeyFrame(30, VGet(DX_PI / 8, 0.0f, 0.0f)));   // 後ろへ戻す
		anim.AddKeyFrame(KeyFrame(45, VGet(-DX_PI / 8, 0.0f, 0.0f)));   // 前
		anim.AddKeyFrame(KeyFrame(60, VGet(DX_PI / 8, 0.0f, 0.0f)));   // 後ろ
		anim.SetTag("lleg");
		run.AddAnimation(anim);
	}
	// アニメーション設定
	run.SetEndFrame(45.0f);   // 歩行より短めでスピード感
	run.SetLoop(true);
	m_animator.AddAnimationClip("Run", run);

	///--- JumpUp（ジャンプ上昇用）アニメーション ---///
	AnimationClip jumpUp;

	{// rarm（勢いよく上げる）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));   // 構え
		anim.AddKeyFrame(KeyFrame(8, VGet(DX_PI / 6, 0.0f, 0.0f)));   // 振り上げ
		anim.AddKeyFrame(KeyFrame(16, VGet(DX_PI / 5, 0.0f, 0.0f)));   // 最大
		anim.SetTag("rarm");
		jumpUp.AddAnimation(anim);
	}

	{// larm（逆位相）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(8, VGet(-DX_PI / 6, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(16, VGet(-DX_PI / 5, 0.0f, 0.0f)));
		anim.SetTag("larm");
		jumpUp.AddAnimation(anim);
	}

	{// rleg（踏み切り）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(-DX_PI / 10, 0.0f, 0.0f)));   // ため
		anim.AddKeyFrame(KeyFrame(8, VGet(0.0f, 0.0f, 0.0f)));   // 伸ばす
		anim.AddKeyFrame(KeyFrame(16, VGet(DX_PI / 18, 0.0f, 0.0f)));   // 少し前
		anim.SetTag("rleg");
		jumpUp.AddAnimation(anim);
	}

	{// lleg
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(-DX_PI / 10, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(8, VGet(0.0f, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(16, VGet(DX_PI / 18, 0.0f, 0.0f)));
		anim.SetTag("lleg");
		jumpUp.AddAnimation(anim);
	}

	// フレーム設定（上昇だけなので短め）
	jumpUp.SetEndFrame(16.0f);
	jumpUp.SetLoop(false);

	// Animatorに追加
	m_animator.AddAnimationClip("JumpUp", jumpUp);


	///--- JumpFallアニメーション ---///
	AnimationClip jumpFall;

	{// rarm（落下時：少し前＆下）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(-DX_PI / 12, 0.0f, 0.0f))); // 少し下
		anim.AddKeyFrame(KeyFrame(15, VGet(-DX_PI / 8, 0.0f, 0.0f))); // 落下強調
		anim.AddKeyFrame(KeyFrame(30, VGet(-DX_PI / 12, 0.0f, 0.0f))); // 戻す
		anim.SetTag("rarm");
		jumpFall.AddAnimation(anim);
	}

	{// larm（rarmの逆）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(-DX_PI / 12, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(15, VGet(-DX_PI / 8, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(30, VGet(-DX_PI / 12, 0.0f, 0.0f)));
		anim.SetTag("larm");
		jumpFall.AddAnimation(anim);
	}

	{// rleg（前足）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(DX_PI / 20, 0.0f, 0.0f))); // 軽く前
		anim.AddKeyFrame(KeyFrame(15, VGet(DX_PI / 12, 0.0f, 0.0f))); // 着地構え
		anim.AddKeyFrame(KeyFrame(30, VGet(DX_PI / 20, 0.0f, 0.0f))); // 戻す
		anim.SetTag("rleg");
		jumpFall.AddAnimation(anim);
	}

	{// lleg（後ろ足）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(-DX_PI / 24, 0.0f, 0.0f))); // 少し後ろ
		anim.AddKeyFrame(KeyFrame(15, VGet(-DX_PI / 18, 0.0f, 0.0f))); // バランス取り
		anim.AddKeyFrame(KeyFrame(30, VGet(-DX_PI / 24, 0.0f, 0.0f))); // 戻す
		anim.SetTag("lleg");
		jumpFall.AddAnimation(anim);
	}

	// フレーム数とループ設定
	jumpFall.SetEndFrame(30.0f);
	jumpFall.SetLoop(true);

	// Animatorに追加
	m_animator.AddAnimationClip("JumpFall", jumpFall);


	///--- 回避アニメーション ---///

	// 前方回避
	AnimationClip forwardStep;
	{// body（前傾して勢いを出す）
		//Animation anim;
		//anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));      // 通常姿勢
		//anim.AddKeyFrame(KeyFrame(3, VGet(-DX_PI / 12, 0.0f, 0.0f)));      // 前傾
		//anim.AddKeyFrame(KeyFrame(6, VGet(-DX_PI / 8, 0.0f, 0.0f)));      // 前に滑り込む
		//anim.AddKeyFrame(KeyFrame(10, VGet(-DX_PI / 12, 0.0f, 0.0f)));      // 傾きキープ
		//anim.AddKeyFrame(KeyFrame(16, VGet(0.0f, 0.0f, 0.0f)));      // 元の姿勢に戻る
		//anim.SetTag("body");
		//forwardStep.AddAnimation(anim);
	}
	{// rarm（バランスを取る）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(3, VGet(DX_PI / 8, 0.0f, 0.0f)));      // 後ろに振ってバランス取り
		anim.AddKeyFrame(KeyFrame(6, VGet(-DX_PI / 12, 0.0f, 0.0f)));      // 前進時に戻す
		anim.AddKeyFrame(KeyFrame(12, VGet(0.0f, 0.0f, 0.0f)));      // 落ち着く
		anim.SetTag("rarm");
		forwardStep.AddAnimation(anim);
	}
	{// larm（剣を持っている想定）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(3, VGet(-DX_PI / 10, DX_PI / 10, 0.0f)));   // 溜め（構える）
		anim.AddKeyFrame(KeyFrame(6, VGet(0.0f, DX_PI / 5, 0.0f)));   // 前へ押し出し気味
		anim.AddKeyFrame(KeyFrame(10, VGet(-DX_PI / 16, DX_PI / 10, 0.0f)));   // 揺れ残し
		anim.AddKeyFrame(KeyFrame(16, VGet(0.0f, 0.0f, 0.0f)));   // 構え直し
		anim.SetTag("larm");
		forwardStep.AddAnimation(anim);
	}
	{// rleg（バランスを取る）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(3, VGet(DX_PI / 10, 0.0f, 0.0f)));     // 溜め時に少し後ろ
		anim.AddKeyFrame(KeyFrame(6, VGet(-DX_PI / 8, 0.0f, 0.0f)));     // 前へ滑るとき軽く引く
		anim.AddKeyFrame(KeyFrame(12, VGet(0.0f, 0.0f, 0.0f)));               // 戻る
		anim.SetTag("rleg");
		forwardStep.AddAnimation(anim);
	}
	{// lleg（前に踏み出す）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(3, VGet(-DX_PI / 8, 0.0f, 0.0f)));      // 溜めて膝を曲げる
		anim.AddKeyFrame(KeyFrame(6, VGet(DX_PI / 5, 0.0f, 0.0f)));      // 前へ蹴り出す
		anim.AddKeyFrame(KeyFrame(10, VGet(DX_PI / 10, 0.0f, 0.0f)));      // 滑り中
		anim.AddKeyFrame(KeyFrame(16, VGet(0.0f, 0.0f, 0.0f)));      // 元に戻る
		anim.SetTag("lleg");
		forwardStep.AddAnimation(anim);
	}
	// アニメーション設定
	forwardStep.SetEndFrame(16.0f);
	forwardStep.SetLoop(false);
	m_animator.AddAnimationClip("ForwardStep", forwardStep);


	// 後方回避
	AnimationClip backstep;
	{//body
		//Animation anim;
		//anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));     // 通常姿勢
		//anim.AddKeyFrame(KeyFrame(3, VGet(DX_PI / 18, 0.0f, 0.0f)));     // 一瞬前傾（反応）
		//anim.AddKeyFrame(KeyFrame(6, VGet(-DX_PI / 10, 0.0f, 0.0f)));     // 素早くのけぞり（後ろへ）
		//anim.AddKeyFrame(KeyFrame(10, VGet(-DX_PI / 12, 0.0f, 0.0f)));     // 滑走中（後傾維持）
		//anim.AddKeyFrame(KeyFrame(16, VGet(0.0f, 0.0f, 0.0f)));     // 元に戻る
		//anim.SetTag("body");
		//backstep.AddAnimation(anim);
	}
	{ // larm（剣を持っている腕：防御意識で前方をキープ）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(3, VGet(-DX_PI / 12, DX_PI / 12, 0.0f)));   // 軽く構える
		anim.AddKeyFrame(KeyFrame(6, VGet(-DX_PI / 20, DX_PI / 8, 0.0f)));   // 剣を前に残す
		anim.AddKeyFrame(KeyFrame(10, VGet(-DX_PI / 10, DX_PI / 10, 0.0f)));   // 後退中も角度維持
		anim.AddKeyFrame(KeyFrame(16, VGet(0.0f, 0.0f, 0.0f)));   // 戻す
		anim.SetTag("larm");
		backstep.AddAnimation(anim);
	}
	{ // rleg（後ろ足で押し出す）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(3, VGet(-DX_PI / 12, 0.0f, 0.0f)));        // 蹴る準備
		anim.AddKeyFrame(KeyFrame(6, VGet(DX_PI / 8, 0.0f, 0.0f)));        // 後方へ押し出し
		anim.AddKeyFrame(KeyFrame(10, VGet(DX_PI / 10, 0.0f, 0.0f)));        // 滑走維持
		anim.AddKeyFrame(KeyFrame(16, VGet(0.0f, 0.0f, 0.0f)));        // 戻る
		anim.SetTag("rleg");
		backstep.AddAnimation(anim);
	}
	{ // lleg（前足を引き寄せる）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(3, VGet(-DX_PI / 16, 0.0f, 0.0f)));       // 溜め
		anim.AddKeyFrame(KeyFrame(6, VGet(-DX_PI / 6, 0.0f, 0.0f)));       // 後ろへ引く
		anim.AddKeyFrame(KeyFrame(10, VGet(-DX_PI / 12, 0.0f, 0.0f)));       // 滑走
		anim.AddKeyFrame(KeyFrame(16, VGet(0.0f, 0.0f, 0.0f)));              // 戻す
		anim.SetTag("lleg");
		backstep.AddAnimation(anim);
	}
	// アニメーション設定
	backstep.SetEndFrame(16.0f);
	backstep.SetLoop(false);
	m_animator.AddAnimationClip("BackStep", backstep);

	// 横回避（右）
	AnimationClip rightStep;
	{ // body（やや右に傾く）
		//Animation anim;
		//anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));     // 通常
		//anim.AddKeyFrame(KeyFrame(3, VGet(0.0f, -DX_PI / 18, 0.0f)));     // 右に傾く（準備）
		//anim.AddKeyFrame(KeyFrame(6, VGet(0.0f, -DX_PI / 10, 0.0f)));     // 滑る最中
		//anim.AddKeyFrame(KeyFrame(10, VGet(0.0f, -DX_PI / 20, 0.0f)));     // 傾き緩和
		//anim.AddKeyFrame(KeyFrame(16, VGet(0.0f, 0.0f, 0.0f)));     // 元に戻る
		//anim.SetTag("body");
		//rightStep.AddAnimation(anim);
	}
	{// rarm（右側でバランスを取る）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(3, VGet(-DX_PI / 8, DX_PI / 18, 0.0f)));  // 外側に開く
		anim.AddKeyFrame(KeyFrame(6, VGet(-DX_PI / 10, DX_PI / 12, 0.0f)));  // バランス維持
		anim.AddKeyFrame(KeyFrame(10, VGet(-DX_PI / 12, 0.0f, 0.0f)));  // 戻し始め
		anim.AddKeyFrame(KeyFrame(16, VGet(0.0f, 0.0f, 0.0f)));
		anim.SetTag("rarm");
		rightStep.AddAnimation(anim);
	}
	{ // larm（剣を持つ腕：内側で構えを保つ）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(3, VGet(-DX_PI / 10, -DX_PI / 12, 0.0f)));  // 軽く構える
		anim.AddKeyFrame(KeyFrame(6, VGet(-DX_PI / 8, -DX_PI / 18, 0.0f)));  // 滑走中
		anim.AddKeyFrame(KeyFrame(10, VGet(-DX_PI / 12, -DX_PI / 24, 0.0f)));  // バランス調整
		anim.AddKeyFrame(KeyFrame(16, VGet(0.0f, 0.0f, 0.0f)));
		anim.SetTag("larm");
		rightStep.AddAnimation(anim);
	}
	{// rleg（押し出す）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(3, VGet(-DX_PI / 10, 0.0f, 0.0f)));        // 溜め
		anim.AddKeyFrame(KeyFrame(6, VGet(DX_PI / 8, 0.0f, 0.0f)));        // 蹴り出し
		anim.AddKeyFrame(KeyFrame(10, VGet(DX_PI / 12, 0.0f, 0.0f)));        // 滑走
		anim.AddKeyFrame(KeyFrame(16, VGet(0.0f, 0.0f, 0.0f)));
		anim.SetTag("rleg");
		rightStep.AddAnimation(anim);
	}
	{ // lleg（受け止め）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(3, VGet(DX_PI / 12, 0.0f, 0.0f)));        // 受ける準備
		anim.AddKeyFrame(KeyFrame(6, VGet(-DX_PI / 8, 0.0f, 0.0f)));        // 体重受け止め
		anim.AddKeyFrame(KeyFrame(10, VGet(-DX_PI / 16, 0.0f, 0.0f)));        // 滑走
		anim.AddKeyFrame(KeyFrame(16, VGet(0.0f, 0.0f, 0.0f)));
		anim.SetTag("lleg");
		rightStep.AddAnimation(anim);
	}

	// アニメーション設定
	rightStep.SetEndFrame(16.0f);
	rightStep.SetLoop(false);
	m_animator.AddAnimationClip("RightStep", rightStep);


	// 横回避（左）
	AnimationClip leftStep;
	{ // body（左に傾く）
		//Animation anim;
		//anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		//anim.AddKeyFrame(KeyFrame(3, VGet(0.0f, DX_PI / 18, 0.0f)));         // 左に傾く
		//anim.AddKeyFrame(KeyFrame(6, VGet(0.0f, DX_PI / 10, 0.0f)));         // 滑走中
		//anim.AddKeyFrame(KeyFrame(10, VGet(0.0f, DX_PI / 20, 0.0f)));         // 緩和
		//anim.AddKeyFrame(KeyFrame(16, VGet(0.0f, 0.0f, 0.0f)));
		//anim.SetTag("body");
		//leftStep.AddAnimation(anim);
	}
	{ // rarm（剣を持たない方：内側）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(3, VGet(-DX_PI / 10, -DX_PI / 12, 0.0f)));   // 軽く構える
		anim.AddKeyFrame(KeyFrame(6, VGet(-DX_PI / 8, -DX_PI / 18, 0.0f)));   // 滑走中
		anim.AddKeyFrame(KeyFrame(10, VGet(-DX_PI / 12, -DX_PI / 24, 0.0f)));   // 緩和
		anim.AddKeyFrame(KeyFrame(16, VGet(0.0f, 0.0f, 0.0f)));
		anim.SetTag("rarm");
		leftStep.AddAnimation(anim);
	}
	{ // larm（剣を持つ腕：外側でバランス）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0,  VGet( 0.0f,              0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(3,  VGet(-DX_PI / 8,  -DX_PI / 18, 0.0f)));   // 外側へ開く
		anim.AddKeyFrame(KeyFrame(6,  VGet(-DX_PI / 10, -DX_PI / 12, 0.0f)));   // 維持
		anim.AddKeyFrame(KeyFrame(10, VGet(-DX_PI / 12,        0.0f, 0.0f)));   // 戻す
		anim.AddKeyFrame(KeyFrame(16, VGet( 0.0f,              0.0f, 0.0f)));
		anim.SetTag("larm");
		leftStep.AddAnimation(anim);
	}
	{ // rleg（受け止め）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0,  VGet( 0.0f,       0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(3,  VGet( DX_PI / 12, 0.0f, 0.0f)));        // 受け準備
		anim.AddKeyFrame(KeyFrame(6,  VGet(-DX_PI / 8,  0.0f, 0.0f)));        // 支える
		anim.AddKeyFrame(KeyFrame(10, VGet(-DX_PI / 16, 0.0f, 0.0f)));        // 滑走
		anim.AddKeyFrame(KeyFrame(16, VGet(0.0f,        0.0f, 0.0f)));
		anim.SetTag("rleg");
		leftStep.AddAnimation(anim);
	}
	{ // lleg（蹴り出す）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0,  VGet(0.0f,        0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(3,  VGet(-DX_PI / 10, 0.0f, 0.0f)));        // 溜め
		anim.AddKeyFrame(KeyFrame(6,  VGet(DX_PI  / 8,   0.0f, 0.0f)));        // 蹴り出し
		anim.AddKeyFrame(KeyFrame(10, VGet(DX_PI  / 12,  0.0f, 0.0f)));        // 滑走
		anim.AddKeyFrame(KeyFrame(16, VGet(0.0f,        0.0f, 0.0f)));
		anim.SetTag("lleg");
		leftStep.AddAnimation(anim);
	}
	// アニメーション設定
	leftStep.SetEndFrame(16.0f);
	leftStep.SetLoop(false);
	m_animator.AddAnimationClip("LeftStep", leftStep);


	///---  剣でGuardするアニメーション（立ち止まり）  ---///
	AnimationClip guard;
	{// rarm（自然に少し横に置く）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0,   VGet(DX_PI / 1.8,               DX_PI / 16, -DX_PI / 16))); // X=90°で垂直
		anim.AddKeyFrame(KeyFrame(40,  VGet(DX_PI / 1.8 + DX_PI / 128, DX_PI / 16, -DX_PI / 16)));
		anim.AddKeyFrame(KeyFrame(80,  VGet(DX_PI / 1.8 - DX_PI / 128, DX_PI / 16, -DX_PI / 16)));
		anim.AddKeyFrame(KeyFrame(120, VGet(DX_PI / 1.8 + DX_PI / 128, DX_PI / 16, -DX_PI / 16)));
		anim.AddKeyFrame(KeyFrame(160, VGet(DX_PI / 1.8,               DX_PI / 16, -DX_PI / 16))); // 最初と同じ
		anim.SetTag("rarm");
		guard.AddAnimation(anim);
	}
	{// larm（剣でガード）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0,   VGet(DX_PI / 1.8,               -DX_PI / 2.3,  -DX_PI / 20)));   // 始点
		anim.AddKeyFrame(KeyFrame(40,  VGet(DX_PI / 1.8 + DX_PI / 128, -DX_PI / 2.3,  -DX_PI / 20)));  // 少し揺れる
		anim.AddKeyFrame(KeyFrame(80,  VGet(DX_PI / 1.8 - DX_PI / 128, -DX_PI / 2.3,  -DX_PI / 20)));
		anim.AddKeyFrame(KeyFrame(120, VGet(DX_PI / 1.8 + DX_PI / 128, -DX_PI / 2.3,  -DX_PI / 20)));
		anim.AddKeyFrame(KeyFrame(160, VGet(DX_PI / 1.8,               -DX_PI / 2.3,  -DX_PI / 20)));  // 始点と同じに
		anim.SetTag("larm");
		guard.AddAnimation(anim);
	}
	{// rleg（立ち止まり）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0,   VGet(-DX_PI / 12, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(40,  VGet(-DX_PI / 12, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(80,  VGet(-DX_PI / 12, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(120, VGet(-DX_PI / 12, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(160, VGet(-DX_PI / 12, 0.0f, 0.0f)));
		anim.SetTag("rleg");
		guard.AddAnimation(anim);
	}
	{// lleg（立ち止まり）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0,   VGet(DX_PI / 12, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(40,  VGet(DX_PI / 12, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(80,  VGet(DX_PI / 12, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(120, VGet(DX_PI / 12, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(160, VGet(DX_PI / 12, 0.0f, 0.0f)));
		anim.SetTag("lleg");
		guard.AddAnimation(anim);
	}

	// アニメーション設定
	guard.SetEndFrame(160.0f);
	guard.SetLoop(true);
	m_animator.AddAnimationClip("Guard", guard);


	//-------------------------------------------
    // 剣を振るアニメーション（右振り：弱攻撃１）
    //-------------------------------------------
	AnimationClip rightattack1;
	{// body（体幹：前傾 → ひねり → 振り切り → 余韻）
		//Animation anim;
		//anim.AddKeyFrame(KeyFrame(0,  VGet(0.0f, 0.0f, 0.0f)));					// 0F：自然姿勢
		//anim.AddKeyFrame(KeyFrame(4,  VGet(-DX_PI / 40, -DX_PI / 60, 0.0f)));	// 4F：溜め（少し左上を見る＋左肩を引く）
		//anim.AddKeyFrame(KeyFrame(10, VGet(-DX_PI / 20, -DX_PI / 30, 0.0f)));	// 10F：斬撃（体を前に滑り込ませ、腰のひねり最大）
		//anim.AddKeyFrame(KeyFrame(16, VGet(-DX_PI / 18, -DX_PI / 28, 0.0f)));		// 16F：振り切り状態（最大の前傾）
		//anim.AddKeyFrame(KeyFrame(22, VGet(-DX_PI / 18, -DX_PI / 28, 0.0f)));		// 22F：余韻（完全に静止して迫力UP）
		//anim.AddKeyFrame(KeyFrame(30, VGet(-DX_PI / 40, -DX_PI / 60, 0.0f)));	// 30F：ひねりをほどきつつ元に戻る
		//anim.AddKeyFrame(KeyFrame(36, VGet(0.0f, 0.0f, 0.0f)));					// 36F：Idle姿勢に完全復帰
		//
		//anim.SetTag("body");
		//rightattack1.AddAnimation(anim);
	}
	{// rarm（逆手側：身体のバランスを取る）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0,  VGet(0.0f, 0.0f, 0.0f)));					 // 0F：自然な待機姿勢
		anim.AddKeyFrame(KeyFrame(4,  VGet(-DX_PI / 12, DX_PI / 12, 0.0f)));	 // 4F：溜め(逆側の腕を少し開いてバランスを取る)
		anim.AddKeyFrame(KeyFrame(10, VGet(-DX_PI / 10, DX_PI / 8, 0.0f)));		 // 10F：斬撃中(身体のひねりと腕の開きが最大)
		anim.AddKeyFrame(KeyFrame(16, VGet(-DX_PI / 16, DX_PI / 6, 0.0f)));		 // 16F：振り切った直後(バランス保持姿勢)
		anim.AddKeyFrame(KeyFrame(22, VGet(-DX_PI / 16, DX_PI / 6, 0.0f)));		 // 22F：余韻(動きを止めて「振り切り」を強調)
		anim.AddKeyFrame(KeyFrame(30, VGet(-DX_PI / 20, DX_PI / 10, 0.0f)));	 // 30F：戻し途中(斬撃の勢いを収める動き)
		anim.AddKeyFrame(KeyFrame(36, VGet(0.0f, 0.0f, 0.0f)));					 // 36F：完全にIdleの姿勢に戻る
		anim.SetTag("rarm");
		rightattack1.AddAnimation(anim);
	}
	{// larm（メインの剣攻撃動作を行う腕）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));					// 0F：自然な待機姿勢      
		anim.AddKeyFrame(KeyFrame(4, VGet(-DX_PI / 5, DX_PI / 3, 0.0f)));		// 4F：大きく溜める(剣を大きく右下へ引き、攻撃準備姿勢)       
		anim.AddKeyFrame(KeyFrame(10, VGet(DX_PI / 6, -DX_PI / 3, 0.0f)));		// 10F：斬撃(溜めから一気に振り抜く)    
		anim.AddKeyFrame(KeyFrame(16, VGet(DX_PI / 5, -DX_PI / 2.5f, 0.0f)));   // 16F：振り切った位置で静止(攻撃ポーズを見せる)      
		anim.AddKeyFrame(KeyFrame(22, VGet(DX_PI / 5, -DX_PI / 2.5f, 0.0f)));   // 22F：余韻(剣が止まっている演出で迫力を出す)
		anim.AddKeyFrame(KeyFrame(30, VGet(0.0f, -DX_PI / 6, 0.0f)));           // 30F：剣を戻し始める動き      
		anim.AddKeyFrame(KeyFrame(36, VGet(0.0f, 0.0f, 0.0f)));                 // 36F：完全にIdle姿勢へ戻る    

		anim.SetTag("larm");
		rightattack1.AddAnimation(anim);
	}
	{// rleg（溜めから斬撃で前に踏み込む動き）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));			// 0F：自然姿勢
		anim.AddKeyFrame(KeyFrame(4, VGet(-DX_PI / 20, 0.0f, 0.0f)));   // 4F：溜め(後ろ足へ重心を引く)
		anim.AddKeyFrame(KeyFrame(10, VGet(DX_PI / 20, 0.0f, 0.0f)));   // 10F：斬撃と同時に前に踏み出す
		anim.AddKeyFrame(KeyFrame(16, VGet(DX_PI / 18, 0.0f, 0.0f)));   // 16F：踏み込んだ状態で静止
		anim.AddKeyFrame(KeyFrame(22, VGet(DX_PI / 18, 0.0f, 0.0f)));   // 22F：★余韻。足の踏み込みも止めて迫力UP
		anim.AddKeyFrame(KeyFrame(30, VGet(0.0f, 0.0f, 0.0f)));			// 30F：戻し動作
		anim.AddKeyFrame(KeyFrame(36, VGet(0.0f, 0.0f, 0.0f)));			// 36F：自然姿勢へ復帰
		anim.SetTag("rleg");
		rightattack1.AddAnimation(anim);
	}
	{// lleg（溜め時に体重を乗せ、斬撃時は沈み込む）	
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));			// 0F：基本姿勢
		anim.AddKeyFrame(KeyFrame(4, VGet(DX_PI / 14, 0.0f, 0.0f)));	// 4F：溜め(前足に体重を乗せ、安定した構え)に
		anim.AddKeyFrame(KeyFrame(10, VGet(-DX_PI / 20, 0.0f, 0.0f)));  // 10F：斬撃(沈み込みモーションで重さを表現)
		anim.AddKeyFrame(KeyFrame(16, VGet(-DX_PI / 18, 0.0f, 0.0f)));  // 16F：斬撃姿勢のままの位置
		anim.AddKeyFrame(KeyFrame(22, VGet(-DX_PI / 18, 0.0f, 0.0f)));  // 22F：余韻(静止して迫力を演出)
		anim.AddKeyFrame(KeyFrame(30, VGet(0.0f, 0.0f, 0.0f)));			// 30F：姿勢を戻し始める
		anim.AddKeyFrame(KeyFrame(36, VGet(0.0f, 0.0f, 0.0f)));			// 36F：Idleに復帰
		anim.SetTag("lleg");
		rightattack1.AddAnimation(anim);
	}


	// アニメーション設定
	rightattack1.SetEndFrame(36.0f);
	rightattack1.SetLoop(false);  // 攻撃は1回だけ
	m_animator.AddAnimationClip("RightAttack1", rightattack1);


	//-------------------------------------------
	// 剣を振るアニメーション（左振り：弱攻撃２）
	//-------------------------------------------
	AnimationClip rightattack2;
	{// body（前傾して斬撃に勢いを出す）
		//Animation anim;
		//anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));          // 0F：自然姿勢
		//anim.AddKeyFrame(KeyFrame(4, VGet(-DX_PI / 36, 0.0f, 0.0f)));   // 4F：軽く前傾
		//anim.AddKeyFrame(KeyFrame(8, VGet(-DX_PI / 24, 0.0f, 0.0f)));   // 8F：溜めで前傾を強める
		//anim.AddKeyFrame(KeyFrame(14, VGet(-DX_PI / 18, 0.0f, 0.0f)));  // 14F：斬撃直前
		//anim.AddKeyFrame(KeyFrame(20, VGet(-DX_PI / 20, 0.0f, 0.0f)));  // 20F：振り切りで自然に前傾
		//anim.AddKeyFrame(KeyFrame(28, VGet(-DX_PI / 36, 0.0f, 0.0f)));  // 28F：余韻で少し戻る
		//anim.AddKeyFrame(KeyFrame(36, VGet(0.0f, 0.0f, 0.0f)));         // 36F：Idleに復帰
		//anim.SetTag("body");
		//rightattack2.AddAnimation(anim);
	}
	{// rarm（反対側：バランスを取る補助動作）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(-DX_PI / 12, DX_PI / 12, 0.0f)));   // 0F：Attack1の余韻（左上に構えた姿勢）
		anim.AddKeyFrame(KeyFrame(8, VGet(-DX_PI / 10, DX_PI / 8, 0.0f)));    // 8F：体をひねって溜め
		anim.AddKeyFrame(KeyFrame(14, VGet(DX_PI / 12, -DX_PI / 12, 0.0f)));  // 14F：斬撃開始に合わせて肩を切り返す
		anim.AddKeyFrame(KeyFrame(20, VGet(DX_PI / 14, -DX_PI / 14, 0.0f)));  // 20F：振り抜いた後の余韻
		anim.AddKeyFrame(KeyFrame(28, VGet(DX_PI / 16, -DX_PI / 16, 0.0f)));  // 28F：余韻を保持しつつ戻り始める
		anim.AddKeyFrame(KeyFrame(36, VGet(0.0f, 0.0f, 0.0f)));               // 36F：完全に戻す
		
		anim.SetTag("rarm");
		rightattack2.AddAnimation(anim);
	}
	{// larm（メイン：左上→右下に振る）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(DX_PI / 5, -DX_PI / 2.5f, 0.0f)));   // 0F：Attack1終端から引き継ぎ
		anim.AddKeyFrame(KeyFrame(8, VGet(DX_PI / 6, -DX_PI / 2.2f, 0.0f)));   // 8F：深い溜め（腕を後ろに引く）
		anim.AddKeyFrame(KeyFrame(14, VGet(-DX_PI / 4, DX_PI / 4, 0.0f)));     // 14F：斬撃開始
		anim.AddKeyFrame(KeyFrame(20, VGet(-DX_PI / 6, DX_PI / 3, 0.0f)));     // 20F：振り切り
		anim.AddKeyFrame(KeyFrame(28, VGet(-DX_PI / 12, DX_PI / 6, 0.0f)));    // 28F：余韻で少し戻る
		anim.AddKeyFrame(KeyFrame(36, VGet(0.0f, 0.0f, 0.0f)));                // 36F：完全に初期姿勢へ戻る
		
		anim.SetTag("larm");
		rightattack2.AddAnimation(anim);
	}
	{// rleg（重心移動：前→後）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(DX_PI / 20, 0.0f, 0.0f)));   // 0F：Attack1終端の状態
		anim.AddKeyFrame(KeyFrame(10, VGet(-DX_PI / 20, 0.0f, 0.0f))); // 10F：溜めで後ろに重心
		anim.AddKeyFrame(KeyFrame(18, VGet(DX_PI / 16, 0.0f, 0.0f)));  // 18F：振り抜きで前に踏み込む
		anim.AddKeyFrame(KeyFrame(28, VGet(DX_PI / 30, 0.0f, 0.0f)));  // 28F：余韻
		anim.AddKeyFrame(KeyFrame(36, VGet(0.0f, 0.0f, 0.0f)));        // 36F：戻す
		
		anim.SetTag("rleg");
		rightattack2.AddAnimation(anim);
	}
	{// lleg（重心移動：前→後）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(-DX_PI / 20, 0.0f, 0.0f)));  // 0F：Attack1終端の自然な位置
		anim.AddKeyFrame(KeyFrame(10, VGet(DX_PI / 10, 0.0f, 0.0f)));  // 10F：溜めで沈む
		anim.AddKeyFrame(KeyFrame(18, VGet(-DX_PI / 12, 0.0f, 0.0f))); // 18F：斬撃に合わせて押し込む
		anim.AddKeyFrame(KeyFrame(28, VGet(-DX_PI / 36, 0.0f, 0.0f))); // 28F：余韻
		anim.AddKeyFrame(KeyFrame(36, VGet(0.0f, 0.0f, 0.0f)));        // 36F：戻す

		anim.SetTag("lleg");
		rightattack2.AddAnimation(anim);
	}
	// アニメーション設定
	rightattack2.SetEndFrame(36.0f);
	rightattack2.SetLoop(false);
	m_animator.AddAnimationClip("RightAttack2", rightattack2);


	//-------------------------------------------
	// 剣を振るアニメーション（縦斬り：弱攻撃３）
	//-------------------------------------------
	AnimationClip rightattack3;
	{// body（前傾で勢いをつける）
		////Animation anim;
		////anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));                 // 0F：Attack2終端姿勢
		////anim.AddKeyFrame(KeyFrame(6, VGet(-DX_PI / 24, 0.0f, 0.0f)));          // 6F：軽く前傾して溜め
		////anim.AddKeyFrame(KeyFrame(14, VGet(-DX_PI / 18, 0.0f, 0.0f)));         // 14F：振り下ろしで前傾最大
		////anim.AddKeyFrame(KeyFrame(20, VGet(-DX_PI / 20, 0.0f, 0.0f)));         // 20F：振り切りの勢いを保持
		////anim.AddKeyFrame(KeyFrame(28, VGet(-DX_PI / 36, 0.0f, 0.0f)));         // 28F：余韻で自然に戻る
		////anim.AddKeyFrame(KeyFrame(36, VGet(0.0f, 0.0f, 0.0f)));                // 36F：Idleに復帰
		////
		////anim.SetTag("body");
		////rightattack3.AddAnimation(anim);
	}
	{// rarm（反対側：勢いをつける補助動作）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(-DX_PI / 12, DX_PI / 8, 0.0f)));     // 0F：Attack2直後の腕の位置
		anim.AddKeyFrame(KeyFrame(8, VGet(-DX_PI / 8, DX_PI / 5, 0.0f)));      // 8F：腕を後ろに引いて溜め
		anim.AddKeyFrame(KeyFrame(14, VGet(DX_PI / 10, -DX_PI / 6, 0.0f)));    // 14F：振り下ろし開始
		anim.AddKeyFrame(KeyFrame(20, VGet(DX_PI / 12, -DX_PI / 8, 0.0f)));    // 20F：振り切り後の余韻
		anim.AddKeyFrame(KeyFrame(26, VGet(DX_PI / 20, DX_PI / 12, 0.0f)));    // 26F：戻し途中
		anim.AddKeyFrame(KeyFrame(36, VGet(0.0f, 0.0f, 0.0f)));                // 36F：Idle姿勢に復帰
		
		anim.SetTag("rarm");
		rightattack3.AddAnimation(anim);
	}
	{// larm（メイン：上→真下への縦斬り）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(DX_PI / 4, DX_PI / 6, 0.0f)));       // 0F：Attack2終端から継続
		anim.AddKeyFrame(KeyFrame(6, VGet(DX_PI / 3, DX_PI / 4, 0.0f)));       // 6F：大きく溜めて上段構え
		anim.AddKeyFrame(KeyFrame(14, VGet(-DX_PI / 10, -DX_PI / 2, 0.0f)));   // 14F：振り下ろし（真下）
		anim.AddKeyFrame(KeyFrame(20, VGet(-DX_PI / 12, -DX_PI / 3, 0.0f)));   // 20F：振り切り（余韻）
		anim.AddKeyFrame(KeyFrame(26, VGet(0.0f, -DX_PI / 10, 0.0f)));         // 26F：戻し途中
		anim.AddKeyFrame(KeyFrame(36, VGet(0.0f, 0.0f, 0.0f)));                // 36F：Idle姿勢へ
		
		anim.SetTag("larm");
		rightattack3.AddAnimation(anim);
	}
	{// rleg（大きい踏み込み）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(-DX_PI / 16, 0.0f, 0.0f)));           // 0F：Attack2終端の自然な位置
		anim.AddKeyFrame(KeyFrame(10, VGet(DX_PI / 12, 0.0f, 0.0f)));           // 10F：踏み込みで前方向に力を入れる
		anim.AddKeyFrame(KeyFrame(20, VGet(-DX_PI / 24, 0.0f, 0.0f)));          // 20F：振り下ろしに合わせて力を受け止める
		anim.AddKeyFrame(KeyFrame(28, VGet(0.0f, 0.0f, 0.0f)));                 // 28F：戻し
		anim.AddKeyFrame(KeyFrame(36, VGet(0.0f, 0.0f, 0.0f)));                 // 36F：Idleに復帰
		
		anim.SetTag("rleg");
		rightattack3.AddAnimation(anim);
	}
	{// lleg（耐えながら沈む）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(DX_PI / 20, 0.0f, 0.0f)));           // 0F：Attack2終端の自然な位置
		anim.AddKeyFrame(KeyFrame(10, VGet(-DX_PI / 18, 0.0f, 0.0f)));         // 10F：踏ん張って体重を受ける
		anim.AddKeyFrame(KeyFrame(20, VGet(DX_PI / 20, 0.0f, 0.0f)));          // 20F：踏み込み完了
		anim.AddKeyFrame(KeyFrame(28, VGet(0.0f, 0.0f, 0.0f)));                // 28F：余韻で戻す
		anim.AddKeyFrame(KeyFrame(36, VGet(0.0f, 0.0f, 0.0f)));                // 36F：Idleに復帰
		
		anim.SetTag("lleg");
		rightattack3.AddAnimation(anim);
	}
	// アニメーション設定
	rightattack3.SetEndFrame(36.0f);
	rightattack3.SetLoop(false);
	m_animator.AddAnimationClip("RightAttack3", rightattack3);


	//-------------------------------------------
	// 剣を振るアニメーション（右振り：強攻撃1）
	//-------------------------------------------
	AnimationClip heavyAttack1;
	// rarm（逆手側：バランスを取る腕）
	{
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));                   // 0F: Idle
		anim.AddKeyFrame(KeyFrame(8, VGet(-DX_PI / 6, DX_PI / 15, 0.0f)));       // 8F: 後ろ上へ軽く
		anim.AddKeyFrame(KeyFrame(18, VGet(-DX_PI / 4, DX_PI / 10, 0.0f)));       // 18F: 最大溜め（後ろに引く）
		anim.AddKeyFrame(KeyFrame(28, VGet(DX_PI / 6, -DX_PI / 12, 0.0f)));       // 28F: 振りで前に出す
		anim.AddKeyFrame(KeyFrame(40, VGet(DX_PI / 8, -DX_PI / 15, 0.0f)));       // 40F: 前傾余韻
		anim.AddKeyFrame(KeyFrame(48, VGet(0.0f, 0.0f, 0.0f)));                   // 48F: 戻し
		anim.AddKeyFrame(KeyFrame(56, VGet(0.0f, 0.0f, 0.0f)));
		anim.SetTag("rarm");
		heavyAttack1.AddAnimation(anim);
	}

	// larm（剣を持つメイン腕）
	{
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0,  VGet( 0.0f         , 0.0f, 0.0f)));       // 0F: Idle
		anim.AddKeyFrame(KeyFrame(8,  VGet( DX_PI * 0.6f, 0.0f, 0.0f)));		   // 8F: 頭上へ引き上げ開始（Y=0で真っ直ぐ垂直）
		anim.AddKeyFrame(KeyFrame(18, VGet( DX_PI * 0.9f, 0.0f, 0.0f)));        // 18F: 最大溜め（X≈-162°: ほぼ真上、少し後ろ寄りで自然）
		anim.AddKeyFrame(KeyFrame(28, VGet(-DX_PI * 0.9f, 0.0f, 0.0f), VGet(0.0f, 0.0f, 80.0f))); // 28F: 急速振り下ろし（X正フル、Z正ロールで右→左斬撃感、速度正で鋭く）
		anim.AddKeyFrame(KeyFrame(40, VGet(-DX_PI * 0.4f, 0.0f, 0.0f)));	// 40F: 振り切り（剣先下、地面近く）
		anim.AddKeyFrame(KeyFrame(48, VGet(-DX_PI / 10  , 0.0f, 0.0f)));        // 48F: 戻し途中
		anim.AddKeyFrame(KeyFrame(56, VGet(         0.0f, 0.0f, 0.0f)));                 // 56F: Idle
		anim.SetTag("larm");
		heavyAttack1.AddAnimation(anim);
	}

	// rleg（後ろ足で踏ん張る）
	{
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(8, VGet(-DX_PI / 8, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(18, VGet(-DX_PI / 5, 0.0f, 0.0f)));             // 深く後ろに
		anim.AddKeyFrame(KeyFrame(28, VGet(DX_PI / 10, 0.0f, 0.0f)));            // 前へ押し出す
		anim.AddKeyFrame(KeyFrame(40, VGet(DX_PI / 15, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(48, VGet(0.0f, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(56, VGet(0.0f, 0.0f, 0.0f)));
		anim.SetTag("rleg");
		heavyAttack1.AddAnimation(anim);
	}

	// lleg（前足で踏み込み、体重を乗せる）
	{
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0,  VGet(0.0f, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(8,  VGet(DX_PI / 10, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(18, VGet(DX_PI / 6, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(28, VGet(-DX_PI / 8, 0.0f, 0.0f)));             // 振り下ろしで深く沈む（威力感）
		anim.AddKeyFrame(KeyFrame(40, VGet(-DX_PI / 12, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(48, VGet(0.0f, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(56, VGet(0.0f, 0.0f, 0.0f)));
		anim.SetTag("lleg");
		heavyAttack1.AddAnimation(anim);
	}

	// アニメーション設定
	heavyAttack1.SetEndFrame(56.0f);
	heavyAttack1.SetLoop(false);  // 攻撃は1回だけ
	m_animator.AddAnimationClip("HeavyAttack1", heavyAttack1);


//------------------------------------------- 
// 剣を振るアニメーション（右振り：強攻撃2）
//-------------------------------------------
AnimationClip heavyAttack2;

// rarm（逆手側：バランス保持）
{
    Animation anim;
    anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));                     // 0F: Idle
    anim.AddKeyFrame(KeyFrame(8, VGet(-DX_PI / 6, DX_PI / 8, 0.0f)));          // 8F: 溜め開始
    anim.AddKeyFrame(KeyFrame(20, VGet(-DX_PI / 4, DX_PI / 4, 0.0f)));         // 20F: 最大溜め（腕を上げる）
    anim.AddKeyFrame(KeyFrame(34, VGet(-DX_PI / 12, DX_PI / 3, 0.0f)));        // 34F: 振り下ろし開始
    anim.AddKeyFrame(KeyFrame(44, VGet(-DX_PI / 16, DX_PI / 6, 0.0f)));        // 44F: 振り切り余韻
    anim.AddKeyFrame(KeyFrame(52, VGet(-DX_PI / 20, DX_PI / 12, 0.0f)));       // 52F: 戻す途中
    anim.AddKeyFrame(KeyFrame(60, VGet(0.0f, 0.0f, 0.0f)));                     // 60F: Idle
    anim.SetTag("rarm");
    heavyAttack2.AddAnimation(anim);
}

// larm（剣を持つメイン腕）
{
    Animation anim;
    anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
    anim.AddKeyFrame(KeyFrame(8, VGet(-DX_PI / 2.5f, DX_PI / 2.2f, 0.0f)));    // 8F: 頭上に引き上げ
    anim.AddKeyFrame(KeyFrame(20, VGet(-DX_PI / 1.8f, DX_PI / 2.0f, 0.0f)));   // 20F: 最大溜め
    anim.AddKeyFrame(KeyFrame(34, VGet(DX_PI / 2.2f, -DX_PI / 3.2f, 0.0f), VGet(0.0f, 0.0f, 30.0f))); // 34F: 振り下ろし
    anim.AddKeyFrame(KeyFrame(44, VGet(DX_PI / 2.5f, -DX_PI / 2.5f, 0.0f)));   // 44F: 振り切り
    anim.AddKeyFrame(KeyFrame(52, VGet(0.0f, -DX_PI / 8, 0.0f)));              // 52F: 戻し途中
    anim.AddKeyFrame(KeyFrame(60, VGet(0.0f, 0.0f, 0.0f)));
    anim.SetTag("larm");
    heavyAttack2.AddAnimation(anim);
}

// rleg（後ろ足で踏ん張る）
{
    Animation anim;
    anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
    anim.AddKeyFrame(KeyFrame(8, VGet(-DX_PI / 14, 0.0f, 0.0f)));              // 8F: 溜めで重心下げる
    anim.AddKeyFrame(KeyFrame(20, VGet(-DX_PI / 18, 0.0f, 0.0f)));
    anim.AddKeyFrame(KeyFrame(34, VGet(DX_PI / 20, 0.0f, 0.0f)));              // 振り下ろしに合わせて踏み込む
    anim.AddKeyFrame(KeyFrame(44, VGet(DX_PI / 20, 0.0f, 0.0f)));              // 余韻
    anim.AddKeyFrame(KeyFrame(52, VGet(0.0f, 0.0f, 0.0f)));
    anim.AddKeyFrame(KeyFrame(60, VGet(0.0f, 0.0f, 0.0f)));
    anim.SetTag("rleg");
    heavyAttack2.AddAnimation(anim);
}

// lleg（前足で踏み込み、体重を乗せる）
{
    Animation anim;
    anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
    anim.AddKeyFrame(KeyFrame(8, VGet(DX_PI / 10, 0.0f, 0.0f)));                // 8F: 溜めで前足に体重
    anim.AddKeyFrame(KeyFrame(20, VGet(-DX_PI / 14, 0.0f, 0.0f)));
    anim.AddKeyFrame(KeyFrame(34, VGet(-DX_PI / 10, 0.0f, 0.0f)));              // 振り下ろしで沈み込み
    anim.AddKeyFrame(KeyFrame(44, VGet(-DX_PI / 10, 0.0f, 0.0f)));              // 余韻
    anim.AddKeyFrame(KeyFrame(52, VGet(0.0f, 0.0f, 0.0f)));
    anim.AddKeyFrame(KeyFrame(60, VGet(0.0f, 0.0f, 0.0f)));
    anim.SetTag("lleg");
    heavyAttack2.AddAnimation(anim);
}

// アニメーション設定
heavyAttack2.SetEndFrame(60.0f);
heavyAttack2.SetLoop(false);  // 攻撃は1回だけ
m_animator.AddAnimationClip("HeavyAttack2", heavyAttack2);


	//-------------------------------------------
	// 剣の突撃アニメーション（突進攻撃：スキル１）
	//-------------------------------------------
	AnimationClip chatgeattack;
	{// body（腰・体の前傾）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(12, VGet(-DX_PI / 18, 0.0f, 0.0f))); // 前傾開始
		anim.AddKeyFrame(KeyFrame(24, VGet(-DX_PI / 6, 0.0f, 0.0f)));  // 最大前傾
		anim.AddKeyFrame(KeyFrame(36, VGet(-DX_PI / 6, 0.0f, 0.0f)));  // 突進中
		anim.AddKeyFrame(KeyFrame(48, VGet(-DX_PI / 18, 0.0f, 0.0f))); // 戻す
		anim.AddKeyFrame(KeyFrame(60, VGet(0.0f, 0.0f, 0.0f)));         // 元に戻る
		anim.SetTag("body");
		chatgeattack.AddAnimation(anim);
	} 
	{// rarm（左腕：バランス）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0, 0, 0)));                       // 0F：自然
		anim.AddKeyFrame(KeyFrame(6, VGet(-DX_PI / 4, -DX_PI / 20, DX_PI / 20))); // 溜め
		anim.AddKeyFrame(KeyFrame(10, VGet(-DX_PI / 2, -DX_PI / 9, DX_PI / 18))); // 突き瞬間
		anim.AddKeyFrame(KeyFrame(20, VGet(-DX_PI / 2, -DX_PI / 9, DX_PI / 18))); // 突進中
		anim.AddKeyFrame(KeyFrame(25, VGet(0, 0, 0)));                        // 戻す
		anim.AddKeyFrame(KeyFrame(30, VGet(0.0f, 0.0f, 0.0f)));                // 30F：Idleに復帰

		anim.SetTag("rarm");
		chatgeattack.AddAnimation(anim);
	}
	{// larm（右腕：剣攻撃）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(DX_PI / 20, 0.0f, -DX_PI / 18)));  // 構え
		anim.AddKeyFrame(KeyFrame(6, VGet(DX_PI / 3, -DX_PI / 12, -DX_PI / 3))); // 溜め
		anim.AddKeyFrame(KeyFrame(10, VGet(DX_PI / 2.3f, -DX_PI / 7, -DX_PI / 1.9f))); // 最大タメ
		anim.AddKeyFrame(KeyFrame(14, VGet(0.0f, 0.0f, -DX_PI * 0.47f)));  // 突き
		anim.AddKeyFrame(KeyFrame(20, VGet(-DX_PI / 30, DX_PI / 100, -DX_PI * 0.35f))); // 前方振り
		anim.AddKeyFrame(KeyFrame(23, VGet(DX_PI / 30, DX_PI / 200, -DX_PI / 20))); // 突進完了
		anim.AddKeyFrame(KeyFrame(25, VGet(DX_PI / 20, 0.0f, -DX_PI / 18))); // 戻す
		anim.AddKeyFrame(KeyFrame(30, VGet(0.0f, 0.0f, 0.0f)));                // 30F：Idleに復帰

		anim.SetTag("larm");
		chatgeattack.AddAnimation(anim);
	}
	{// rleg（右足：踏み込み）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0, 0, 0)));
		anim.AddKeyFrame(KeyFrame(6, VGet(DX_PI / 5, 0, 0))); // 準備
		anim.AddKeyFrame(KeyFrame(10, VGet(DX_PI / 2, 0, 0))); // 踏み込み
		anim.AddKeyFrame(KeyFrame(20, VGet(DX_PI / 3, 0, 0))); // 突進中
		anim.AddKeyFrame(KeyFrame(25, VGet(0, 0, 0))); // 戻す
		anim.AddKeyFrame(KeyFrame(30, VGet(0.0f, 0.0f, 0.0f)));                // 30F：Idleに復帰

		anim.SetTag("rleg");
		chatgeattack.AddAnimation(anim);
	}
	{// lleg（左足：後ろでバランス）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0, 0, 0)));
		anim.AddKeyFrame(KeyFrame(6, VGet(-DX_PI / 7, 0, 0)));
		anim.AddKeyFrame(KeyFrame(10, VGet(-DX_PI / 4, 0, 0)));
		anim.AddKeyFrame(KeyFrame(20, VGet(-DX_PI / 6, 0, 0)));
		anim.AddKeyFrame(KeyFrame(25, VGet(0, 0, 0)));
		anim.AddKeyFrame(KeyFrame(30, VGet(0.0f, 0.0f, 0.0f)));                // 30F：Idleに復帰


		anim.SetTag("lleg");
		chatgeattack.AddAnimation(anim);
	}

	// アニメーション設定
	chatgeattack.SetEndFrame(30.0f);
	chatgeattack.SetLoop(false);
	m_animator.AddAnimationClip("ChatgeAttack", chatgeattack);


	//-------------------------------------------
	// 剣の広範囲攻撃のアニメーション（ 広範囲攻撃：スキル２）
	//-------------------------------------------
	AnimationClip wideattack;
	{// rarm（左腕：バランス）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(-DX_PI / 20, 0.0f, DX_PI / 18)));
		anim.AddKeyFrame(KeyFrame(16, VGet(-DX_PI / 10, DX_PI / 40, DX_PI / 20)));   // 16F：後ろに引く
		anim.AddKeyFrame(KeyFrame(32, VGet(-DX_PI / 15, DX_PI / 60, DX_PI / 25)));   // 32F：叩きつけ時にバランス保持
		anim.AddKeyFrame(KeyFrame(48, VGet(-DX_PI / 20, DX_PI / 80, DX_PI / 18)));   // 48F：腕を回収
		anim.AddKeyFrame(KeyFrame(60, VGet(-DX_PI / 20, 0.0f, DX_PI / 18)));         // 60F：構えに戻る

		anim.SetTag("rarm");
		wideattack.AddAnimation(anim);
	}
	{// larm（右腕：剣攻撃）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(DX_PI / 20, 0.0f, -DX_PI / 18)));         // 0F：構え
		anim.AddKeyFrame(KeyFrame(8, VGet(DX_PI / 3, -DX_PI / 15, -DX_PI / 3)));     // 8F：後ろに引き、溜め
		anim.AddKeyFrame(KeyFrame(16, VGet(DX_PI / 2, -DX_PI / 6, -DX_PI / 2)));     // 16F：振りかぶり最大
		anim.AddKeyFrame(KeyFrame(24, VGet(DX_PI / 6, -DX_PI / 12, -DX_PI * 0.55f)));// 24F：振り下ろし開始
		anim.AddKeyFrame(KeyFrame(32, VGet(0.0f, 0.0f, -DX_PI * 0.6f)));            // 32F：叩きつけ（衝撃判定発動）
		anim.AddKeyFrame(KeyFrame(40, VGet(-DX_PI / 10, DX_PI / 30, -DX_PI * 0.55f)));// 40F：勢いを前方に流す
		anim.AddKeyFrame(KeyFrame(48, VGet(DX_PI / 15, DX_PI / 50, -DX_PI / 10)));   // 48F：腕を回収
		anim.AddKeyFrame(KeyFrame(60, VGet(DX_PI / 20, 0.0f, -DX_PI / 18)));
		
		anim.SetTag("larm");
		wideattack.AddAnimation(anim);
	}
	{// rleg（右足：踏み込み）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(16, VGet(-DX_PI / 8, 0.0f, 0.0f)));   // 踏み込み開始
		anim.AddKeyFrame(KeyFrame(32, VGet(-DX_PI / 6, 0.0f, 0.0f)));   // 衝撃時膝軽く曲げる
		anim.AddKeyFrame(KeyFrame(48, VGet(-DX_PI / 10, 0.0f, 0.0f)));  // 回収
		anim.AddKeyFrame(KeyFrame(60, VGet(0.0f, 0.0f, 0.0f)));         // 構えに戻る
		
		anim.SetTag("lleg");
		wideattack.AddAnimation(anim);
	}
	{// lleg（左足：後ろでバランス）
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		anim.AddKeyFrame(KeyFrame(16, VGet(DX_PI / 10, 0.0f, 0.0f)));   // バランス保持
		anim.AddKeyFrame(KeyFrame(32, VGet(DX_PI / 15, 0.0f, 0.0f)));   // 叩きつけ時に支える
		anim.AddKeyFrame(KeyFrame(48, VGet(DX_PI / 12, 0.0f, 0.0f)));   // 回収
		anim.AddKeyFrame(KeyFrame(60, VGet(0.0f, 0.0f, 0.0f)));         // 構えに戻る
		
		anim.SetTag("lleg");
		wideattack.AddAnimation(anim);
	}

	// アニメーション設定
	wideattack.SetEndFrame(60.0f);
	wideattack.SetLoop(false);
	m_animator.AddAnimationClip("WideAttack", wideattack);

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


	///--- 待機アニメーション ---///
	AnimationClip idle;
	{// rarm
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		anim.SetTag("rarm");
		idle.AddAnimation(anim);
	}
	{// larm
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		anim.SetTag("larm");
		idle.AddAnimation(anim);
	}
	{// rleg
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		anim.SetTag("rleg");
		idle.AddAnimation(anim);
	}
	{//lleg
		Animation anim;
		anim.AddKeyFrame(KeyFrame(0, VGet(0.0f, 0.0f, 0.0f)));
		anim.SetTag("lleg");
		idle.AddAnimation(anim);
	}
	idle.SetEndFrame(0.0f);
	idle.IsLoop();


	// モデルとAnimatorを紐付け 
	m_animator.SetModel(&PSwordsman);

	// 初期状態はIdleに
	m_animator.SetAnimation("Idle");
	m_animator.AddAnimationClip("Idle", idle);
}


// 解放処理
void Player::Uninit()
{
	SAFE_DELETE(m_fsm);
}

//------------------------------------------------------------------------------------------------------------
// 状態管理のセット
//------------------------------------------------------------------------------------------------------------
void Player::SetFSM(FSM* fsm)
{
	assert(fsm);

	m_fsm = fsm;
}

