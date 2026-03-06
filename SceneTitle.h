#pragma once
#include "IScene.h"
 

class SceneTitle : public IScene
{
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
    int m_RogoHandle;       // Titleロゴ  
    int m_CursorHandle;     // 剣もカーソル

    
    int m_StartTextHandle;  // Game Start文字
    int m_EndTextHandle;    // Game End文字

    float m_MenuBlinkTime;   // 点滅用タイマー

    // メニュー文字を配列で管理（0:START / 1:QUIT）
    int m_MenuTextHandles[2];


    float m_CursorAnimTime;   // カーソル揺れ用

public:
    SceneTitle() = default;
    ~SceneTitle() = default;

    void Initialize(void) override;
    void Uninitialize(void) override;
    void Update(void) override;
    void LateUpdate(void) override;
    void Render(void) override;

    void StartFadeOut();
    void UpdateFadeOut();
};
