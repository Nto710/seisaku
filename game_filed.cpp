#include "game_filed.h"
#include "game_FieldObject.h"
#include <fstream>
#include <sstream>
#include "DxLib.h"
#include <cassert>

//--------------------------------------------------------------------------------------
// 定数
//---------------------------------------------------------------------------------------
constexpr float GROUND_RAY_LENGTH = 500.0f;    // 地面判定用レイの長さ（上から下まで）


//----------------------------------------------------------------------------------------
// 種類ごとのFieldObjectモデル定義  (enum FieldObjectType の順番と一致させる)
//--------------------------------------------------------------------------------------
static const FieldObjectTypeDesc g_FieldObjectTypeTable[] =
{
    // SpawnFrame
    {"Resource/Field/MainStage/Stage/Stage_Spawn Frame.mv1", "Resource/Field/MainStage/StageCol/Stage_Spawn FrameCol.mv1"},

    // Tree
    {"Resource/Field/MainStage/Stage/Stage_Tree.mv1", "Resource/Field/MainStage/StageCol/Stage_TreeCol.mv1"},

    // Rock
    {"Resource/Field/MainStage/Stage/Stage_Rock.mv1", "Resource/Field/MainStage/StageCol/Stage_RockCol.mv1"},

    // Rock2
    {"Resource/Field/MainStage/Stage/Stage_Rock2.mv1", "Resource/Field/MainStage/StageCol/Stage_RockCol2.mv1"},

    // RockLong
    {"Resource/Field/MainStage/Stage/Stage_Rock(long).mv1", "Resource/Field/MainStage/StageCol/Stage_RockCol(long).mv1"},

    // RockFlat 
    {"Resource/Field/MainStage/Stage/Stage_Rock(flat).mv1", "Resource/Field/MainStage/StageCol/Stage_RoclCol(flat).mv1"},

    // BrokenPillar1
    {"Resource/Field/MainStage/Stage/Stage_ClassicColumnBroken1.mv1", "Resource/Field/MainStage/StageCol/Stage_ClassicColumnBroken1Col.mv1"},

    // BrokenPillar2
    {"Resource/Field/MainStage/Stage/Stage_ClassicColumnBroken2.mv1", "Resource/Field/MainStage/StageCol/Stage_ClassicColumnBroken2Col.mv1"},

    // BrokenPillar3
    {"Resource/Field/MainStage/Stage/Stage_ClassicColumnBroken3.mv1", "Resource/Field/MainStage/StageCol/Stage_ClassicColumnBroken3Col.mv1" },

    // Fence
    {"Resource/Field/MainStage/Stage/Stage_Fence1.mv1", "Resource/Field/MainStage/StageCol/FenceCol.mv1"},

    // Barrel
    {"Resource/Field/MainStage/Stage/Stage_taru.mv1", "Resource/Field/MainStage/StageCol/Stage_taruCol.mv1"},
};

//--------------------------------------------------
// Fieldモデルロード
//--------------------------------------------------
void Field::FieldLoadModel()
{
    // フィールドモデル読み込み（見た目）
    m_FieldModelHandle = MV1LoadModel("Resource/Field/MainStage/Stage/MainStage_Terrain.mv1");

    // フィールド当たり判定モデル読み込み
    m_FieldColHandle = MV1LoadModel("Resource/Field/MainStage/StageCol/Re.Stage_TerrainCol.mv1");

    // スカイボックスモデル読み込み
    m_SkyBoxHandle = MV1LoadModel("Resource/Field/SkyBox/sky.mv1");
}


//------------------------------------------------------------
// コンストラクタ
//-------------------------------------------------------------
Field::Field()
{
    // モデルハンドル初期化
    m_FieldModelHandle = -1;
    m_FieldColHandle = -1;   
    m_SkyBoxHandle = -1;

    // Player ポインタ初期化
    player = nullptr; 

    // 地面の基準高さ（モデル配置に合わせる）
    m_groundY = 0.0f;

    // デバッグ用初期化
    m_dbgRayStart = VGet(0, 0, 0);
    m_dbgRayEnd = VGet(0, 0, 0);
    m_dbgHitNum = 0;
    m_dbgBestY = -10000.0f;

    m_dbgColPos = VGet(0, 0, 0);
    m_dbgCollReady = false;
}

