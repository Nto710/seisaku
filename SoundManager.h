#pragma once
#include <string>
#include <unordered_map>

class SoundManager
{
private:
    // コンストラクタ・デストラクタ
    SoundManager() = default;
    ~SoundManager() = default;

    SoundManager(const SoundManager&) = delete;
    SoundManager& operator=(const SoundManager&) = delete;


    // 効果音(SE)管理用(key = ファイルパス、value = サウンドハンドル)
    std::unordered_map<std::string, int> m_seHandles;

    // BGM管理用(key = ファイルパス、value = サウンドハンドル)
    std::unordered_map<std::string, int> m_bgmHandles;

    // 現在再生中のBGMハンドル
    int m_currentBGM = -1;

    int bgmVolume = 128;    //BGM音量（デフォルト半分）
    int seVolume = 180;  // SE音量（少し大きめ）

    std::unordered_map<std::string, int> m_bgmVolumes;
    std::unordered_map<std::string, int> m_seVolumes;
   
public:
    static SoundManager& Instance();

    ///--- SE関係 ---///
    void LoadSE(const std::string& path);   // SEをロードする
    void PlaySE(const std::string& path);   // SEを再生する
    void StopSE(const std::string& path);
    void SetSEVolume(const std::string& path, int volume);

    ///--- BGM関係 ---///
    void LoadBGM(const std::string& path);  // BGMをロードする
    void PlayBGM(const std::string& path, bool loop = true);     // BGMを再生する
    void StopBGM(); // 再生中のBGMを停止する
    void SetBGMVolume(const std::string& path, int volume);
   

    // 終了処理
    void Uninitialize();    // 全てのSE・BGMを解放する

};

