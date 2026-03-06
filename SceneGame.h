#pragma once

#include "IScene.h"
#include "game_player.h"
#include "game_enemy.h"
#include "game_filed.h"
#include "Object.h"

#include <vector>


class SceneGame : public IScene
{
private:

	// LoadingScene から受け取る実体
	/*Player* m_player = nullptr;
	Enemy* m_enemy = nullptr;
	Field* m_field = nullptr;*/

	// シーン内管理オブジェクト
	std::vector<Enemy*>      m_enemies;

	int m_uiFont;   // UI用フォント

	// プレイ時間管理
	int   m_PlayTimerCount = 0;   // 開始時刻（GetNowCount）
	float playTime = 0.0f;        // 実プレイ時間（秒）
	bool ChengeResult = false;

public:
	SceneGame() = default;
	~SceneGame() = default;

	void Initialize(void) override;
	void Uninitialize(void) override;
	void Update(void) override;
	void LateUpdate(void) override;
	void Render(void) override;

	// LoadingScene からの注入用
	/*void SetPlayer(Player* player) { m_player = player; }
	void SetEnemy(Enemy* enemy) { m_enemy = enemy; }
	void SetField(Field* field) { m_field = field; }*/

	// ゲーム進行補助
	int AliveEnemyCount();



	void StartTimer();         // タイマー開始
	int  GetElapsedTime();     // 経過時間（秒）
	void DrawPlayTime();       // プレイ時間描画

};
