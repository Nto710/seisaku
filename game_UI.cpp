#include "Master.h"
#include "DxLib.h"
#include "ResourceManager.h"
#include "game_UI.h"
#include "game_player.h"
#include "CharaBase.h"
#include "game_enemy.h"

constexpr int NUM_SKILLS = 2;        // 現在スキル数

// --------------------------------
//   コンストラクタ/デストラクタ
// --------------------------------
GameUI::GameUI()
{
    
    // UI表示位置
    baseX = 0;
    baseY = 0;

    //　HP判定
    m_currenthp = 0;        // ここにPlayerのHPを持ってきて判定
    m_maxHp = 0;

    //　SP判定
    m_currentsp = 0;         // ここにPlayerのSPを持ってきて判定
    m_maxSp = 0;

    // スキルタイマー初期化       //player->SetCoolDownTimer(100); などのクールタイム系が使えそう
    
    for (int i = 0; i < NUM_SKILLS; i++)
    {
        m_skillTimer[i] = 0.0f;
        m_skillTimerMax[i] = 1.0f;
    }

}

// --------------------------------
//   デストラクタ
// --------------------------------
GameUI::~GameUI()
{

}

// -----------------------------
//   初期化
// ------------------------------
void GameUI::Init()
{
    // 画面サイズを取得
    int screenW, screenH;
    GetScreenState(&screenW, &screenH, NULL);

    // UI表示位置
    baseX = 20;
    baseY = screenH - 250;

    // ResourceManager を使って画像読み込み
    ResourceManager* rm  = Master::resManager;
    m_iconHandle         = rm->GetImage("Resource/Image/GameMain/Player_Icon.png");           // Playerのアイコンの画像を取る（仮）
    m_skillIcon[0]       = rm->GetImage("Resource/Image/GameMain/ChargeAttack_Icon.png");     // 突進攻撃(スキル1)の画像を取る（仮）
    m_skillIcon[1]       = rm->GetImage("Resource/Image/GameMain/WideAttack_Icon.png");       // 広範囲攻撃(スキル2)の画像をを取る（仮）
   

    // 読み込み失敗チェック
    if (m_iconHandle == -1)
    {
        //printfDx("game_UI: player_icon.png が読み込めていません\n");
    }
}


//----------------------------------------
// HP判定処理
//------------------------------------------
void GameUI::SetHP(int hp, int maxHp)
{
    m_currenthp = hp;
    m_maxHp = maxHp;
}


//----------------------------------------
// SP判定処理
//------------------------------------------
void GameUI::SetSP(int sp, int maxSp)
{
    m_currentsp = sp;
    m_maxSp = maxSp;
}

// --------------------------------
// スキルクールタイム
// --------------------------------
void GameUI::SetSkillCooldown(int index, float timer, float timerMax)
{
    // もし、スキルが２個なら判定（indexが-または２の場合判定しない）
    if (index < 0 || index >= NUM_SKILLS)
    {
        return;
    }

    m_skillTimer[index] = timer;
    m_skillTimerMax[index] = timerMax;
}

 //--------------------------------
 //  毎フレーム更新（必要なら）
 //--------------------------------
int GameUI::Update()
{
    // UI更新処理（クールタイム更新など）

    return 0;
}

void GameUI::Uninit()
{

}


//---------------------------
//   ゲージ描画
//-----------------------------
void GameUI::DrawGauge(int x, int y, int w, int h, float rate, unsigned int col)
{
    rate = (rate < 0) ? 0 : (rate > 1 ? 1 : rate);

    DrawBox(x, y, x +               w, y + h, GetColor(0, 20, 40),    TRUE); // 背景（暗い青）
    DrawBox(x, y, x + (int)(w * rate), y + h, col,                    TRUE);   // 中身
    DrawBox(x, y, x +               w, y + h, GetColor(80, 200, 255), FALSE); // 枠
}


