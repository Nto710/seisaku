#include "Animation.h"
#include "DxlibBox.h"
#include "DxlibUtil.h"
#include "Animator.h"


Animation::Animation()
{
    keys.clear();
    tag = "";
}

Animation::~Animation()
{
    keys.clear();
    tag.clear();
}

void Animation::AddKeyFrame(KeyFrame key)
{
	keys.push_back(key);
}

void Animation::SetTag(std::string name)
{
	tag = name;
}

void Animation::Update(Animator* boss, float frame)
{
    if (keys.empty()) return;

    DxlibBox* target = boss->GetBox(tag);
    if (!target) return;

    // 現在の区間を探す
    int AnimMotion = -1;
    for (int i = 0; i < (int)keys.size(); i++)
    {
        if (keys[i].Key > frame)
        {
            AnimMotion = i;
            break;
        }
    }

    // 最後のキーを超えたらループ扱い
    if (AnimMotion == -1)
    {
        AnimMotion = (int)keys.size() - 1;
        frame = 0.0f;
    }

    // 最初のキーならそのまま適用
    if (AnimMotion == 0)
    {
        target->SetRot(keys[0].Rot);
        //target->SetPos(keys[0].Pos);
        return;
    }

    // 補間係数t
    float t = (frame - keys[AnimMotion - 1].Key) /
        (keys[AnimMotion].Key - keys[AnimMotion - 1].Key);

    // 線形補間
    VECTOR rot = DxlibLerp(keys[AnimMotion - 1].Rot, keys[AnimMotion].Rot, t);
    //VECTOR pos = DxlibLerp(keys[AnimMotion - 1].Pos, keys[AnimMotion].Pos, t);

    // モデルに適用
    target->SetRot(rot);
    //target->SetPos(pos);
}
