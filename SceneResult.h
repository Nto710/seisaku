#pragma once
#include "IScene.h"
#include <vector>
#include <string>

class SceneResult : public IScene
{
public:
    SceneResult() = default;
    ~SceneResult() = default;

    void Initialize() override;
    void Uninitialize() override;
    void Update() override;
    void LateUpdate() override;
    void Render() override;

private:
    std::vector<std::string> m_items;  // メニュー項目（再挑戦やタイトルへ戻るなど）
    int m_SelectCursor = 0;
    int inputCoolTime = 0;
    bool m_isDecision;
};