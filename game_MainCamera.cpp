#include "game_MainCamera.h"
#include "Master.h"
#include "InputManager.h"
#include "game_enemy.h"
#include <cassert>
#include <EffekseerForDXLib.h>

//---------------------------------------------------------------------------------------------------------------------------
// コンストラクタ
//---------------------------------------------------------------------------------------------------------------------------
MainCamera::MainCamera()
{
    m_fsm = nullptr;
    m_frame = 0.0f;
}


//---------------------------------------------------------------------------------------------------------------------------
// デストラクタ
//---------------------------------------------------------------------------------------------------------------------------
MainCamera::~MainCamera()
{
    Uninit();
}

//---------------------------------------------------------------------------------------------------------------------------
// 初期化
//---------------------------------------------------------------------------------------------------------------------------
void MainCamera::Init()
{
    // 必要ならカメラ初期位置を設定
}

//-----------------------------------------------------------------------------------------------------------
// 解放処理
//-----------------------------------------------------------------------------------------------------------
void MainCamera::Uninit()
{
    SAFE_DELETE(m_fsm);
}



//-----------------------------------------------------------------------------------------------------
// 更新処理（カメラ制御メイン）
// カメラ注視、ロックオン解除
//-----------------------------------------------------------------------------------------------------
int MainCamera::Update()
{
    //===============================
    //--- [プレイヤー情報取得] ---///
    //===============================
    
    // プレイヤー位置
    GameObject* playerObj = Master::objectManager->GetObjectByTag("player");
    //assert(playerObj); 

    // Playerの現在位置を取得(ダウンキャスト)
    Player* player = dynamic_cast<Player*>(playerObj);
    //assert(player);// 型変換が成功したか確認

    if (!playerObj && !player)
    {
        return 0;
    }

    // プレイヤーの位置を取得（デフォルト注視点）
    VECTOR PlayerPos = player->GetPos();	// PlayerのPosition
    target = PlayerPos;                     // デフォルト注視点
    

    ////===============================
    ////--- [ロックオン解除処理] ---///
    ////===============================
    player->UpdateLockOn();
 
    //===============================
    //---    [カメラ注視処理]  ----//
    //===============================

    // プレイヤーが現在ロックオンしている敵を取得している場合
    if (player->GetLockOnTarget() != nullptr)
    {
        // ロックオンされたEnemyを中心に
        VECTOR EnemyPos = player->GetLockOnTarget()->GetPos();
        target = EnemyPos;

        // プレイヤーと敵の中間点を注視点に設定
        target.x = (PlayerPos.x + EnemyPos.x) / 2.0f;
        target.y = (PlayerPos.y + EnemyPos.y) / 2.0f + 100.0f; // 少し上にオフセット
        target.z = (PlayerPos.z + EnemyPos.z) / 2.0f;


        // カメラの回転を敵方向に向ける（自動追尾）
        VECTOR dir = VSub(EnemyPos, PlayerPos); // プレイヤー→敵ベクトル
        m_rot.y    = atan2f(dir.x, dir.z);      // 水平方向の向きを算出

        // 上下角度も敵の高さに応じて微調整（プレイヤーと敵の高低差）
        float heightDiff = EnemyPos.y - PlayerPos.y;
        float distXZ     = sqrtf(dir.x * dir.x + dir.z * dir.z);
        m_rot.x          = atan2f(heightDiff, distXZ) * 0.5f; // 適度に補正
    }
    // プレイヤーが現在ロックオンしている敵を取得できない場合は
    else
    {
        // ロックオンしていない場合は注視点をPlayerの位置に戻す
        target = PlayerPos;
    }


    //=====================================
    //--- [カメラ距離（ズーム対応）]  ----//
    //=====================================

    static float dist = 1500.0f;
    dist += GetMouseWheelRotVol() * -50.0f;
    dist =  Clamp(dist, 300.0f, 4000.0f);
    
    // カメラズームの最小距離
    if (dist < 300.0f)
    {
        dist = 300.0f;
    }

    // カメラズームの最大距離
    if (dist > 4000.0f)
    {
        dist = 4000.0f;
    }


    //=======================================
    //--- [手動カメラ回転（矢印キー）]  ----//
    //========================================
    if (!player->GetLockOnTarget())
    {
        const float ROT_SPEED_Y = 0.06f; // 左右回転感度
        const float ROT_SPEED_X = 0.04f; // 上下回転感度

        // InputManager がまとめた「キー＋RStick」入力
        m_rot.y += InputManager::GetCameraRotY() * ROT_SPEED_Y;
        m_rot.x += InputManager::GetCameraRotX() * ROT_SPEED_X;
    }

    // X軸回転制限
    m_rot.x = Clamp(m_rot.x, -0.5f, 1.2f);



    //========================================================
    //--- [カメラ位置の算出（球面座標→ワールド座標）]  ----//
    //========================================================
    VECTOR desiredPos;
    desiredPos.x = -sinf(m_rot.y) * cosf(m_rot.x)   * dist + target.x;
    desiredPos.y =  sinf(m_rot.x) * dist + target.y + 300.0f; // 少し上目
    desiredPos.z = -cosf(m_rot.y) * cosf(m_rot.x)   * dist + target.z;



    //=========================
    //--- [ 滑らか追従]  ----//
    //=========================

    float followSpeed = 0.1f; // 0.0f〜1.0f（1で即座に追従）
    m_pos.x += (desiredPos.x - m_pos.x) * followSpeed;
    m_pos.y += (desiredPos.y - m_pos.y) * followSpeed;
    m_pos.z += (desiredPos.z - m_pos.z) * followSpeed;

    Effekseer_Sync3DSetting();

    //=================================
    //--- [ 注視点設定(カメラ)]  ----//
    //=================================

    // 注視点は常にプレイヤー
    SetCameraPositionAndTarget_UpVecY(m_pos, target);

    return 0;
}


//-----------------------------------------
// 描画処理
//-----------------------------------------
void MainCamera::Draw()
{
    // 今回は特に描画なし
}


//-----------------------------------------
// FSMセット関数
//----------------------------------------
void MainCamera::SetFSM(FSM* fsm)
{
    assert(fsm);

    m_fsm = fsm;
}