//-----------------------------------------------------------
// デストラクタ
//-----------------------------------------------------------
Field::~Field()
{
    Uninit();
}

//-----------------------------------------------------------
// 初期化
//-----------------------------------------------------------
void Field::Init()
{
    
    FieldLoadModel();

    // フィールドの初期位置
    VECTOR fieldPos = GetPos(); 
    MV1SetPosition(m_FieldModelHandle, fieldPos);
    MV1SetPosition(m_FieldColHandle, fieldPos);

     // 当たり判定情報をセットアップ（全フレーム対応）
    int ret = MV1SetupCollInfo(
        m_FieldColHandle,
        -1,     // 全フレーム
        100.0f,  // X分割
        100.0f,  // Y分割
        100.0f   // Z分割
    );

    // デバッグ用
    m_dbgCollReady = (ret == 0);
    m_dbgColPos = MV1GetPosition(m_FieldColHandle);

    // スカイボックス初期位置
    VECTOR skyPos = VGet(0.0f, 100.0f, 0.0f);
    MV1SetPosition(m_SkyBoxHandle, skyPos);

    // CSV読み込み
    LoadFieldPlacementCSV("Resource/Field/MainStage/Obj_Placement.csv");

    FieldObjectCreate();
}

//--------------------------------------------------
// FieldObject生成
//--------------------------------------------------
void Field::FieldObjectCreate()
{
    // FieldObject を生成して配置
    for (const auto& point : m_placements)
    {
        FieldObject* obj = new FieldObject();

        const FieldObjectTypeDesc& typeDesc = g_FieldObjectTypeTable[(int)point.type];

        obj->Init(typeDesc);
        obj->SetTransform(point.pos, point.rot, point.scale);
        m_fieldObjects.push_back(obj);
    }
}

//---------------------------------------------------------
// CSV から FieldObject 配置を読み込む
//---------------------------------------------------------
void Field::LoadFieldPlacementCSV(const char* path)
{
    //assert(this != nullptr);

    // 既に読み込まれている配置情報をすべて破棄
    m_placements.clear();
    
    // CSV ファイルを開く
    std::ifstream file(path);
    
    // ファイルが開けなかった場合
    if (!file.is_open())
    {
        printfDx("CSV Load Failed : %s\n", path);
        return;
    }

    std::string line;

    // CSV を 1行ずつ読み込む
    while (std::getline(file, line))
    {
        // 行頭の空白・タブ除去
        line.erase(0, line.find_first_not_of(" \t"));
        // コメント・空行スキップ
        if (line.empty() || line[0] == '#')
        {
            continue;
        }

        // 読み込んだ1行を文字列ストリームとして扱う
        std::stringstream ss(line);
        std::string token;

        // 1オブジェクト分の配置データ
        FieldObjectPlacement point{};

        
            // Type
            // CSV の 1列目を取得
            std::getline(ss, token, ',');

            // ObujectTypeを数字に変換
            point.type = (FieldObjectType)std::stoi(token); // std::stoi(token)→CSV の文字列を int に変換

            // Position（X, Y, Z）
            std::getline(ss, token, ','); point.pos.x = std::stof(token);
            std::getline(ss, token, ','); point.pos.y = std::stof(token);
            std::getline(ss, token, ','); point.pos.z = std::stof(token);

            // Rotation（X, Y, Z）
            std::getline(ss, token, ','); point.rot.x = std::stof(token);
            std::getline(ss, token, ','); point.rot.y = std::stof(token);
            std::getline(ss, token, ','); point.rot.z = std::stof(token);

            // Scale（X, Y, Z）
            std::getline(ss, token, ','); point.scale.x = std::stof(token);
            std::getline(ss, token, ','); point.scale.y = std::stof(token);
            std::getline(ss, token, ','); point.scale.z = std::stof(token);
       
        // 読み込んだ 1オブジェクト分の情報を保存
        m_placements.push_back(point);
    }
}


