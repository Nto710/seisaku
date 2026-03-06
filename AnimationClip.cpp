#include "AnimationClip.h"

AnimationClip::AnimationClip()
{
    animations.clear();
    endFrame  = 0.0f;
    loop = false;
    m_box = nullptr;
}


AnimationClip::~AnimationClip()
{
    animations.clear();

    if (m_box != nullptr)
    {
        m_box = nullptr;
    }
}

void AnimationClip::AddAnimation(Animation& anim)
{
    animations.push_back(anim);
}

void AnimationClip::SetEndFrame(float end)
{
    endFrame = end;
}

void AnimationClip::SetLoop(bool l)
{
    loop = l;
}


float AnimationClip::GetEndFrame() const
{
    return endFrame;
}

bool AnimationClip::IsLoop()
{
    return loop;
}

void AnimationClip::Update(Animator* boss, float frame)
{
    for (auto anim : animations)
    {
        anim.Update(boss, frame);
    }
}

DxlibBox* AnimationClip::GetBox()
{
    return m_box;
}