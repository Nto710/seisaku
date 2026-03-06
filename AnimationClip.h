#pragma once
#include "Animation.h"
#include <vector>
#include <string>
#include "DxlibBox.h"

class Animator;

class AnimationClip
{
    std::vector<Animation> animations; // 部位ごとのアニメーション 
    float endFrame;     // このアニメーションの最終フレーム
    bool loop;          // ループするかしないか

    DxlibBox* m_box; // ← 当たり判定用のBoxを持つ

public:
    AnimationClip();
    virtual ~AnimationClip();

    void AddAnimation(Animation& anim);
    void SetEndFrame(float end);
    void SetLoop(bool l);
    float GetEndFrame() const;
    bool IsLoop();

    void Update(Animator* boss, float frame);


    DxlibBox* GetBox(); // ← 追加
};
