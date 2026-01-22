#pragma once

#include "IScene.h"
#include "game_player.h"
#include "game_enemy.h"

class SceneGame : public IScene
{
private:

	float m_PlayTimerCount;		// Play時間

	float playTime = 0.0f;

public:
	SceneGame() = default;
	~SceneGame() = default;

	void Initialize(void) override;
	void Uninitialize(void) override;
	void Update(void) override;
	void LateUpdate(void) override;
	void Render(void) override;

	int AliveEnemyCount();



	void StartTimer();         // タイマー開始
	int  GetElapsedTime();     // 経過時間（秒）
	void DrawPlayTime();       // プレイ時間描画

};
