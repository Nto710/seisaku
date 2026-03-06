#pragma once
#include "IScene.h"
#include <vector>
#include <string>

class SceneGameOver : public IScene
{
public:
    SceneGameOver() = default;
    ~SceneGameOver() = default;

    void Initialize() override;
    void Uninitialize() override;
    void Update() override;
    void LateUpdate() override;
    void Render() override;

    void StartFadeOut();
    void UpdateFadeOut();
private:

    // メニュー制御
    int m_SelectCursor;                  // 現在選択中の項目
    bool m_isDecision;                   // 決定中フラグ（遷移中）
    int m_DecisionIndex;
    int inputCoolTime;


    // フェード制御
    bool m_TitleFading;
    bool  m_IsFadeOut;          // フェードアウト中か
    float m_TitlaAlpha;
    float m_TitleFadeSpeed;


    // 画像ハンドル
    int m_BackGroundHandle; // Title背景
    int m_GameOverHandle;       // Titleロゴ  
    int m_CursorHandle;     // 剣もカーソル

    int m_ReturnTextHandle; // GameTitle 文字;  // Game Start文字
    int m_EndTextHandle;    // Game End文字

    float m_MenuBlinkTime;   // 点滅用タイマー

    // メニュー文字を配列で管理（0:START / 1:QUIT）
    int m_MenuTextHandles[2];


    float m_CursorAnimTime;   // カーソル揺れ用
};
