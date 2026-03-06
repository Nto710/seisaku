#include "Weapon.h"
#include "game_player.h"
//#include "EffekseerForDXLib.h"

// 剣の生成処理
void Weapon::CreateSword(SwordType type)
{
    // Player用の剣
    if (type == SwordType::PlayerSword)
    {
        // 持ち手部分（Handle）
        m_swordHandle.Create(30.0f, 110.0f, 25.0f);       // 幅・高さ・奥行き
        m_swordHandle.SetPos(0.0f, -60.0f, -10.0f);        // Player の腕原点基準
        m_swordHandle.SetRot(-DX_PI / 2, 0.0, 0.0);
        m_swordHandle.SetOffset(0.0f, 0.0f, 0.0f);
        m_swordHandle.SetColor(10, 10, 10);


        // 鍔部分（Tsuba）
        m_swordTsuba.Create(70.0f, 30.0f, 30.0f);        // 幅広め
        m_swordTsuba.SetPos(0.0f, 40.0f, 0.0f);           // 持ち手の上端
        m_swordTsuba.SetOffset(0.0f, 0.0f, 0.0f);
        m_swordTsuba.SetColor(20, 20, 40);


        ///--- 刃部分（Blade）---///
        // 根本（Blade_Base）
        m_swordBladeBase.Create(30.0f, 125.0f, 30.0f);
        m_swordBladeBase.SetPos(0.0f, 30.0f, 0.0f);       // 鍔の上端
        m_swordBladeBase.SetOffset(0.0f, 30.0f, 0.0f);
        m_swordBladeBase.SetColor(80, 220, 255);


        // 中間（Blade_Mid）
        m_swordBladeMid.Create(25.0f, 200.0f, 20.0f);    // 少し細め
        m_swordBladeMid.SetPos(0.0f, 20.0f, 0.0f);      // 根本の上
        m_swordBladeMid.SetOffset(0.0f, 0.0f, 0.0f);
        m_swordBladeMid.SetColor(120, 240, 255);


        // 上部（Blade_Upper）
        m_swordBladeUpper.Create(20.0f, 180.0f, 10.0f);  // 更に細め
        m_swordBladeUpper.SetPos(0.0f, 50.0f, 0.0f);    // 中間の上
        m_swordBladeUpper.SetOffset(0.0f, 0.0f, 0.0f);
        m_swordBladeUpper.SetColor(160, 255, 255);


        // 先端（Blade_Tip）
        m_swordBladeTip.Create(10.0f, 100.0f, 8.0f);     // 最も細く
        m_swordBladeTip.SetPos(0.0f, 70.0f, 0.0f);      // 上部の上
        m_swordBladeTip.SetOffset(0.0f, 0.0f, 0.0f);
        m_swordBladeTip.SetColor(220, 255, 255);
    }
    // Enemy用の剣(以下で長くしたり、武器を変えたり。)
    else if (type == SwordType::EnemySword)
    {
        // 持ち手部分（Handle）
        m_swordHandle.Create(30.0f, 110.0f, 25.0f);       // 幅・高さ・奥行き
        m_swordHandle.SetPos(0.0f, -60.0f, -10.0f);        // Player の腕原点基準
        m_swordHandle.SetRot(-DX_PI / 2, 0.0, 0.0);
        m_swordHandle.SetOffset(0.0f, 0.0f, 0.0f);
        m_swordHandle.SetColor(30, 15, 15);


        // 鍔部分（Tsuba）
        m_swordTsuba.Create(70.0f, 30.0f, 30.0f);        // 幅広め
        m_swordTsuba.SetPos(0.0f, 40.0f, 0.0f);           // 持ち手の上端
        m_swordTsuba.SetOffset(0.0f, 0.0f, 0.0f);
        m_swordTsuba.SetColor(60, 0, 0);


        ///--- 刃部分（Blade）---///
        // 根本（Blade_Base）
        m_swordBladeBase.Create(30.0f, 125.0f, 30.0f);
        m_swordBladeBase.SetPos(0.0f, 30.0f, 0.0f);       // 鍔の上端
        m_swordBladeBase.SetOffset(0.0f, 30.0f, 0.0f);
        m_swordBladeBase.SetColor(100, 0, 0);


        // 中間（Blade_Mid）
        m_swordBladeMid.Create(25.0f, 200.0f, 20.0f);    // 少し細め
        m_swordBladeMid.SetPos(0.0f, 20.0f, 0.0f);      // 根本の上
        m_swordBladeMid.SetOffset(0.0f, 0.0f, 0.0f);
        m_swordBladeMid.SetColor(120, 20, 20);


        // 上部（Blade_Upper）
        m_swordBladeUpper.Create(20.0f, 180.0f, 10.0f);  // 更に細め
        m_swordBladeUpper.SetPos(0.0f, 50.0f, 0.0f);    // 中間の上
        m_swordBladeUpper.SetOffset(0.0f, 0.0f, 0.0f);
        m_swordBladeUpper.SetColor(140, 30, 30);


        // 先端（Blade_Tip）
        m_swordBladeTip.Create(10.0f, 100.0f, 8.0f);     // 最も細く
        m_swordBladeTip.SetPos(0.0f, 70.0f, 0.0f);      // 上部の上
        m_swordBladeTip.SetOffset(0.0f, 0.0f, 0.0f);
        m_swordBladeTip.SetColor(200, 40, 40);
    }
    

    // 剣の親子付け
    m_swordModel.Init();
    m_swordModel.AddModel("m_swordHandle"     , m_swordHandle    );
    m_swordModel.AddModel("m_swordTsuba"      , m_swordTsuba     , "m_swordHandle");
    m_swordModel.AddModel("m_swordBladeBase"  , m_swordBladeBase , "m_swordTsuba");
    m_swordModel.AddModel("m_swordBladeMid"   , m_swordBladeMid  , "m_swordBladeBase");
    m_swordModel.AddModel("m_swordBladeUpper" , m_swordBladeUpper, "m_swordBladeMid");
    m_swordModel.AddModel("m_swordBladeTip"   , m_swordBladeTip  , "m_swordBladeUpper");
}


