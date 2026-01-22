#pragma once
#include "DxLib.h"

class InputManager
{
public:
    // 毎フレーム呼び出す
    static void Update();

    ///--- キーボード判定 ---///
    static bool CheckHitKeyDown(int key);   // 押した瞬間（1回だけ）
    static bool CheckHitKeyUp(int key);     // 離した瞬間（1回だけ）
    static bool CheckHitKeyPress(int key);  // 押している間ずっと

    ///--- キーリピート対応 ---///
    static bool Repeat(int key); // キーリピート対応の押下判定

    ///--- ゲームパッド + キーボードの両対応 ---///
    static bool DownPad(int padButton);         // 押した瞬間
    static bool PressPad(int padButton);        // 押している間
    static bool UpPad(int padButton);            // 離した瞬間

private:

    ///--- キーボードの状態設定Key ---///
    static bool nowKey[256];    // 現在フレームのキー状態
    static bool prevKey[256];    // 前フレームのキー状態


    ///--- ゲームパッドの状態設定　---///
    static int  padNow;         // 現在フレームのボタン状態
    static int  padPrev;        // 前フレームのボタン状態

    ///--- キーリピート用内部管理 ---///
    static int repeatCounter[256];    // キーごとにリピートカウント
    static const int repeatStart = 20; // リピート開始までのフレーム
    static const int repeatInterval = 5; // リピート間隔
};