//---------------------------------------------------------
// 破棄処理
//--------------------------------------------------------
void Field::Uninit()
{
    // FieldObject を削除
    for (auto obj : m_fieldObjects)
    {
        delete obj;
    }
    m_fieldObjects.clear();

    // モデル削除
    if (m_FieldModelHandle != -1)
    {
        MV1DeleteModel(m_FieldModelHandle);
        m_FieldModelHandle = -1;
    }

    if (m_FieldColHandle != -1)
    {
        MV1DeleteModel(m_FieldColHandle);
        m_FieldColHandle = -1;
    }

    if (m_SkyBoxHandle != -1)
    {
        MV1DeleteModel(m_SkyBoxHandle);
        m_SkyBoxHandle = -1;
    }
}

//----------------------------------------------------------
// 更新処理
//-----------------------------------------------------------
int Field::Update()
{
    // フィールドの位置を更新（GameObject由来）
    VECTOR pos = GetPos();
    MV1SetPosition(m_FieldModelHandle, pos);
    MV1SetPosition(m_FieldColHandle, pos);

    // 当たり判定情報更新
    MV1RefreshCollInfo(m_FieldColHandle);
    m_dbgColPos = MV1GetPosition(m_FieldColHandle);

    // FieldObject も更新
    for (auto obj : m_fieldObjects)
    {
        obj->Update();
    }

    // スカイボックスを Player に追従
    UpdateSkyBox();

    return 0;
}


//----------------------------------------------------------
// 描画処理
//---------------------------------------------------------
void Field::Draw()
{
    // フィールドを描画
    MV1DrawModel(m_FieldModelHandle);

    // 当たり判定モデルは非表示
    //MV1DrawModel(m_FieldColHandle);

    // FieldObject 描画
    for (auto obj : m_fieldObjects)
    {
        obj->Draw();
    }

    // スカイボックスを描画
    MV1DrawModel(m_SkyBoxHandle);

    // デバッグ描画
    //DrawLine3D(m_dbgRayStart, m_dbgRayEnd, GetColor(255, 0, 0));

    // printfDx("=== FIELD COLL DEBUG ===\n");
    /* printfDx("CollReady : %d\n", m_dbgCollReady);
     printfDx("ColPos    : %.2f %.2f %.2f\n", m_dbgColPos.x, m_dbgColPos.y, m_dbgColPos.z);

     printfDx("RayStartY : %.2f\n", m_dbgRayStart.y);
     printfDx("RayEndY   : %.2f\n", m_dbgRayEnd.y);

     printfDx("GroundRay HitNum : %d\n", m_dbgHitNum);
     printfDx("BestGroundY     : %.2f\n", m_dbgBestY);

    VECTOR scale = MV1GetScale(m_FieldColHandle);
    printfDx("ColScale : %.2f %.2f %.2f\n", scale.x, scale.y, scale.z);*/
}

//-------------------------------
// Playerポインタ注入用
//-------------------------------
void Field::SetPlayer(Player* p)
{
    player = p;
}

//-------------------------------
// Playerポインタ注入用
//-------------------------------
void Field::SetEnemy(Enemy* e)
{
    enemy = e;
}


//----------------------------------------------------------
// スカイボックス更新（Playerの位置に追従）
//----------------------------------------------------------
void Field::UpdateSkyBox()
{
    if (!player)
    {
        return; // Player がセットされていなければ何もしない
    }

    VECTOR playerPos = player->GetPos();  // プレイヤーの位置

    // SkyBox は高さを固定して Player の X,Z に追従させる
    VECTOR skyPos;
    skyPos.x = playerPos.x;
    skyPos.y = 100.0f;          // 高さ固定（必要に応じて調整）
    skyPos.z = playerPos.z;

    MV1SetPosition(m_SkyBoxHandle, skyPos);
}



