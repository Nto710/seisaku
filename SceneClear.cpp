#include "SceneTitle.h"
#include "SoundManager.h"
#include "SceneManager.h"
#include "DxLib.h"
#include "Master.h"
#include "InputManager.h"
#include <EffekseerForDXLib.h>
#include "SceneClear.h"

//--------------------------------------------------------------------------------------
// 定数
//---------------------------------------------------------------------------------------
constexpr const char* GAMECLEAR_BGM_PATH = "Resource/Sound/Result/GameClear/GameClearBGM.mp3";
constexpr const char* CURSOR_SE_PATH     = "Resource/Sound/Result/GameClear/SelectSE.mp3";
constexpr const char* DECIDE_SE_PATH     = "Resource/Sound/Result/GameClear/DecisionSE.mp3";
constexpr const char* ENDTITLE_SE_PATH   = "Resource/Sound/Result/GameClear/EndTitleSE.mp3";

//-------------------------------------
// タイトルシーン初期化
//-------------------------------------
void SceneClear::Initialize(void)
{
    // メニュー選択
    m_SelectCursor = 0;
    m_isDecision = false;
    m_DecisionIndex = -1;
    inputCoolTime = 0;

    // フェードイン初期化
    m_TitleFading = true;    // フェードイン中か
    m_IsFadeOut = false;
    m_TitlaAlpha = 255.0f;  // 黒フェードの透明度（255→0）
    m_TitleFadeSpeed = 5.0f;    // フェード速度

    // 画像ロード
    m_GameClearHandle  = Master::resManager->GetImage("Resource/Image/Result/GameClear/GameClear.png"); // GameClearロゴ

    m_BackGroundHandle = Master::resManager->GetImage("Resource/Image/Result/GameClear/GameClear.jpg");    // 背景

    m_CursorHandle     = Master::resManager->GetImage("Resource/Image/Result/GameClear/Sword_Cursor.png");    // 剣カーソル

    m_ReturnTextHandle = Master::resManager->GetImage("Resource/Image/Result/GameClear/RetuenToTitleFont.png");  // ゲームStartのテキスト

    m_EndTextHandle    = Master::resManager->GetImage("Resource/Image/Result/GameClear/GameEnd_Font.png"); // ゲーム終了のテキスト

    // SEをロードする。
    SoundManager::Instance().LoadSE(CURSOR_SE_PATH);
    SoundManager::Instance().LoadSE(DECIDE_SE_PATH);
    SoundManager::Instance().LoadSE(ENDTITLE_SE_PATH);

    // BGMをロードする。
    SoundManager::Instance().LoadBGM(GAMECLEAR_BGM_PATH);
    // 音量設定
    SoundManager::Instance().SetBGMVolume(GAMECLEAR_BGM_PATH, 200);

    SoundManager::Instance().PlayBGM(GAMECLEAR_BGM_PATH, true);

    // メニュー画像を配列で管理
    m_MenuTextHandles[0] = m_ReturnTextHandle;
    m_MenuTextHandles[1] = m_EndTextHandle;

    m_MenuBlinkTime = 0.0f;

    m_CursorAnimTime = 0.0f;
}

//-------------------------------------
// 終了処理
//-------------------------------------
void SceneClear::Uninitialize(void)
{
    // 使用した画像を解放
    Master::resManager->UnloadImage(m_BackGroundHandle);
    Master::resManager->UnloadImage(m_GameClearHandle);
    Master::resManager->UnloadImage(m_CursorHandle);
    Master::resManager->UnloadImage(m_ReturnTextHandle);
    Master::resManager->UnloadImage(m_EndTextHandle);
}


//-------------------------------------
// 更新処理
//-------------------------------------
void SceneClear::Update(void)
{
    InputManager::Update();


    // フェードイン処理
    if (m_TitleFading)
    {
        if (m_IsFadeOut)
        {
            // フェードアウト（0 → 255）
            m_TitlaAlpha += m_TitleFadeSpeed;

            if (m_TitlaAlpha >= 255.0f)
            {
                m_TitlaAlpha = 255.0f;
                m_TitleFading = false;

                // フェードアウト完了後の処理
                if (m_DecisionIndex == 0)
                {
                    SoundManager::Instance().StopBGM();
                    Master::sceneManager->SetScene("TITLE");
                }
                else if (m_DecisionIndex == 1)
                {
                    // ゲーム終了
                    Effkseer_End();
                    DxLib_End();
                }
            }
        }
        else
        {
            // フェードイン（255 → 0）
            m_TitlaAlpha -= m_TitleFadeSpeed;

            if (m_TitlaAlpha <= 0.0f)
            {
                m_TitlaAlpha = 0.0f;
                m_TitleFading = false; // フェードイン完了
            }

            return;
        }
    }

    // 入力クールタイム
    if (inputCoolTime > 0)
    {
        inputCoolTime--;
    }

    // カーソルアニメ更新
    m_CursorAnimTime += 0.1f;

    // 点滅用タイマー更新
    m_MenuBlinkTime += 0.1f;

    if (inputCoolTime == 0)
    {
        if (InputManager::IsMenuUpDown())
        {
            m_SelectCursor--;

            // カーソル移動
            SoundManager::Instance().PlaySE(CURSOR_SE_PATH);

            if (m_SelectCursor < 0)
            {
                m_SelectCursor = 1;
            }

            inputCoolTime = 10; // 10フレーム入力を無効化
        }
        else if (InputManager::IsMenuDownDown())
        {
            m_SelectCursor++;

            // カーソル移動
            SoundManager::Instance().PlaySE(CURSOR_SE_PATH);

            if (m_SelectCursor > 1)
            {
                m_SelectCursor = 0;
            }

            inputCoolTime = 10;
        }
    }

    // 決定キー
    if (InputManager::IsMenuDecideDown())
    {


        m_isDecision = true;
        m_DecisionIndex = m_SelectCursor;

        if (m_DecisionIndex == 0)
        {
            // 決定SE（ゲーム継続）
            SoundManager::Instance().PlaySE(DECIDE_SE_PATH);
        }
        else if (m_DecisionIndex == 1)
        {
            // 決定SE（ゲーム終了）
            SoundManager::Instance().PlaySE(ENDTITLE_SE_PATH);
        }

        // フェードアウト開始
        m_IsFadeOut = true;
        m_TitleFading = true;
        m_TitlaAlpha = 0.0f;
    }
}


