#include "KeyFrame.h"


KeyFrame::KeyFrame(float key, VECTOR rot, VECTOR pos)
{
    Key = key;
    Rot = rot;
    Pos = pos;
}



KeyFrame::KeyFrame(float key, VECTOR rot)
{
    Key = key;
    Rot = rot;
    Pos = VGet(0.0f, 0.0f, 0.0f);
}


KeyFrame::~KeyFrame()
{

}

void KeyFrame::SetKeyFrame(float key, VECTOR rot, VECTOR pos)
{
    Key = key;
    Rot = rot;
    Pos = pos;
}