// 剣の追従処理（手の位置と回転を受け取る）
void Weapon::Update(MATRIX& larmMatrix)
{
    // 左腕(larm)の行列を剣全体に適用（剣の基準点が手首になる）
    m_swordModel.SetParentMatrix(larmMatrix);
    m_swordModel.Update();
}

// 剣の描画
void Weapon::Draw()
{
    // 剣のモデル階層全体を描画
    m_swordModel.Draw();

    // 刃の当たり判定を可視化(デバッグ用)
    const char* bladeTags[] = 
    {
       "m_swordBladeBase",    // 根本
       "m_swordBladeMid",     // 中間
       "m_swordBladeUpper",   // 上部
       "m_swordBladeTip"      // 先端
    };

    for (auto tag : bladeTags)
    {
        // 剣モデル内のパーツを取得
        DxlibBox* blade = m_swordModel.GetModel(tag);

        if (!blade)
        {
            continue;
        }

        // 各刃パーツのワールド座標を取得
        VECTOR pos = blade->GetWorldPos();

        // 半径は刃の厚みを想定（20.0f程度）
        float hitRadius = 45.0f;

        float sukillhitRagius = 120.0f;
        
        // デバッグ用の赤い球を描画（3D表示）
        //DrawSphere3D(pos, hitRadius, 8, GetColor(255, 0, 0), GetColor(255, 0, 0), false);

    }
}


// 敵との当たり判定処理（刃部分のみ判定）
// ※この関数を Player 側から呼び出して使う
bool Weapon::CheckHitEnemy(VECTOR enemyPos, float enemyRadius)
{
    PlayerSkillInfo weaponinfo;

    // 判定対象となる刃パーツ
    const char* bladeTags[] = 
    {
        "m_swordBladeBase", // 根本
        "m_swordBladeMid",  // 中間
        "m_swordBladeUpper", // 上部,
        "m_swordBladeTip"   // 先端
    };

    // 各刃パーツの位置を使って敵との当たりを確認
    for (auto tag : bladeTags)
    {
        // 剣モデル内のパーツを取得
        DxlibBox* blade = m_swordModel.GetModel(tag);

        if (!blade)
        {
            continue;
        }

        // 各刃パーツの中心座標を取得
        VECTOR bladePos = blade->GetWorldPos();

        // 半径（刃の厚みを想定）
        float bladeRadius = 45.0f;



        // 球と球の距離チェック
        VECTOR diff = VSub(enemyPos, bladePos); // 差ベクトル
        float dist = VSize(diff);                // 距離

        if (dist < (enemyRadius + bladeRadius))
        {
            // 命中
            return true;
        }
    }

    // どの刃パーツにも当たっていない
    return false;
}

VECTOR Weapon::GetTipWorldPos()
{
    DxlibBox* Tip = m_swordModel.GetModel("m_swordHandle");
    if (Tip)
    {
        return Tip->GetWorldPos();
    }

    DxlibBox* Handle = m_swordModel.GetModel("m_swordHandle");
    if (Handle)
    {
        return Handle->GetWorldPos();
    }

    // 最後の安全策としてゼロベクトルを返す
    return VGet(0.0f, 0.0f, 0.0f);
}