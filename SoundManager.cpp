#include "SoundManager.h"
#include "DxLib.h"
#include <cassert>

// シングルトンインスタンス取得
SoundManager& SoundManager::Instance()
{
    static SoundManager instance;
    return instance;
}

//------------------------------------------------------------
//　 SE関係
//------------------------------------------------------------

// SEのロード
void SoundManager::LoadSE(const std::string& path)
{
    // すでに登録されているSEなら再ロードしない
    if (m_seHandles.find(path) != m_seHandles.end())
    {
        return;
    }

    // 効果音をロード
    int handle = LoadSoundMem(path.c_str());

    // ロード失敗チェック
    if (handle == -1)
    {
        printfDx("【SoundManager】SEロード失敗: %s\n", path.c_str());
        return;
    }

    // ロード成功したらマップに登録
    m_seHandles[path] = handle;

    // デフォルト音量（未設定時用）
    m_seVolumes[path] = 255;
}

// SEの再生
void SoundManager::PlaySE(const std::string& path)
{
    // 念のためロード（未ロードならここでロードされる）
    LoadSE(path);

    // 対応するハンドルを取得
    int handle = m_seHandles[path];
    
    // このSE専用の音量を使う
    int volume = seVolume;
    if (m_seVolumes.find(path) != m_seVolumes.end())
    {
        volume = m_seVolumes[path];
    }

    // SE音量設定
    ChangeVolumeSoundMem(volume, handle);

    // 効果音を再生（多重再生OK）
    PlaySoundMem(handle, DX_PLAYTYPE_BACK);
}

// SE停止
void SoundManager::StopSE(const std::string& path)
{
    auto it = m_seHandles.find(path);
    if (it != m_seHandles.end())
    {
        StopSoundMem(it->second);
        SetCurrentPositionSoundMem(0, it->second); // 先頭に戻す
    }
}

// SEの音量変更
void SoundManager::SetSEVolume(const std::string& path, int volume)
{ 
    // 念のためロード（未ロードならロードする）
    LoadSE(path);

    // 音量を 0～255 に制限
    if (volume < 0)
    {
        volume = 0;
    }
    if (volume > 255)
    {
        volume = 255;
    }

    m_seVolumes[path] = volume;
}

//------------------------------------------------------------
//　 BGM関係
//------------------------------------------------------------

// BGMのロード
void SoundManager::LoadBGM(const std::string& path)
{
    // すでに登録されているSEなら再ロードしない
    if (m_bgmHandles.find(path) != m_bgmHandles.end())
    {
        return;
    }

    // 効果音をロード
    int handle = LoadSoundMem(path.c_str());

    // ロード失敗チェック
    if (handle == -1)
    {
        printfDx("【SoundManager】SEロード失敗: %s\n", path.c_str());
        return;
    }

    // ロード成功したらマップに登録
    m_bgmHandles[path] = handle;
}

// BGMの再生
void SoundManager::PlayBGM(const std::string& path, bool loop)
{
    // 未ロードならロード
    LoadBGM(path);

    // すでに再生中のBGMがあれば停止
    if (m_currentBGM != -1)
    {
        StopSoundMem(m_currentBGM);
    }

    // 再生するBGMのハンドル取得
    int handle = m_bgmHandles[path];

    // パスごとの音量を適用
    int volume = bgmVolume; // デフォルト
    auto it = m_bgmVolumes.find(path);
    if (it != m_bgmVolumes.end())
    {
        volume = it->second;
    }
    ChangeVolumeSoundMem(volume, handle);

    // ループ or 単発で再生
    PlaySoundMem(
        handle,
        loop ? DX_PLAYTYPE_LOOP : DX_PLAYTYPE_BACK
    );

    // 現在再生中のBGMとして記録
    m_currentBGM = handle;
}

// BGM停止
void SoundManager::StopBGM()
{
    // 再生中BGMがある場合のみ停止
    if (m_currentBGM != -1)
    {
        StopSoundMem(m_currentBGM);
        m_currentBGM = -1;
    }
}

// BGMの音量変更
void SoundManager::SetBGMVolume(const std::string& path, int volume)
{
    int v = max(0, min(255, volume));
    m_bgmVolumes[path] = v;

    // もしそのBGMが今再生中なら即反映
    auto it = m_bgmHandles.find(path);

    if (it != m_bgmHandles.end())
    {
        if (m_currentBGM == it->second)
        {
            ChangeVolumeSoundMem(v, m_currentBGM);
        }
    }
}


// 解放処理(全てのSE・BGMを解放する)
void SoundManager::Uninitialize()
{
    // SEをすべて解放
    for (auto& se : m_seHandles)
    {
        DeleteSoundMem(se.second);
    }

    // BGMをすべて解放
    for (auto& bgm : m_bgmHandles)
    {
        DeleteSoundMem(bgm.second);
    }

    // 管理コンテナをクリア
    m_seHandles.clear();
    m_bgmHandles.clear();

    // 現在BGMをリセット
    m_currentBGM = -1;

    printfDx("【SoundManager】全サウンド解放\n");
}