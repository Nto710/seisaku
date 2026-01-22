#pragma once
#include "Dxlib.h"

class KeyFrame
{
public:
    float  Key;	// 何フレーム目か（時間）
    VECTOR Rot; // このフレームでの回転角度
    VECTOR Pos;


    KeyFrame(float key, VECTOR rot, VECTOR pos);
    KeyFrame(float key, VECTOR rot);
    virtual~KeyFrame();

    void SetKeyFrame(float key, VECTOR rot, VECTOR pos);

 
};
