#include "game_FieldObject.h"

//-------------------------------------------------------------
// コンストラクタ
//-------------------------------------------------------------
FieldObject::FieldObject()
{
    // モデルハンドル初期化（-1は未ロード状態）
    m_viewModel = -1;
    m_colModel = -1;

    // 位置・回転・スケール初期化
    m_pos = VGet(0, 0, 0);
    m_rot = VGet(0, 0, 0);
    m_scale = VGet(1, 1, 1);
}

//-------------------------------------------------------------
// デストラクタ
//-------------------------------------------------------------
FieldObject::~FieldObject()
{
    // 見た目モデル削除
    if (m_viewModel != -1)
    {
        MV1DeleteModel(m_viewModel);
        m_viewModel = -1;
    }

    // 当たり判定モデル削除
    if (m_colModel != -1)
    {
        MV1DeleteModel(m_colModel);
        m_colModel = -1;
    }
}

//------------------------------------------------------------------------------------
// 初期化　（・viewPath : 描画用モデルパス　・colPath  : 当たり判定用モデルパス)
//------------------------------------------------------------------------------------
void FieldObject::Init(const FieldObjectTypeDesc& desc)
{
    // モデル読み込み
    m_viewModel = MV1LoadModel(desc.viewPath);
    m_colModel = MV1LoadModel(desc.colPath);

    // 当たり判定情報をセットアップ（全フレーム対応）
    int frameMax = MV1GetFrameNum(m_colModel) - 1;
    MV1SetupCollInfo(m_colModel, frameMax, 50.0f, 50.0f, 50.0f);
}

//-------------------------------------------------------------
// 位置・回転・スケール設定
//-------------------------------------------------------------
void FieldObject::SetTransform(const VECTOR& pos, const VECTOR& rot, const VECTOR& scale)
{
    m_pos = pos;
    m_rot = rot;
    m_scale = scale;

    // 見た目モデルに反映
    if (m_viewModel != -1)
    {
        MV1SetPosition(m_viewModel, pos);
        MV1SetRotationXYZ(m_viewModel, rot);
        MV1SetScale(m_viewModel, scale);
    }

    // 当たり判定モデルに反映
    if (m_colModel != -1)
    {
        MV1SetPosition(m_colModel, pos);
        MV1SetRotationXYZ(m_colModel, rot);
        MV1SetScale(m_colModel, scale);

        // Transform後は必ずコリジョン情報を更新
        MV1RefreshCollInfo(m_colModel);
    }
}

//---------------------------------------------
//  更新処理（動く足場など将来対応用）
//---------------------------------------------
void FieldObject::Update()
{
    if (m_colModel != -1)
    {
        MV1RefreshCollInfo(m_colModel);
    }
}

//---------------------------------------------
//  描画処理（見た目のみ）
//---------------------------------------------
void FieldObject::Draw()
{
    if (m_viewModel != -1)
    {
        MV1DrawModel(m_viewModel);
    }
}



//------------------------------------------------------------
// 地面当たり判定 (複数フレーム対応で一番高いヒットを採用)
//-------------------------------------------------------------
bool FieldObject::GetGroundHit(const VECTOR& rayStart, const VECTOR& rayEnd, GroundHitInfo& outHit)
{
    if (m_colModel == -1)
    {
        return false;
    }

    bool   found = false;                    // ヒットしたかどうか
    float  bestY = -10000.0f;                // 一番高いY座標を保持 
    VECTOR bestNormal = VGet(0, 1, 0);       // 法線

    // 最大フレーム取得
    int frameMax = MV1GetFrameNum(m_colModel) - 1;

    // 各フレームごとに判定
    for (int frame = 0; frame <= frameMax; frame++)
    {
        // 線分とポリゴンの衝突判定
        MV1_COLL_RESULT_POLY_DIM result = MV1CollCheck_LineDim(m_colModel, frame, rayStart, rayEnd, 0);

        for (int i = 0; i < result.HitNum; i++)
        {
            const auto& hit = result.Dim[i];

            // より高い地面を採用
            if (!found || hit.HitPosition.y > bestY)
            {
                bestY = hit.HitPosition.y;
                bestNormal = hit.Normal;
                found = true;
            }
        }
    }

    if (!found)
    {
        return false;
    }

    // ヒット情報を返す
    outHit.pos = VGet(rayStart.x, bestY, rayStart.z);
    outHit.normal = bestNormal;
    return true;
}

//-------------------------------------------------------------------
// 壁判定 (・Y成分が小さい法線を壁とみなす　・複数フレーム対応)
//-------------------------------------------------------------------
bool FieldObject::CheckWallCollision(const VECTOR& start,const VECTOR& end, GroundHitInfo& outHit)
{
    if (m_colModel == -1)
    {
        return false;
    }

    int frameMax = MV1GetFrameNum(m_colModel) - 1;

    bool   found = false;                    // ヒットしたかどうか
    float  bestZ = -10000.0f;                // 一番高いY座標を保持 

    // 各フレームごとに判定
    for (int frame = 0; frame <= frameMax; frame++)
    {
        MV1_COLL_RESULT_POLY_DIM WallResult = MV1CollCheck_LineDim(m_colModel, frame, start, end, 0);

        // 壁のみ
        for (int i = 0; i < WallResult.HitNum; i++)
        {
            const auto& hit = WallResult.Dim[i];

            // Y成分が低い＝垂直に近いポリゴン＝壁
            if (hit.Normal.y < 0.3f)
            {
                return true;
            }

            float dist = VSize(VSub(hit.HitPosition, start));

            if (!found || dist < bestZ)
            {
                bestZ = dist;
                outHit.pos = hit.HitPosition;
                outHit.normal = hit.Normal;
                found = true;
            }
        }
    }
    return false;
}

//---------------------------------------------------------
// 坂判定（登れるかどうか）
// rayStartはプレイヤー足元位置, moveDirはXZ方向のみ正規化済み
//---------------------------------------------------------
bool FieldObject::CheckMoveUpSlope(const VECTOR& start, const VECTOR& end, GroundHitInfo& outHit)
{
    if (m_colModel == -1)
    {
        return false;
    }

    bool  foundGround = false;
    float bestY = -10000.0f;
    VECTOR bestNormal = VGet(0, 1, 0);

    int frameMax = MV1GetFrameNum(m_colModel) - 1;

    // コリジョンチェック
    for (int frame = 0; frame <= frameMax; frame++)
    {
        MV1_COLL_RESULT_POLY_DIM slopeResult = MV1CollCheck_LineDim(m_colModel, frame, start, end, 0);

        for (int i = 0; i < slopeResult.HitNum; i++)
        {
            const auto& hit = slopeResult.Dim[i];

            // Y成分が小さいものは壁として除外
            if (hit.Normal.y < 0.7f)
            {
                continue;
            }

            // 一番高い地面を採用
            if (!foundGround || hit.HitPosition.y > bestY)
            {
                bestY = hit.HitPosition.y;
                bestNormal = hit.Normal;
                foundGround = true;
            }
        }
    }

    if (!foundGround)
    {
        return true; // 地面が無ければ移動可
    }

    outHit.pos = VGet(start.x, bestY, start.z);
    outHit.normal = bestNormal;

    return true;
}
