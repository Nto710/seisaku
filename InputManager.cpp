#include "InputManager.h"
#include <cmath>

//------------------------------
// 静的メンバ変数の定義
//------------------------------

//  static メンバ変数の定義（必須）
bool InputManager::s_ignoreMove = false;
bool InputManager::s_moveEnable = true;

// キーボードの現在・前フレーム状態
bool InputManager::nowKey[256] = { 0 };
bool InputManager::prevKey[256] = { 0 };


// パッド（XInput）
XINPUT_STATE InputManager::padNow = {};
XINPUT_STATE InputManager::padPrev = {};

//----------------------------------------------------------------------------------------------------
//  毎フレーム呼び出して状態を更新(キーボード & パッド両方更新)
//----------------------------------------------------------------------------------------------------------
void InputManager::Update()
{
    // 毎フレーム最初に解除
    s_ignoreMove = false;

    // キーボード
    for (int i = 0; i < 256; i++)
    {
        prevKey[i] = nowKey[i];
        nowKey[i] = CheckHitKey(i);
    }

    // パッド（XInput）
    padPrev = padNow;
    GetJoypadXInputState(DX_INPUT_PAD1, &padNow);
}

//---------------------------------------------------- 
// キーボード 
//----------------------------------------------------

// 押した瞬間だけ true
bool InputManager::CheckHitKeyDown(int key)
{
    return (nowKey[key] && !prevKey[key]);
}

// 離した瞬間だけ true
bool InputManager::CheckHitKeyUp(int key)
{
    return (!nowKey[key] && prevKey[key]);
}

// 押している間 true
bool InputManager::CheckHitKeyPress(int key)
{
    return nowKey[key];
}


// ------------------------------------------------------------
// ゲームパッド
// ------------------------------------------------------------

// 押した瞬間
bool InputManager::DownPad(int padButton)
{
    return padNow.Buttons[padButton] && !padPrev.Buttons[padButton];
}
// 押し続け
bool InputManager::PressPad(int padButton)
{
    return padNow.Buttons[padButton];
}

// 離した瞬間
bool InputManager::UpPad(int padButton)
{
    return !padNow.Buttons[padButton] && padPrev.Buttons[padButton];
}


// スティック共通処理
static float NormalizeStick(short v)
{
    const float deadZone = 0.2f;
    float f = v / 32767.0f;
    return (fabs(f) < deadZone) ? 0.0f : f;
}


// ------------------------------------------------------------
// アナログスティック取得
// ------------------------------------------------------------
float InputManager::GetLStickX()
{
    return NormalizeStick(padNow.ThumbLX);
}

float InputManager::GetLStickY()
{
    return NormalizeStick(padNow.ThumbLY);
}

float InputManager::GetRStickX()
{
    return NormalizeStick(padNow.ThumbRX);
}

float InputManager::GetRStickY()
{
    return NormalizeStick(padNow.ThumbRY);
}


//------------------------------------------------------------
// トリガー
//------------------------------------------------------------
bool InputManager::IsLTriggerPress()
{
    return padNow.LeftTrigger > 30;
}

bool InputManager::IsLTriggerDown()
{
    const int threshold = 30;

    return (padNow.LeftTrigger > threshold) && (padPrev.LeftTrigger <= threshold);
}

bool InputManager::IsRTriggerPress()
{
    return padNow.RightTrigger > 30;
}

bool InputManager::IsRTriggerDown()
{
    const int threshold = 30;

    return (padNow.RightTrigger > threshold) && (padPrev.RightTrigger <= threshold);
}

//------------------------------------------------------------
// 移動入力（WASD + LStick）
//------------------------------------------------------------
void InputManager::SetMoveEnable(bool enable)
{
    s_moveEnable = enable;
}

VECTOR InputManager::GetMoveDir() 
{
    if (!s_moveEnable)
    {
        return VGet(0, 0, 0);
    }

    VECTOR dir = VGet(0.0f, 0.0f, 0.0f);

    // --- キーボード --- 
    if (CheckHitKeyPress(KEY_INPUT_A)) 
    { 
        dir.x -= 1.0f;
    }

    if (CheckHitKeyPress(KEY_INPUT_D)) 
    { 
        dir.x += 1.0f;
    } 
    if (CheckHitKeyPress(KEY_INPUT_W))
    { 
        dir.z += 1.0f; 
    } 
    if (CheckHitKeyPress(KEY_INPUT_S))
    { 
        dir.z -= 1.0f;
    }

    // --- LStick（アナログ）---
    dir.x += GetLStickX();
    dir.z += GetLStickY(); // 前がマイナスなので反転

    if (VSize(dir) > 0.001f)
    {
        return VNorm(dir);
    }

    return VGet(0, 0, 0);
}

bool InputManager::IsMove() 
{ 
    return VSize(GetMoveDir()) > 0.001f;
}

void InputManager::ClearMoveInput()
{
    s_ignoreMove = true;
}


//------------------------------------------------------------
// ダッシュ入力（LShift / L1）
//------------------------------------------------------------
bool InputManager::IsDashPress()
{ 
    return CheckHitKeyPress(KEY_INPUT_LSHIFT) || PressPad(XINPUT_BUTTON_LEFT_SHOULDER);
}

//------------------------------------------------------------
// ジャンプ（Space / B）
//------------------------------------------------------------
bool InputManager::IsJumpPress()
{
    return CheckHitKeyDown(KEY_INPUT_SPACE) || DownPad(XINPUT_BUTTON_A);
}


//-----------------------------------------------------------
// 回避（U / A）
//------------------------------------------------------------
bool InputManager::IsAvoidDown()
{
    return CheckHitKeyDown(KEY_INPUT_U) || DownPad(XINPUT_BUTTON_B);
}

