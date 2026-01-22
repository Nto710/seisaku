#include "InputManager.h"

// ------------------------------
// 静的メンバ変数の定義
// ------------------------------

// キーボードの現在・前フレーム状態
bool InputManager::nowKey[256] = { 0 };
bool InputManager::prevKey[256] = { 0 };


// ゲームパッドの現在・前フレーム状態
int InputManager::padNow = 0;
int InputManager::padPrev = 0;

// キーリピート用カウンタ
int InputManager::repeatCounter[256] = { 0 };

// ----------------------------------------------------------------------------------------------------
//  毎フレーム呼び出して状態を更新(キーボード & パッド両方更新)
// ----------------------------------------------------------------------------------------------------------
void InputManager::Update()
{
    // キーボード更新
    for (int i = 0; i < 256; i++)
    {
        prevKey[i] = nowKey[i];          // 前フレーム状態を保存
        nowKey[i] = CheckHitKey(i);      // 現フレームのキー状態を取得 (押されていれば true)

        // リピートカウンタ処理
        if (nowKey[i])
        {
            repeatCounter[i]++;          // 押されていればカウンタ増加
        }
        else
        {
            repeatCounter[i] = 0;         // 押されていなければカウンタリセット
        }
    }

    // パッド更新（DxLib のゲームパッド入力全部取得）
    padPrev = padNow;                                   // 前フレーム状態を保存
    padNow = GetJoypadInputState(DX_INPUT_KEY_PAD1);    // 現フレームの状態を取得
}


// ----------------------------------------------------
// キーボード: 押した瞬間だけ true（CheckHitKeyDown）
// ----------------------------------------------------
bool InputManager::CheckHitKeyDown(int key)
{
    return (nowKey[key] && !prevKey[key]);
}

// ----------------------------------------------------
// キーボード: 離した瞬間だけ true(CheckHitKeyUp)
// ----------------------------------------------------
bool InputManager::CheckHitKeyUp(int key)
{
    return (!nowKey[key] && prevKey[key]);
}

// ----------------------------------------------------
// キーボード: 押している間 true(CheckHitKey)
// ----------------------------------------------------
bool InputManager::CheckHitKeyPress(int key)
{
    return nowKey[key];
}

// ------------------------------------------------------------
// CheckHitKeyDown の「リピートあり」版（キーリピート）
// ------------------------------------------------------------
// ・押した瞬間 → true
// ・押し続け → 一定時間後に繰り返し true
// ------------------------------------------------------------
bool InputManager::Repeat(int key)
{
    // 押した瞬間は無条件で true
    if (CheckHitKeyDown(key))
    {
        return true;
    }

    // 押されていないなら false
    if (!nowKey[key])
    {
        return false;
    }

    // 規定時間を超えたらリピート開始
    if (repeatCounter[key] >= repeatStart)
    {
        // repeatInterval ごとに true
        return (repeatCounter[key] % repeatInterval) == 0;
    }

    return false;
}

// ------------------------------------------------------------
// 以下はゲームパッド版
// ------------------------------------------------------------

// 押した瞬間
bool InputManager::DownPad(int padButton)
{
    return ((padNow & padButton) && !(padPrev & padButton));
}

// 押し続け
bool InputManager::PressPad(int padButton)
{
    return (padNow & padButton);
}

// 離した瞬間
bool InputManager::UpPad(int padButton)
{
    return (!(padNow & padButton) && (padPrev & padButton));
}
