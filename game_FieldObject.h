#pragma once
#include "DxLib.h"
#include <vector>

//  共通構造体
struct GroundHitInfo
{
    VECTOR pos;
    VECTOR normal;
};


// FieldObject の種類定義（★1回だけ）
enum class FieldObjectType
{
    SpawnFrame,     // スタート地点
    Tree,           // 木
    Rock1,          // 岩（デフォルト）
    Rock2,          // 岩２
    RockLong,       // 長い岩
    RockFlat,       // 平らな岩
    BrokenPillar1,  // 壊れている柱１
    BrokenPillar2,  // 壊れている柱２
    BrokenPillar3,  // 壊れている柱３
    Fence,          // 柵
    Barrel          // 樽
    // etc...
};

// 種類ごとのモデル定義（マスタ）
struct FieldObjectTypeDesc
{
    const char* viewPath; // 見た目モデル
    const char* colPath;  // 当たり判定モデル
};

// 配置用データ（軽量）
struct FieldObjectPlacement
{
    FieldObjectType type;

    VECTOR pos;
    VECTOR rot;
    VECTOR scale;
};

class FieldObject
{
private:

    int m_viewModel;    // 見た目
    int m_colModel;     // 当たり判定

    // Transform
    VECTOR m_pos;
    VECTOR m_rot;
    VECTOR m_scale;

public:
    FieldObject();
    ~FieldObject();

    // 初期化（種類定義からモデルを受け取る）
    void Init(const FieldObjectTypeDesc& desc);

    // 位置・回転・スケール設定
    void SetTransform(const VECTOR& pos, const VECTOR& rot = VGet(0, 0, 0),
                      const VECTOR& scale = VGet(1, 1, 1));

    // 更新（将来：動く足場など）
    void Update();

    // 描画（見た目のみ）
    void Draw();

    // 地面判定
    bool GetGroundHit(const VECTOR& rayStart, const VECTOR& rayEnd,
                      GroundHitInfo& outHit);

    // 壁判定（Player 移動用）
    bool CheckWallCollision(const VECTOR& start, const VECTOR& end, GroundHitInfo& outHit);

    // 坂判定（登れるかどうか）
    bool CheckMoveUpSlope(const VECTOR& start, const VECTOR& end, GroundHitInfo& outHit);

    int GetColHandle() const { return m_colModel; }
};