//-------------------------------
//   スキルアイコン描画
//--------------------------------
void GameUI::DrawSkillIconScaled(int x, int y, int handle, float timer, float timerMax, float scale)
{
    // スキルUIの画像ハンドル
    if (handle < 0)
    {
        return;
    }

    // アイコンサイズ（読み込んだ画像サイズ）
    int skillIconW, skillIconH;
    GetGraphSize(handle, &skillIconW, &skillIconH);

    int drawW = (int)(skillIconW * scale);
    int drawH = (int)(skillIconH * scale);

    // クールタイムの割合
    float rate = (timerMax > 0.0f) ? (timer / timerMax) : 0.0f;
    if (rate > 1.0f)
    {
        rate = 1.0f;
    }
    if (rate < 0.0f)
    {
        rate = 0.0f;
    }

    // "解除されている高さ" 
    int visibleHeight = (int)(drawH * (1.0f - rate));

    // なめらか補間ON（1回だけ）
    SetDrawMode(DX_DRAWMODE_BILINEAR);

    // ライン描画：下から透過度を上げていく
    for (int iy = 0; iy < drawW; iy++)
    {
        int srcY = iy; // 元画像の行番号 
        int dstY = y + iy; // 描画先の行位置

        float alpha;
        if (iy < visibleHeight)
        {
            // 下側（解除済み）→ 透明度 255
            alpha = 255.0f;
        }
        else
        {
            // 上に行くほど暗く（透明度増）
            float t = (float)(iy - visibleHeight) / (float)(drawH - visibleHeight + 1);
            alpha = 40 + t * 140;   // 40～140 の透明度で滑らかに変化
        }

        // 1ラインずつ描画
        SetDrawBlendMode(DX_BLENDMODE_ALPHA, (int)alpha);
        SetDrawMode(DX_DRAWMODE_BILINEAR);

        DrawRectExtendGraph(x, dstY, x + drawW, y + srcY + 1, 0, (int)(srcY / scale), skillIconW, 1, handle, TRUE);
    }
       
    // ブレンド解除
    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
    SetDrawMode(DX_DRAWMODE_NEAREST);
}

// --------------------------------
//   UI描画
// --------------------------------
void GameUI::Draw()
{
    int screenW, screenH;
    GetWindowSize(&screenW, &screenH);

    // UIスケール設定 
    float uiScale = 1.3f;

   
    ///--- プレイヤーアイコン ---/// 
    int iconW, iconH;
    GetGraphSize(m_iconHandle, &iconW, &iconH); 
    int iconDrawW = (int)(iconW * uiScale);
    int iconDrawH = (int)(iconH * uiScale);
    DrawExtendGraph(baseX - 30, baseY - 70, baseX - 30 + iconDrawW, baseY - 70 + iconDrawH, m_iconHandle, TRUE);

    // ---- HPゲージ色分岐 ----
    unsigned int hpColor;
    if (m_currenthp > 50)
    {
        hpColor = GetColor(50, 220, 50);     // 緑
    }
    else if (m_currenthp > 10)
    {
        hpColor = GetColor(255, 255, 80);    // 黄
    }
    else
    {
        hpColor = GetColor(255, 60, 60);     // 赤
    }

    // HPゲージ描画
    DrawGauge(baseX + 356, baseY + 195, 500, 55, (float)m_currenthp / m_maxHp, hpColor);

    // SPゲージ描画
    DrawGauge(baseX + 356, baseY + 155, 500, 40, (float)m_currentsp / m_maxSp, GetColor(40, 150, 255));


    ///--- スキルアイコン ---/// 
    int marginRight = 150;
    int marginBottom = 150; 
    int spacing = 150;

    // スキル1アイコン
    DrawSkillIconScaled(screenW - marginRight - spacing, screenH - marginBottom,
                        m_skillIcon[0], m_skillTimer[0], m_skillTimerMax[0], uiScale);
    
    // スキル2アイコン
    DrawSkillIconScaled(screenW - marginRight, screenH - marginBottom, 
                        m_skillIcon[1], m_skillTimer[1], m_skillTimerMax[1], uiScale);
}