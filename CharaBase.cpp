// CharaBaseは共通処理をまとめてはいるが、絶対には呼ばれない。
// 呼ばれる条件は派生クラス側でUpdate()などを書いていない場合
#include "CharaBase.h"
#include "game_filed.h"   // ← ★ Field の完全定義
#include <cassert>
#include <iostream>

// コンストラクタ
CharaBase::CharaBase()
{
	// State変数
	m_state = 0;
	
	// 接地変数
	m_velocityY = 0.0f;     // Y方向速度
	m_gravity  = 0.0f;		// 重力加速度
	m_groundMargin = 2.0f;
	m_isGround = false;   // ★最初は空中扱い
	m_hitWall = false;
	

	//　HP変数
	m_currenthp       = 100;
	m_maxHp           = 100;
	m_isDead          = false;

	// 無敵
	m_isInvincible    = false;
	m_invincibleTimer = 0;

	//SP(スキルポイント)変数
	m_currentsp = 100;
	m_maxSp     = 100;
	m_spRegen   = 0.4f;
	m_isUseSP   = false;
	m_spRegenInterval = 60;
	m_spRegenCounter  = 0;

	// ノックバック変数
	m_isKnockback = false;
	m_knockDir    = VGet(0.0f, 0.0f, 0.0f);
	m_knockPower  = 0.0f;
	m_knockTimer  = 0.0f;


	// 点滅変数
	m_isBlink    = false;
	m_blinkCount = 0;

	// フェードアウト変数
	m_isFading  = false;
	m_alpha     = 255.0f;
	m_fadeSpeed = 5.0f; // フェード速度（値を大きくすると早く消える）

	
	m_coolDownTime = 0;
}

// 共通初期化
void CharaBase::Init()
{
  
}

// 共通終了処理
void CharaBase::Uninit()
{
   
}

// 重力など共通更新処理
int CharaBase::Update()
{
	UpdateKnockback();
	UpdateBlink();
	/*UpdateInvincible();
	UpdateFadeOut();*/

	return 0;
}

// 共通描画
void CharaBase::Draw()
{
}

//-------------------------------------------------------------------------------------------------
// フィールドをセット（地面判定用）
//-------------------------------------------------------------------------------------------------
void CharaBase::SetField(Field* field)
{
	m_field = field;
}

void CharaBase::UpdateMove()
{

}

// 重力処理
void CharaBase::ApplyGravity()
{
	const float GRAVITY = 0.98f;
	const float MAX_FALL_SPEED = -30.0f;

	// 上昇中は重力だけを適用（接地を無視）
	if (m_velocityY > 0.0f)
	{
		m_velocityY -= GRAVITY;
		return;
	}

	// 接地中（落下後のみ）
	if (m_isGround)
	{
		if (m_velocityY < 0.0f)
		{
			m_velocityY = 0.0f;
		}
		return;
	}

	// 落下中
	m_velocityY -= GRAVITY;

	if (m_velocityY < MAX_FALL_SPEED)
	{
		m_velocityY = MAX_FALL_SPEED;
	}
}

void CharaBase::CheckGround()
{
	// 何もしない
}


void CharaBase::CheckWall()
{
	// 何もしない
}

