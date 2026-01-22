#pragma once

#include "Dxlib.h"
#include <string>

class DxlibBox
{
    VERTEX3D vertex[24];
    unsigned short index[36];

    int graph; // テクスチャハンドル

    VECTOR pos;
    VECTOR rot;
    VECTOR scale;
    VECTOR offset;
    DWORD color;                // 頂点色を保持

    MATRIX m_worldMatrix;       // 自分のワールド行列
    MATRIX m_parentMatrix;      // 親のワールド行列
    bool   m_hasParent;         // 親があるかどうか


    MATRIX World;
    MATRIX* parent;

public:
    DxlibBox();
    ~DxlibBox();


    //----------------------- 
    // 初期化
    //------------------------ 
    void Create(float Wigth, float height, float depth);// 幅、高さ。奥行き
    
    //--------------------------------------------
    // Set 系（ローカル）
    //--------------------------------------------
    void SetPos(float PosX, float PosY, float PosZ);
    void SetRot(float RotX, float RotY, float RotZ);
    void SetScale(float ScaleX, float ScaleY, float ScaleZ);
    void SetPos(VECTOR _pos);
    void SetRot(VECTOR _rot);
    void SetScale(VECTOR _scl);
    void SetOffset(float offsetX, float offsetY, float offsetZ);
    
    //--------------------------------------------
   // Get 系（★重要：UnityChan同期用）
   //--------------------------------------------
    VECTOR GetPos()   const { return pos; }
    VECTOR GetRot()   const { return rot; }
    VECTOR GetScale() const { return scale; }

    //--------------------------------------------
    // 親子関係
    //--------------------------------------------
    void SetParent(MATRIX* p);
    MATRIX* GetMatrix(void);

    //--------------------------------------------
    // ワールド情報取得
    //--------------------------------------------
    VECTOR GetWorldPos();        // 親反映後の座標
    VECTOR GetWorldRot();        // 親反映後の回転（簡易）

    //--------------------------------------------
    // 見た目設定
    //-------------------------------------------
    void SetTexture(std::string texName);
    void SetColor(int r, int g, int b, int a = 255);

    //--------------------------------------------
    // UV 設定
    //--------------------------------------------
    void SetUVFront(float u, float v, float uw, float vh);
    void SetUVBack(float u, float v, float uw, float vh);
    void SetUVUp(float u, float v, float uw, float vh);
    void SetUVBottom(float u, float v, float uw, float vh);
    void SetUVRight(float u, float v, float uw, float vh);
    void SetUVLeft(float u, float v, float uw, float vh);


    //----------------------------- 
    // 更新・描画
    //------------------------------ 
    void Tranceform(void);
    void Draw(void);
};