//-------------------------------------
// 後更新処理（タイトルでは特に無し）
//-------------------------------------
void SceneClear::LateUpdate(void)
{

}


//-------------------------------------
// 描画処理
//-------------------------------------
void SceneClear::Render(void)
{
    // 現在のウィンドウサイズ取得
    int screenW, screenH;
    GetWindowSize(&screenW, &screenH);

    // タイトル画面のみ描画を滑らかにする
    SetDrawMode(DX_DRAWMODE_ANISOTROPIC);


    ///--- 背景描画 ---///
    if (m_BackGroundHandle != -1 || m_GameClearHandle != -1)
    {
        DrawGraph(0, 0, m_BackGroundHandle, TRUE);
    }


    ///--- GameClearの描画 ---///
    if (m_GameClearHandle != -1)
    {
        // m_GameClearHandleが持つ画像のサイズを得る
        int CtextW, CtextH;
        GetGraphSize(m_GameClearHandle, &CtextW, &CtextH);

        // m_GameClearHandleの拡大率
        float CtextScale = 1.5f;

        // m_GameClearHandleの描画位置
        int centerX = screenW / 2;                      // 画面中央のX座標を求める
        int posY = static_cast<int>(screenH * 0.25f);    // 画面高さの30%位置

        // m_GameClearHandleを「中心座標指定」で描画　DrawRotaGraph(中心X, 中心Y, 拡大率, 回転角度, 画像, 透過)
        DrawRotaGraph(centerX, posY, CtextScale, 0.0, m_GameClearHandle, TRUE);
    }


    ///--- メニュー描画 ---///
    int centerX = screenW / 2;                      // 横中央
    int baseY = static_cast<int>(screenH * 0.6f);   // メニュー開始位置
    int spacing = 120;                              // 項目間隔

    for (int i = 0; i < 2; i++)
    {
        // 各メニューのY位置を計算
        int TextCenterY = baseY + i * spacing;

        // 選択中は少し拡大表示
        double baseScale = 1.25;
        double scale = (i == m_SelectCursor) ? 1.35 : baseScale;


        // 点滅（アルファ制御）
        int alpha = 255;

        if (i == m_SelectCursor)
        {
            // sin波で 150〜255 を往復
            alpha = static_cast<int>(200 + sinf(m_MenuBlinkTime) * 55);
        }

        // アルファブレンドを有効化し、透明度 alpha を設定する
        SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);

        // メニュー文字描画
        DrawRotaGraph(centerX, TextCenterY, scale, 0.0, m_MenuTextHandles[i], TRUE);

        // ブレンドモードを通常描画に戻す
        SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

        ///--- カーソル描画 ---///
        if (i == m_SelectCursor)
        {
            // カーソルを少し拡大表示
            double cursorScale = 1.3;

            // m_CursorHandleの元サイズを取得
            int cursorW, cursorH;
            GetGraphSize(m_CursorHandle, &cursorW, &cursorH);

            // 拡大後の描画サイズを計算
            int drawW = static_cast<int>(cursorW * cursorScale);
            int drawH = static_cast<int>(cursorH * cursorScale);

            // X座標設定（固定）
            int cursorX = centerX - 350;  // ← 好きな距離に調整


            // カーソルを上下にゆらすアニメーション(sin波で±3px 程度の揺れを作る)
            int offsetY = static_cast<int>(sinf(m_CursorAnimTime) * 3.0f);

            // Yは選択メニューの中央に合わせる
            int cursorY = TextCenterY - drawH / 2 + offsetY;

            // m_CursorHandleを拡大して描画
            DrawExtendGraph(cursorX, cursorY, cursorX + drawW, cursorY + drawH, m_CursorHandle, TRUE);
        }
    }

    ///--- フェードイン・フェードアウト処理 ---///
    if (m_TitleFading || m_IsFadeOut)
    {
        // 画面全体を覆う黒い矩形を、透明度 m_TitlaAlpha で描画する
        SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(m_TitlaAlpha));

        // 画面全体に黒い半透明の四角形を描画
        DrawBox(0, 0, screenW, screenH, GetColor(0, 0, 0), TRUE);

        // ブレンドモードを通常に戻す
        SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
    }

    // 描画モードを元に戻す
    SetDrawMode(DX_DRAWMODE_NEAREST);
}