//------------------------------------------
// 地面高さ取得（単純なY座標）
//------------------------------------------
float Field::GetGroundHeight(float x, float z, float playerY)
{
    if (m_FieldColHandle == -1)
    {
        return false;
    }

    // 上から下にレイを飛ばす
    VECTOR StartRay = VGet(x, playerY + GROUND_RAY_LENGTH, z);
    VECTOR EndRay   = VGet(x, playerY - GROUND_RAY_LENGTH, z);

    // デバッグ保存（Drawで使う）
    m_dbgRayStart = StartRay;
    m_dbgRayEnd = EndRay;

    float bestY = -10000.0f;
    int totalHitNum = 0;

    int frameMax = MV1GetFrameNum(m_FieldColHandle) - 1;
    // フレーム 0～8 をループ
    for (int frameNum = 0; frameNum <= frameMax; frameNum++)
    {
        MV1_COLL_RESULT_POLY_DIM ResultPoly = MV1CollCheck_LineDim(m_FieldColHandle, frameNum, StartRay, EndRay, 0);

        totalHitNum += ResultPoly.HitNum;

        // ヒットした全ポリゴンをチェック
        for (int i = 0; i < ResultPoly.HitNum; i++)
        {
            float y = ResultPoly.Dim[i].HitPosition.y;
            if (y > bestY)
            {
                bestY = y;
            }
        }
    }

    // デバッグ保存
    m_dbgHitNum = totalHitNum;
    m_dbgBestY = bestY;

    return bestY;
}


//---------------------------------------------------------
// 地面当たり判定（詳細）
//-----------------------------------------------------------
bool Field::GetGroundHit(float x, float z, float startY, GroundHitInfo& outHit)
{
    if (m_FieldColHandle == -1)
    {
        return false; // モデル読み込まれていない場合
    }

    VECTOR rayStart = VGet(x, startY + 200, z);
    VECTOR rayEnd = VGet(x, startY - GROUND_RAY_LENGTH, z);

    m_dbgRayStart = rayStart;
    m_dbgRayEnd = rayEnd;

    bool found = false;
    float bestY = -10000.0f;
    VECTOR bestNormal = VGet(0, 1, 0);

  
    int totalHitNum = 0;

    // フレーム 0 から最大フレームまでループ
    int frameMax = MV1GetFrameNum(m_FieldColHandle) - 1;

    // 地形（フレーム 0～8 をループ）
    for (int frameNum = 0; frameNum <= frameMax; frameNum++)
    {
        MV1_COLL_RESULT_POLY_DIM result = MV1CollCheck_LineDim(m_FieldColHandle, frameNum, rayStart, rayEnd, 0);
        totalHitNum += result.HitNum;

        for (int i = 0; i < result.HitNum; i++)
        {
            const auto& hit = result.Dim[i];

            // 一番高い地面を採用
            if (!found || hit.HitPosition.y > bestY)
            {
                bestY = hit.HitPosition.y;
                bestNormal = hit.Normal;
                found = true;
            }
        }
    }
    
    // FieldObject の地面判定も反映（岩など）
    for (auto obj : m_fieldObjects)
    {
        GroundHitInfo objHit;

        if (obj->GetGroundHit(rayStart, rayEnd, objHit))
        {
            if (!found || objHit.pos.y > bestY)
            {
                bestY = objHit.pos.y;
                bestNormal = objHit.normal;
                found = true;
            }
        }
    }


    if (!found)
    {
        return false; // 地面なし
    }

    // ヒット情報を返す
    outHit.pos = VGet(x, bestY, z);
    outHit.normal = bestNormal;
    return true;
}

