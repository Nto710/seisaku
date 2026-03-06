#pragma once

#include "AnimationClip.h"
#include <map>
#include <string>
#include "Model01.h"



class Animator
{
    std::map <std::string, AnimationClip> clips;    // アニメーションクリップ
    std::string currentAnimation;

    Model01* model;
    float frame;
public:
   

    Animator();
    virtual ~Animator();

    void AddAnimationClip(std::string tag, AnimationClip& clip);
    void SetAnimation(std::string tag);
    void SetModel(Model01* m);

    AnimationClip* GetAnimationClip(std::string tag);
    DxlibBox* GetBox(std::string tag);
    std::string GetCurrentntAnimationClip();

    bool IsAnimationEnd() const;

    // 現在のフレーム
    float GetCurrentFrame(void) const { return frame; }

    void Update();
};

