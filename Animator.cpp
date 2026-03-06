#include "Animator.h"

Animator::Animator()
{
    clips.clear();
    frame = 0.0f;
}

Animator::~Animator()
{
    clips.clear();
}

void Animator::AddAnimationClip(std::string tag, AnimationClip& clip)
{
    clips[tag] = clip; // tagをキーに登録
}


void Animator::SetAnimation(std::string tag)
{
    if (clips.find(tag) != clips.end())
    {
        currentAnimation = tag; // 指定したアニメーションに切り替え
        frame = 0.0f;           // フレームもリセット
    }
}


void Animator::SetModel(Model01* m)
{
    model = m;  // 制御対象のモデルを設定
}

DxlibBox* Animator::GetBox(std::string tag)
{
    
    return model->GetModel(tag);
}

/// <summary>
/// 現在のアニメーションクリップを取得
/// </summary>
/// <returns></returns>
std::string Animator::GetCurrentntAnimationClip()
{
    return currentAnimation;
}


AnimationClip* Animator::GetAnimationClip(std::string tag)
{
    return &clips[tag];
}


bool Animator::IsAnimationEnd() const
{
    // 現在のアニメが存在しない場合は false
    if (currentAnimation.empty())
    {
        return false;
    }

    const AnimationClip& clip = clips.at(currentAnimation);

    //// ループするアニメは終了しない
    //if (clip.IsLoop())
    //{
    //    return false;
    //}

    // 現在のフレームが最終フレームに達していれば終了
    return frame >= clip.GetEndFrame();
}


void Animator::Update(void)
{
    clips[currentAnimation].Update(this, frame);

    frame += 1.0f;

    if (clips[currentAnimation].GetEndFrame() < frame)
    {
        if (clips[currentAnimation].IsLoop())
        {
            frame = 0.0f;
        }
        else // ループしないなら最終フレームで止まる
        {
            frame = clips[currentAnimation].GetEndFrame();
        }
    }
}