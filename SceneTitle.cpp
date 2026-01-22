#include "SceneTitle.h"
#include "SceneManager.h"
#include "DxLib.h"
#include "Master.h"
#include "InputManager.h"



//-------------------------------------
// タイトルシーン初期化
//-------------------------------------
void SceneTitle::Initialize(void)
{
    // タイトル画面用の初期化（BGM再生などがあればここ）

	// メニュー選択
    m_SelectCursor = 0;
    m_isDecision = false;
    inputCoolTime = 0;

    // メニュー項目
    m_items = { "START", "QUIT" };
}

//-------------------------------------
// 終了処理
//-------------------------------------
void SceneTitle::Uninitialize(void)
{
    // 使用したリソースの開放など
}


//-------------------------------------
// 更新処理
//-------------------------------------
void SceneTitle::Update(void)
{
    InputManager::Update();

    // フェード中は操作不可
    if (m_TitleFading)
    {
        m_TitlaAlpha += m_TitleFadeSpeed;
        if (m_TitlaAlpha >= 255.0f)
        {
            m_TitlaAlpha = 255.0f;
            m_TitleFading = false;
            Master::sceneManager->SetScene("GAME"); // フェード完了でシーン遷移
        }
        return;
    }


    // 入力クールタイム
    if (inputCoolTime > 0)
    {
        inputCoolTime--;
    }

    if (inputCoolTime == 0)
    {
        if (InputManager::CheckHitKeyDown(KEY_INPUT_W) || InputManager::CheckHitKeyDown(KEY_INPUT_UP))
        {
            m_SelectCursor--;
            if (m_SelectCursor < 0)
            {
                m_SelectCursor = static_cast<int>(m_items.size()) - 1;
            }

            inputCoolTime = 10; // 10フレーム入力を無効化
        }
        else if (InputManager::CheckHitKeyDown(KEY_INPUT_S) || InputManager::CheckHitKeyDown(KEY_INPUT_DOWN))
        {
            m_SelectCursor++;

            if (m_SelectCursor >= static_cast<int>(m_items.size()))
            {
                m_SelectCursor = 0;
            }

            inputCoolTime = 10;
        }
    }

    // 決定キー
    if (InputManager::CheckHitKeyDown(KEY_INPUT_RETURN) || InputManager::CheckHitKeyDown(KEY_INPUT_SPACE))
    {
        if (m_SelectCursor == 0)
        {
            // ゲームスタート
            m_isDecision = true;

            if (m_isDecision == true)
            {
                m_isDecision = false;
                Master::sceneManager->SetScene("GAME");
            }
        }
        else if (m_SelectCursor == 1)
        {
            // ゲーム終了
            DxLib_End();
        }
    }
}


//-------------------------------------
// 後更新処理（タイトルでは特に無し）
//-------------------------------------
void SceneTitle::LateUpdate(void)
{

}


//-------------------------------------
// 描画処理
//-------------------------------------
void SceneTitle::Render(void)
{
    SetBackgroundColor(0, 150, 0);
    DrawString(600, 200, "Title", GetColor(255, 255, 255));
    
    // メニュー描画
    for (int i = 0; i < static_cast<int>(m_items.size()); i++)
    {
        int color = (i == m_SelectCursor) ? GetColor(255, 255, 0) : GetColor(255, 255, 255);
        DrawString(600, 300 + i * 60, m_items[i].c_str(), color);

        // カーソル表示
        if (i == m_SelectCursor)
        {
            DrawString(550, 300 + i * 60, "→", GetColor(255, 255, 155));
        }
    }
}

