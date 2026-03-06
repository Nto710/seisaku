#pragma once
#include "object.h"  // GameObjectを継承

class GameUI :public GameObject
{
private:
    // ゲージ描画系
    void DrawGauge(int x, int y, int w, int h, float rate, unsigned int col);
    void DrawSkillIconScaled(int x, int y, int handle, float timer, float timerMax, float scale);

  
    // UI表示位置
    int baseX;
    int baseY;

    float baseW;
    float baseH;

    // UIスケール 
    float m_scaleX;
    float m_scaleY;

    // ステータス情報（表示用）
    int m_currenthp;
    int m_maxHp;

    int m_currentsp;
    int m_maxSp;

    // UI画像
    int m_iconHandle = -1;          // プレイヤーアイコン
    int m_skillIcon[4] = { -1 };    // 各スキルアイコン
    int m_skillDiamondHandle = -1;  // 菱形フレーム


public:
    GameUI();
    ~GameUI();

    void Init() override;   // 初期化
    int Update() override;  // 更新
    void Draw() override;            // 描画
    void Uninit() override;

    // スキルクールタイム
    float m_skillTimer[4] = { 0 };
    float m_skillTimerMax[4] = { 1,1,1,1 };

    // 値を外部からセット（UIはステータスを書き換えない）
    void SetHP(int hp, int maxHp);
    void SetSP(int sp, int maxSp);
    void SetSkillCooldown(int index, float timer, float timerMax);
};