// 壁判定
void CharaBase::MoveWithFieldCollision(float footY, float waistY, float bodyY, float headY)
{
	// フィールド未設定なら処理しない
	if (!m_field)
	{
		return;
	}

	// 現在位置を取得
	VECTOR pos = GetPos();

	// 現在の移動方向・速度（PlayerStateで設定済み）
	VECTOR moveDir = GetDir();
	float  moveSpeed = GetSpeed();

	// 水平方向のみの移動ベクトルを作る
	VECTOR horizontalDir = VGet(moveDir.x, 0.0f, moveDir.z);

	// もし、移動方向が無効なら終了
	if (VSize(horizontalDir) <= 0.01f)
	{
		m_hitWall = false;
		return;
	}
	horizontalDir = VNorm(horizontalDir);	// 移動方向を正規化

	const float PLAYER_RADIUS = 50.0f;
	const float SKIN = 10.0f;              // ← 密着判定用
	const float CHECK_DIST = 50.0f;

	// 最低距離を保証
	float checkDist = max(moveSpeed * 0.2, CHECK_DIST);

	// 左右方向ベクトル
	VECTOR right = VNorm(VGet(-horizontalDir.z, 0.0f, horizontalDir.x));
	VECTOR left  = VScale(right, -1.0f);

	// 前方オフセット
	VECTOR front  = VScale(horizontalDir, PLAYER_RADIUS - SKIN);
	VECTOR side = VScale(right, PLAYER_RADIUS * 0.5f);

	// 任意位置・方向で壁チェック
	auto CheckAt = [&](const VECTOR& offset, float y, const VECTOR& dir)
		{
			VECTOR start = VGet(pos.x + offset.x, y, pos.z + offset.z);
			return m_field->CheckWallCollision(start, dir, checkDist);
		};


	bool hit =
		// 前方
		CheckAt(front, footY, horizontalDir) ||
		CheckAt(front, waistY, horizontalDir) ||
		CheckAt(front, bodyY, horizontalDir) ||
		CheckAt(front, headY, horizontalDir) ||

		// 左前
		CheckAt(VAdd(front, side), footY, horizontalDir) ||
		CheckAt(VAdd(front, side), waistY, horizontalDir) ||
		CheckAt(VAdd(front, side), bodyY, horizontalDir) ||
		CheckAt(VAdd(front, side), headY, horizontalDir) ||

		// 右前
		CheckAt(VSub(front, side), footY, horizontalDir) ||
		CheckAt(VSub(front, side), waistY, horizontalDir) ||
		CheckAt(VSub(front, side), bodyY, horizontalDir) ||
		CheckAt(VSub(front, side), headY, horizontalDir) ||

		// 追加：左右方向（壁沿い対策）
		CheckAt(VGet(0, 0, 0), footY, right) ||
		CheckAt(VGet(0, 0, 0), waistY, right) ||
		CheckAt(VGet(0, 0, 0), bodyY, right) ||
		CheckAt(VGet(0, 0, 0), headY, right) ||

		CheckAt(VGet(0, 0, 0), footY, left) ||
		CheckAt(VGet(0, 0, 0), waistY, left) ||
		CheckAt(VGet(0, 0, 0), bodyY, left) ||
		CheckAt(VGet(0, 0, 0), headY, left);

	// 壁ヒットフラグ
	m_hitWall = hit;
}

// フィールドの地面・坂判定
void CharaBase::CheckGroundByFootY(float footY)
{
	// Field未設定/上昇中なら
	if (!m_field || m_velocityY > 0.0f)
	{
		m_isGround = false;
		return;
	}

	VECTOR pos = GetPos();

	// 地面レイ取得（真下のみ）
	GroundHitInfo hit;

	// まず地形(Field)の地面判定
	bool foundGround = m_field->GetGroundHit(pos.x, pos.z, pos.y, hit);

	// もし、地面がなかったらm_isGroundをfalse（重力判定on）
	if (!foundGround)
	{
		m_isGround = false;
		return;
	}

	///--- 法線による最低限の地面（坂も）判定 ---///(*ココを後で直す！！！！)
	const float GROUND_NORMAL_Y = 1.0f;
	if (hit.normal.y < GROUND_NORMAL_Y && m_velocityY > 0.0f)
	{	
		if (m_velocityY == 0.0f)
		{
			m_isGround = true;
		}
	
		return;
	}

	///--- 坂を登れるかどうか判定 ---///
	const float MAX_SLOPE_ANGLE = 45.0f;

	// 現在の移動方向（XZのみ）
	VECTOR dir = GetDir();
	VECTOR horizontalDir = VGet(dir.x, 0.0f, dir.z);

	if (VSize(horizontalDir) > 0.001f)
	{
		horizontalDir = VNorm(horizontalDir);

		// Field の坂判定
		bool canMoveField = m_field->CheckMoveUpSlope(pos, horizontalDir, MAX_SLOPE_ANGLE);
	}

	///--- 地面としての処理 ---///
	const float margin = Clamp(m_groundMargin, 1.0f, 5.0f);

	// 足元と地面の差
	float targetY = hit.pos.y + margin;
	float deltaY = targetY - footY;

	// 地面として吸着する条件
	const float MAX_FALL_ALLOW = -2.0f; // これ以上下なら空中
	const float LERP_FACTOR = 0.25f;

	// 下に落ちている or わずかに浮いている場合のみ吸着
	if (m_velocityY <= 0.0f && deltaY >= MAX_FALL_ALLOW)
	{

		pos.y += deltaY * LERP_FACTOR;
		SetPos(pos);

		m_isGround = true;
		m_velocityY = 0.0f;
	}
	else
	{
		m_isGround = false;
	}
}

