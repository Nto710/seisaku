#pragma once
#include <string>
#include <future>
#include "IScene.h"

 // ロード段階
enum class LoadStep
{
    ANIMATION,
    LOAD_PLAYER,
    LOAD_ENEMY,
    LOAD_STAGE,
    LOAD_IMAGE,
    LOAD_SOUND,
    LOAD_EFFECT,
    FINISH
};

/// Tips用構造体
struct TipData
{
    std::string text;
    int imageHandle;
};

// 前方宣言 
class Enemy;
class Player;
class Field;

class SceneLoading : public IScene
{
private:
    // ロード管理
    LoadStep m_step = LoadStep::LOAD_PLAYER;
    
    // ロード対象
    Player* player;
    Enemy*  enemy;
    Field* field;

    // Tips表示関係
    std::vector<TipData> m_tips;
    int m_currentTip = 0;
    int m_tipAlpha;
    int m_tipChangeTimer;

    // 非同期タスク
    std::future<void> m_loadTask;
    bool m_isLoaded;

    // 剣演出
    int   m_swordHandle = -1;
    float m_swordAngle = 0.0f;
    int   m_animTimer;

    float m_swordRotateSpeed;   
    bool  m_stopSword;      


    // フェード
    bool  m_isFadeOut = false;
    float m_alpha = 0.0f;
    float m_fadeSpeed = 5.0f;
    bool m_finishSEPlayed;

    // 表示用
    int m_loadingImage = -1;
    int m_dotCount = 0;
    int m_dotTimer = 0;

private:
    // 非同期ロード処理
    void AsyncLoad();

    // 各ロード処理
    void LoadPlayer();
    void LoadEnemy();
    void LoadStage();
    void LoadUI();
    void LoadSounds();
    void LoadEffects();

public:
    SceneLoading() = default;
    ~SceneLoading() = default;

    void Initialize(void) override;
    void Uninitialize(void) override;

    void LateUpdate(void) override;
    void Update(void) override;
    void Render(void) override;
};