VECTOR InputManager::GetAvoidDir() 
{ 
    // 回避方向は移動入力をそのまま流用 
    return GetMoveDir(); 
}

//------------------------------------------------------------
// 攻撃
//------------------------------------------------------------
bool InputManager::IsRightAttackDown() 
{ 
    // スキル修飾中は通常攻撃を出さない
    if (IsSkillModifierPress())
    {
        return false;
    }

    // Yキー / パッド Y 
    return CheckHitKeyDown(KEY_INPUT_X) || DownPad(XINPUT_BUTTON_X);
} 

bool InputManager::IsHeavyAttackDown()
{
    // スキル修飾中は通常攻撃を出さない
    if (IsSkillModifierPress())
    {
        return false;
    }

    // Xキー / パッド X 
    return CheckHitKeyDown(KEY_INPUT_Z) || DownPad(XINPUT_BUTTON_Y);
}

//------------------------------------------------------------ 
//ガード (G / R2）
//------------------------------------------------------------
bool InputManager::IsGuardPress()
{ 
    return CheckHitKeyPress(KEY_INPUT_G) || IsRTriggerPress();; //RRかは確認しないとわからない 
}

//------------------------------------------------------------ 
// ロックオン （R / L2）
//------------------------------------------------------------ 

bool InputManager::IsLockOnDown()
{
    // Rキー / L2 
    return CheckHitKeyDown(KEY_INPUT_R) || IsLTriggerDown(); //LLかは確認しないとわからない 
}

bool InputManager::GetLockOnChangeDown()
{
    // キーボード
    if (CheckHitKeyDown(KEY_INPUT_Q))
    {
        return -1;
    }
    if (CheckHitKeyDown(KEY_INPUT_E))
    {
        return 1;
    }

    // 十字キー
    if (DownPad(XINPUT_BUTTON_DPAD_LEFT))
    {
        return -1;
    }
    if (DownPad(XINPUT_BUTTON_DPAD_RIGHT))
    {
        return 1;
    }

    // RStick（左右）
    const float DEAD_ZONE = 0.6f;

    float rx = GetRStickX();

    if (rx > DEAD_ZONE)
    {
        return 1;
    }
    if (rx < -DEAD_ZONE)
    {
        return -1;
    }

    return 0;
}


//------------------------------------------------------------
// スキル入力
//------------------------------------------------------------

bool InputManager::IsSkillModifierPress()
{
    // RShiftキー / R
    return CheckHitKeyPress(KEY_INPUT_RSHIFT) || PressPad(XINPUT_BUTTON_RIGHT_SHOULDER);
}

bool InputManager::IsChargeSkillDown()
{
    // R1 を押している状態で Y を押した瞬間
    if (!IsSkillModifierPress())
    {
        return false;
    }

    // R1 + Y or 1キー
    return DownPad(XINPUT_BUTTON_X) || CheckHitKeyDown(KEY_INPUT_1); 
}

bool InputManager::IsWideSkillDown()
{
    // R1 を押している状態で X を押した瞬間
    if (!IsSkillModifierPress())
    {
        return false;
    }

    // R1 + X or 2キー
    return DownPad(XINPUT_BUTTON_Y) || CheckHitKeyDown(KEY_INPUT_2);
}


//------------------------------------------------------------
// カメラ操作（矢印キー + RStick）
//------------------------------------------------------------
float InputManager::GetCameraRotY()
{
    float rot = 0.0f;

    // キーボード（左右）
    if (CheckHitKeyPress(KEY_INPUT_RIGHT))
    {
        rot += 1.0f;
    }
    if (CheckHitKeyPress(KEY_INPUT_LEFT))
    {
        rot -= 1.0f;
    }

    // Rスティック（左右）
    rot += GetRStickX();

    return rot;
}

float InputManager::GetCameraRotX()
{
    float rot = 0.0f;

    // キーボード（上下）
    if (CheckHitKeyPress(KEY_INPUT_UP))
    {
        rot += 1.0f;
    }
    if (CheckHitKeyPress(KEY_INPUT_DOWN))
    {
        rot -= 1.0f;
    }

    // Rスティック（上下は反転）
    rot -= GetRStickY();

    return rot;
}


//----------------------------------------------------------------------------
// メニュー操作
//----------------------------------------------------------------------------

// 上入力
bool InputManager::IsMenuUpDown()
{
    return CheckHitKeyDown(KEY_INPUT_W) || CheckHitKeyDown(KEY_INPUT_UP) || DownPad(XINPUT_BUTTON_DPAD_UP) 
           || GetLStickY() > 0.5f;
}

// 下入力（1回だけ）
bool InputManager::IsMenuDownDown()
{
    return CheckHitKeyDown(KEY_INPUT_S) || CheckHitKeyDown(KEY_INPUT_DOWN) || DownPad(XINPUT_BUTTON_DPAD_DOWN)
           || GetLStickY() < -0.5f;
}

// 決定
bool InputManager::IsMenuDecideDown()
{
    return CheckHitKeyDown(KEY_INPUT_RETURN) || CheckHitKeyDown(KEY_INPUT_SPACE) 
           || DownPad(XINPUT_BUTTON_B) || DownPad(XINPUT_BUTTON_A);
}


// パッドのメモ

/*
予定

LStick…移動 = LStick

L1＋LStick…ダッシュ

RStick…視点操作 / ロックオン中ターゲット切り替え

R1＋Y…スキル1

R1＋X…スキル2

L2…ロックオン

R2…ガード

A…回避

B…ジャンプ 

X…強攻撃

Y…弱攻撃

*/