//---------------------------------------------------------
// 壁判定
//------------------------------------------------------------
bool Field::CheckWallCollision(const VECTOR& playerPos, const VECTOR& moveDir, float checkDistance)
{
    VECTOR RayStart = VAdd(playerPos, VGet(0.0f, 150.0f, 0.0f)); // 足元より少し上から
    VECTOR RayEnd = VAdd(RayStart, VScale(moveDir, checkDistance));

    int totalHitNum = 0;

    // 地形(Field)の壁判定
    if (m_FieldColHandle != -1)
    {
        // 地形モデルの壁判定
        int frameMax = MV1GetFrameNum(m_FieldColHandle) - 1;

        // フレーム 0～8 をループ
        for (int frameNum = 0; frameNum <= frameMax; frameNum++)
        {
            MV1_COLL_RESULT_POLY_DIM WallResult = MV1CollCheck_LineDim(m_FieldColHandle, frameNum, RayStart, RayEnd, 0);

            for (int i = 0; i < WallResult.HitNum; i++)
            {
                const VECTOR& n = WallResult.Dim[i].Normal;

                // Yが小さい＝ほぼ垂直 → 本物の壁
                if (n.y < 1.0f)
                {
                    return true;
                }
            }
        }
    }

    // FieldObject の壁判定
    for (auto obj : m_fieldObjects)
    {
        GroundHitInfo objHit;

        if (obj->CheckWallCollision(RayStart, RayEnd, objHit))
        {
            return true; // オブジェクトの壁
        }
    }

    return false;
}


//---------------------------------------------------------
// 坂判定（登れるかどうか）
//----------------------------------------------------------
bool Field::CheckMoveUpSlope(const VECTOR& playerPos, const VECTOR& moveDir, float maxSlopeAngle)
{
    // 移動していないなら坂判定不要
    if (VSize(moveDir) < 0.001f)
    {
        return true;
    }

    // 判定用パラメータ
    const float FORWARD_DIST = 20.0f; // 足元の少し前
    const float RAY_UP = 50.0f;
    const float RAY_DOWN = 200.0f;
    
    VECTOR dir = VNorm(moveDir);            // 正規化（安全）
    VECTOR checkPos = VAdd(playerPos, VScale(dir, FORWARD_DIST));   // 前方足元位置

    VECTOR start = VGet(checkPos.x, playerPos.y + RAY_UP, checkPos.z);
    VECTOR end = VGet(checkPos.x, playerPos.y - RAY_DOWN, checkPos.z);

    float SlopeAngle = 0.0;

    float bestY = -10000.0f;
    bool  foundGround = false;
    VECTOR bestNormal = VGet(0, 1, 0);

    // 地形モデルの坂判定
    int frameMax = MV1GetFrameNum(m_FieldColHandle) - 1;

    for (int frameNum = 0; frameNum <= frameMax; frameNum++)
    {
        MV1_COLL_RESULT_POLY_DIM  SlopeResult = MV1CollCheck_LineDim(m_FieldColHandle, frameNum, start, end, 0);

        // ヒットした全ポリゴンを確認
        for (int i = 0; i < SlopeResult.HitNum; i++)
        {
            const auto& hit = SlopeResult.Dim[i];

            // 壁を除外（Y成分が小さい＝ほぼ垂直）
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

    // FieldObject の坂判定
    for (auto obj : m_fieldObjects)
    {
        GroundHitInfo objHit;

        if (obj->CheckMoveUpSlope(start, end, objHit))
        {
            if (!foundGround || objHit.pos.y > bestY)
            {
                bestY = objHit.pos.y;
                bestNormal = objHit.normal;
                foundGround = true;
            }
        }
    }

    // 地面が見つからない＝空中なので移動OK
    if (!foundGround)
    {
        return true;
    }

    // 坂の角度を計算
    float slopeAngle = atan2f(sqrtf(bestNormal.x * bestNormal.x + bestNormal.z * bestNormal.z),
                       bestNormal.y) * 180.0f / DX_PI_F;

    return slopeAngle <= maxSlopeAngle; // true: 登れる
}