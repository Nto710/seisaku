#pragma once
#include "DxLib.h"
#include "game_player.h"

class InputManager
{
public:
    // 毎フレーム呼び出す
    static void Update();

    ///--- キーボード判定 ---///
    static bool CheckHitKeyDown(int key);   // 押した瞬間（1回だけ）
    static bool CheckHitKeyUp(int key);     // 離した瞬間（1回だけ）
    static bool CheckHitKeyPress(int key);  // 押している間ずっと


    ///--- パッド（XInput ボタン） ---///
    static bool DownPad(int padButton);         // 押した瞬間
    static bool PressPad(int padButton);        // 押している間
    static bool UpPad(int padButton);            // 離した瞬間

 
    // アナログスティック
    static float GetLStickX();
    static float GetLStickY();
    static float GetRStickX();
    static float GetRStickY();


    // トリガー
    static bool IsLTriggerPress();   // L2
    static bool IsLTriggerDown();
    static bool IsRTriggerPress();   // R2
    static bool IsRTriggerDown();

    // 移動
    static VECTOR GetMoveDir();      // WASD + LStick（正規化）
    static bool   IsMove();
    static void ClearMoveInput();

    // アクション
    static bool IsDashPress();       // LShift / L1
    static bool IsJumpPress();       // Space / B
    static bool IsAvoidDown();       // U / A
    static VECTOR GetAvoidDir();

    // 攻撃
    static bool IsRightAttackDown(); // 弱攻撃（Y）
    static bool IsHeavyAttackDown(); // 強攻撃（X）

    // 防御
    static bool IsGuardPress();      // G / R2

    // ロックオン
    static bool IsLockOnDown();      // R / L2
    static bool GetLockOnChangeDown();
    static void SetMoveEnable(bool enable);

    // スキル
    static bool IsSkillModifierPress();
    static bool IsChargeSkillDown();      // R1 + Y
    static bool IsWideSkillDown();      // R1 + X


    // カメラ操作
    static float GetCameraRotX(); // 上下
    static float GetCameraRotY(); // 左右

    // Titleなどのメニュー選択
    static bool IsMenuUpDown();     // 上入力
    static bool IsMenuDownDown();   // 下入力
    static bool IsMenuDecideDown();  // 決定

private:
    Player* player;

    static bool s_ignoreMove;
    static bool s_moveEnable;

    // キーボード内部状態
    static bool nowKey[256];
    static bool prevKey[256];

    // パッド内部状態（XInput）
    static XINPUT_STATE padNow;
    static XINPUT_STATE padPrev;
};