//---------------------------------------------------------------------------------------------------------------------------
// 無敵処理（共通）
//---------------------------------------------------------------------------------------------------------------------------

// 無敵時間の開始
void CharaBase::SetInvincible(int invincibleTimer)
{
	m_isInvincible = true;
	m_invincibleTimer = invincibleTimer;
}


// 無敵時間の管理
void CharaBase::UpdateInvincible()
{
	if (m_isInvincible)
	{
		--m_invincibleTimer;

		if (m_invincibleTimer <= 0)	
		{
			ResetInvincible();
		}
	}
}

// 無敵時間のリセット
void CharaBase::ResetInvincible()
{
	m_invincibleTimer = 0;

	m_isInvincible = false;

}


//---------------------------------------------------------------------------------------------------------------------------
// ダメージ関係の処理（共通）
//---------------------------------------------------------------------------------------------------------------------------

// 被ダメージ処理
void CharaBase::TakeDamage(int damage, int invincibleTimer, const VECTOR& hitDir)
{
	// すでに死亡している or 無敵中なら何もしない
	if (m_isDead || m_isInvincible)
	{
		return;
	}

	// 攻撃を受けたらdamage分m_currenthpを減らす
	m_currenthp -= damage;

	// 派生側で指定された場合のみ無敵化
	if (invincibleTimer > 0)
	{
		SetInvincible(invincibleTimer);
	}

	// HPが0以下になったら死亡処理
    if (m_currenthp <= 0)
    {
		m_currenthp = 0;
		isDead();
    }
}


// 死亡処理
void CharaBase::isDead()
{
	if (m_isDead)
	{
		return;
	}

	m_isDead = true;

}

//---------------------------------------------------------------------------------------------------------------------------
// SP関係の関係の処理（共通）
//---------------------------------------------------------------------------------------------------------------------------

// SPの可否を返す
bool CharaBase::CanUseSP(int SPCost) const
{
	return m_currentsp >= SPCost;
}


// SPを使った時の処理
bool CharaBase::UseSP(int SPCost)
{
	
	// スキルのコストが現在のSPより多かったら
	if (m_currentsp < SPCost)
	{
		return false;  // SP不足
	}

	// 消費
	m_currentsp -= SPCost;

	// 0未満にならないように補正
	if (m_currentsp <= 0)
	{
		m_currentsp = 0;
	}

	// SPを使った瞬間用フラグをtrueに
	m_isUseSP = true;

	return true;
}

// SP自然回復
void CharaBase::UpdateSP()
{
	// SPが最大なら回復しない
	if (m_currentsp == m_maxSp)
	{
		return;
	}


	// 特定の状態で回復しない処理中		if (m_state == )
	// クールタイム設定
	
	// 回復カウンターを進める
	m_spRegenCounter++;

	// インターバルに達したら回復
	if (m_spRegenCounter >= m_spRegenInterval)
	{
		// 自然回復
		m_currentsp++;

		// SPがmaxSPより大きくならない
		if (m_currentsp > m_maxSp)
		{
			m_currentsp = m_maxSp;
		}

		m_spRegenCounter = 0;      // カウンターリセット
	}
}


// 攻撃したときSPを増やす
void CharaBase::AddSPByAttack(int AttackRecovery)
{
	m_currentsp += AttackRecovery;

	// SPがmaxSPより大きくならない
	if (m_currentsp > m_maxSp)
	{
		m_currentsp = m_maxSp;
	}
}

// 被弾したときSPを増やす
void CharaBase::AddSPOnDamaged(int HitRecovery)
{
	m_currentsp += HitRecovery;

	if (m_currentsp > m_maxSp)
	{
		m_currentsp = m_maxSp;
	}
}

//---------------------------------------------------------------------------------------------------------------------------
//ノックバック処理（共通）
//---------------------------------------------------------------------------------------------------------------------------

// ノックバックを開始する（Knockbackdir: 方向、Knockbackpow: 力、 Knockbackframe: 持続時間）
void CharaBase::StartKnockback(const VECTOR& hitDir, float hitpow, int hitframe)
{
	m_knockDir    = VNorm(hitDir);   // 正規化して方向ベクトルとして保持
	m_knockPower  = hitpow;		     // ノックバックの強さ
	m_knockTimer  = hitframe;		 //　残りのフレーム
	m_isKnockback = true;
}

