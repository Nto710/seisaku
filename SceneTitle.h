#pragma once
#include "IScene.h"
 

class SceneTitle : public IScene
{
private:

    int m_SelectCursor;                  // 現在選択中の項目
    std::vector<std::string> m_items;    // メニュー項目
    bool m_isDecision;                   // 決定中フラグ（遷移中）
    int inputCoolTime;

    bool m_TitleFading;
    float m_TitlaAlpha;
    float m_TitleFadeSpeed;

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
