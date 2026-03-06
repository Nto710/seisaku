#pragma once

#include "DxlibBox.h"
#include <map>
#include <string>

class Model01 
{
private:
    // 当たり判定用
    std::map<std::string, DxlibBox> m_boxMap;

    // UnityChan（描画専用）
    int   m_PModelHandle;        // MV1モデルハンドル
    int   m_PNowAnimIndex;       // 現在再生中のアニメ番号
    int   m_PAnimAttachIndex;    // アニメアタッチ番号
    float m_PAnimTime;           // アニメ再生時間

public:
    //---------------------------------
   // コンストラクタ / デストラクタ
   //---------------------------------
    Model01();
    virtual ~Model01();

    //---------------------------------
    // Box関係
    //---------------------------------

     // Boxを登録（tag名で管理、親Box指定可）
    void AddModel(const std::string& tag,  DxlibBox& box, const std::string& parentName = "");   // Boxの描画
    
    // 登録した Box を取得
    DxlibBox* GetModel(std::string tag); 
    
    // 全Boxの行列更新（親子付け反映）
    DxlibBox* UpdateBoxTransform();

    //DxlibBox* UpdateBox();
    //DxlibBox* SetRot(float RotX, float RotY, float RotZ);
    //DxlibBox* SetPos(float PosX, float PosY, float PosZ);
 
    void SetParentMatrix(MATRIX& parentMat);

    //---------------------------------
    // UnityChan（MV1）関係
    //---------------------------------

    // UnityChanモデル読み込み
    bool LoadUnityChan(const char* filePath);

    // アニメーション切り替え（Stateから呼ぶ）
    void SetAnimation(int animIndex, bool loop = true);

    // アニメーション更新（毎フレーム）
    void UpdateAnimation();

    //-----------------------------------
    // 同期・共通関数
    //-----------------------------------
    
    // Box（body）→ UnityChan へ同期
    //void SyncUnityChanToBox();

    void Init(void);        // 初期化
    void Uninit(void);      // 終了
    void Update(void);      // 更新
    void Draw(void);        // 描画
};
