#include "SceneResult.h"
#include "SceneManager.h"
#include "ObjectManager.h"
#include "InputManager.h"
#include "DxLib.h"
#include "Master.h"

//-------------------------------------
// Resultシーン初期化
//-------------------------------------
void SceneResult::Initialize()
{
    // メニュー選択
    m_SelectCursor = 0;
    m_isDecision = false;
    inputCoolTime = 0;

    // メニュー項目
    m_items = { "TITLE", "QUIT" };
}

//-------------------------------------
// 終了処理
//-------------------------------------
void SceneResult::Uninitialize()
{
    // リソース解放など（特になければ空でOK）
}


//-------------------------------------
// 更新処理
//-------------------------------------
void SceneResult::Update()
{
    if (inputCoolTime > 0)
    {
        inputCoolTime--;
    }

    InputManager::Update();

    if (inputCoolTime == 0)
    {
        if (CheckHitKey(KEY_INPUT_W) || InputManager::CheckHitKeyDown(KEY_INPUT_UP))
        {
            m_SelectCursor--;
            if (m_SelectCursor < 0)
            {
                m_SelectCursor = static_cast<int>(m_items.size()) - 1;
            }
            inputCoolTime = 10;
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

    if (InputManager::CheckHitKeyDown(KEY_INPUT_RETURN) || InputManager::CheckHitKeyDown(KEY_INPUT_SPACE))
    {
        if (m_SelectCursor == 0)
        {
            m_isDecision = true;
            // タイトルへ戻る
            if (m_isDecision == true)
            {
                m_isDecision = false;
                Master::objectManager->ClearObjectsForce();
                Master::sceneManager->SetScene("TITLE");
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
void SceneResult::LateUpdate()
{

}



//-------------------------------------
// 描画処理
//-------------------------------------
void SceneResult::Render()
{
    SetBackgroundColor(0, 0, 100); // Result用の背景
    DrawString(600, 200, "RESULT", GetColor(255, 255, 255));

    // プレイ時間表示（mm:ss）
    {
        int totalSec = (int)Master::resultPlayTime;      // 小数切り捨て
        int minute = totalSec / 60;
        int second = totalSec % 60;

        char timeStr[64];
        sprintf_s(timeStr, "PLAY TIME : %02d:%02d", minute, second);

        DrawString(600, 250, timeStr, GetColor(255, 255, 0)); // 黄色で表示
    }

    // メニュー表示
    for (int i = 0; i < static_cast<int>(m_items.size()); i++)
    {
        int color = (i == m_SelectCursor) ? GetColor(255, 255, 0) : GetColor(255, 255, 255);
        DrawString(600, 300 + i * 60, m_items[i].c_str(), color);

        if (i == m_SelectCursor)
        {
            DrawString(550, 300 + i * 60, "→", GetColor(255, 255, 155));
        }
    }
}