// ノックバック更新処理
void CharaBase::UpdateKnockback()
{
	// もしノックバックしていなかったら処理しない
	if (!m_isKnockback)
	{
		return;
	}

	// ノックバック移動
	VECTOR pos = GetPos();
	pos.x += m_knockDir.x * m_knockPower * 0.9f;
	pos.z += m_knockDir.z * m_knockPower * 0.9f;
	SetPos(pos);

	// 徐々に減速させる（慣性っぽく）
	m_knockPower *= 0.85f;

	// タイマー減少
	m_knockTimer--;
	if (m_knockTimer <= 0 || m_knockPower < 0.1f)
	{
		m_isKnockback = false;
		m_knockPower = 0.0f;
	}
}

//--------------------------------------------------------------------------------------------------------------------------
// クールダウン処理
//--------------------------------------------------------------------------------------------------------------------------

// クールダウンタイマーセット
void CharaBase::SetCoolDownTimer(float CoolTime)
{
	m_coolDownTime = CoolTime;
}

// クールダウン更新
void  CharaBase::UpdateCoolDown()
{
	// 設定されたクールダウンの時間が0より多かったら
	if (m_coolDownTime > 0)
	{
		m_coolDownTime--;
	}
}

// クールダウンリセット
void CharaBase::ResetCoolDown()
{
	m_coolDownTime = 0;
}




// クールダウン終了判定
bool CharaBase::EndCoolDown()
{
	if (m_coolDownTime <= 0)
	{
		m_coolDownTime = 0;

		return true;
	}

	return false;
}


//------------------------------------------------------------------------------------------------------------
// ブリンク処理（共通）
//------------------------------------------------------------------------------------------------------------

// 点滅開始関数
void CharaBase::StartBlink(float Set_BlinkFrame)
{
	m_isBlink = true;
	m_blinkCount = Set_BlinkFrame; // 点滅の持続時間（フレーム）

}


//  点滅制御
void CharaBase::UpdateBlink()
{
	if (m_isBlink)
	{
		m_blinkCount--;
		if (m_blinkCount <= 0)
		{
			m_isBlink = false;
		}

	}

	// 死亡していたらここで早期リターン
	if (m_isDead)
	{
		return;
	}
}


//------------------------------------------------------------------------------------------------------------
// フェードアウト処理（共通）
//------------------------------------------------------------------------------------------------------------

// フェードアウト開始
void CharaBase::StartFadeOut()
{
	if (m_isFading)
	{
		return; // 二重開始防止
	}

	m_isFading = true;
	m_alpha = 255.0f;       // フル表示からスタート
}

// フェードアウト進行
void CharaBase::UpdateFadeOut()
{
	if (!m_isFading)
	{
		return;
	}

	m_alpha -= m_fadeSpeed;

	EndFadeOut();
}

// フェードアウトsyuuryou
void CharaBase::EndFadeOut()
{
	if (m_alpha <= 0)
	{
		m_alpha = 0;
		m_isFading = false;
		m_isActive = false;	// 実際に削除（例：存在フラグOFF）
	}
}



//---------------------------------------------------------------------------------------------------------------------------
// ３Dモデルの処理（共通）
//---------------------------------------------------------------------------------------------------------------------------

// 共通の人型各部位の3Dボックスを（テクスチャUVも設定）
void CharaBase::CreateModel(const std::string& modelTexture)
{
	//root（見えない基準用）
	DxlibBox root;
	root.Create(1.0f, 1.0f, 1.0f); // サイズは小さく目立たないように
	root.SetPos(VGet(0.0f, 0.0f, 0.0f));
	PSwordsman.AddModel("root", root);

	//体
	DxlibBox body;
	body.Create(100.0f, 150.0f, 50.0f);
	body.SetUVFront(0.3125f, 0.3125f, 0.125, 0.1875f);
	body.SetUVBack(0.4375, 0.3125f, 0.125, 0.1875f);
	body.SetUVUp(0.3125f, 0.25, 0.125, 0.1875f);
	body.SetUVBottom(0.4375, 0.25f, 0.125, 0.0625f);
	body.SetUVRight(0.5625f, 0.3125f, 0.0625f, 0.1875f);
	body.SetUVLeft(0.25, 0.3125, 0.0625, 0.1875f);
	body.SetTexture(modelTexture);
	body.SetPos(VGet(0.0f, 0.0f, 0.0f));
	PSwordsman.AddModel("body", body,"root");



	//頭の初期化
	DxlibBox head;
	head.Create(100.0f, 100.0f, 100.0f);
	head.SetPos(0.0f, 125.0f, 0.0f);
	head.SetTexture(modelTexture);
	PSwordsman.AddModel("head", head, "body");


	// 右腕
	DxlibBox rarm;
	rarm.Create(50.0f, 150.0f, 50.0f);
	rarm.SetUVFront(0.6875f, 0.3125f, 0.0625f, 0.1875f);
	rarm.SetUVBack(0.8125f, 0.3125f, 0.0625f, 0.1875f);
	rarm.SetUVUp(0.6875f, 0.25f, 0.0625f, 0.0625f);
	rarm.SetUVBottom(0.75f, 0.25f, 0.0625f, 0.0625f);
	rarm.SetUVRight(0.625f, 0.3125f, 0.0625f, 0.1875f);
	rarm.SetUVLeft(0.75f, 0.3125f, 0.0625f, 0.1875f);
	rarm.SetPos(75.0f, 60.0f, 0.0f);
	rarm.SetOffset(0.0f, -60.0f, 0.0f);
	rarm.SetTexture(modelTexture);

	PSwordsman.AddModel("rarm", rarm, "body");



	// 左腕
	DxlibBox larm;
	larm.Create(50.0f, 150.0f, 50.0f);
	larm.SetUVFront(0.6875f, 0.3125f, 0.0625f, 0.1875f);
	larm.SetUVBack(0.8125, 0.3125f, 0.0625f, 0.1875f);
	larm.SetUVUp(0.6875f, 0.25, 0.0625f, 0.0625f);
	larm.SetUVBottom(0.75f, 0.25f, 0.0625f, 0.0625f);
	larm.SetUVRight(0.75f, 0.3125f, 0.0625f, 0.1875f);
	larm.SetUVLeft(0.625f, 0.3125f, 0.0625f, 0.1875f);
	larm.SetPos(-75.0f, 60.0, 0.0f);
	larm.SetOffset(0.0f, -60.0f, 0.0f);
	larm.SetTexture(modelTexture);
	PSwordsman.AddModel("larm", larm, "body");


	// 右足
	DxlibBox rleg;
	rleg.Create(50.0f, 150.0f, 50.0f);
	rleg.SetUVFront(0.0625f, 0.3125f, 0.0625f, 0.1875f);
	rleg.SetUVBack(0.1875f, 0.3125f, 0.0625f, 0.1875f);
	rleg.SetUVUp(0.0625f, 0.25f, 0.0625f, 0.0625f);
	rleg.SetUVBottom(0.125f, 0.25f, 0.0625f, 0.0625f);
	rleg.SetUVRight(0.125f, 0.3125f, 0.0625f, 0.1875f);
	rleg.SetUVLeft(0.0f, 0.3125f, 0.0625f, 0.1875f);
	rleg.SetPos(25.0f, -75.0f, 0.0f);
	rleg.SetOffset(0.0f, -75.0f, 0.0f);
	rleg.SetTexture(modelTexture);
	PSwordsman.AddModel("rleg", rleg, "body");

	//左足
	DxlibBox lleg;
	lleg.Create(50.0f, 150.0f, 50.0f);
	lleg.SetUVFront(0.0625f, 0.3125f, 0.0625f, 0.1875f);
	lleg.SetUVBack(0.1875f, 0.3125f, 0.0625f, 0.1875f);
	lleg.SetUVUp(0.0625f, 0.25f, 0.0625f, 0.0625f);
	lleg.SetUVBottom(0.125f, 0.25f, 0.0625f, 0.0625f);
	lleg.SetUVRight(0.125f, 0.3125f, 0.0625f, 0.1875f);
	lleg.SetUVLeft(0.0f, 0.3125f, 0.0625f, 0.1875f);
	lleg.SetPos(-25.0f, -75.0f, 0.0f);
	lleg.SetOffset(0.0f, -75.0f, 0.0f);
	lleg.SetTexture(modelTexture);
	PSwordsman.AddModel("lleg", lleg, "body");
}


float CharaBase::Lerp(float a, float b, float t)
{
	return a + (b - a) * t;
}

//---------------------------------------------------------------------------------------------------------------------------
// Clamp関数(値の範囲を制限)
//---------------------------------------------------------------------------------------------------------------------------
float CharaBase::Clamp(float value, float minVal, float maxVal)
{
	if (value < minVal)
	{
		return minVal;
	}

	if (value > maxVal)
	{
		return maxVal;
	}

	return value;
}
