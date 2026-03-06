#pragma once
#include "game_player.h"
#include "game_enemy.h"
#include "game_FieldObject.h"
#include <vector>
#include "DxLib.h"

// 前方宣言
class Player;
class Enemy;

class Field : public GameObject
{
private:
	
    ///--- Terrain ---///
	int m_FieldModelHandle;	// フィールドモデルのHandle
	int m_FieldColHandle;		// フィールドの当たり判定
	
	///--- SkyBox ---///
	int m_SkyBoxHandle;		// SkyBoxHandle

	// Player
	VECTOR PlayerPos;
	Player* player;

	Enemy* enemy;

	// 地面判定用
	float m_groundY;        // 地面の高さ（とりあえず固

	///--- FieldObjectの管理 ---///
	std::vector<FieldObject*> m_fieldObjects;

	std::vector<FieldObjectPlacement> m_placements;

	///--- デバッグ用 ---///
	mutable VECTOR m_dbgRayStart;
	mutable VECTOR m_dbgRayEnd;
	mutable int    m_dbgHitNum;
	mutable float  m_dbgBestY;
	mutable VECTOR m_fieldPos;
	VECTOR m_dbgColPos;
	int    m_dbgColPolyNum;
	bool   m_dbgCollReady;

	// SkyBoxの追従関数
	void UpdateSkyBox();

public:
	Field();
	~Field();

	///--- 基本関数 ---///
	void Init() override;
	void Uninit() override;
	int Update() override;
	void Draw() override;

	
	///--- Player注入 ---///
	void SetPlayer(Player* p); // 宣言のみ

	///--- Enemy注入 ---///
	void SetEnemy(Enemy* e);

	///--- FieldObject管理 ---///
	void AddFieldObject(FieldObject* obj);

	///--- 地面判定 ---///
	bool GetGroundHit(float x, float z, float startY, GroundHitInfo& outHit);

	///--- 壁判定 ---//
	bool CheckWallCollision(const VECTOR& playerPos, const VECTOR& moveDir, float checkDistance);

	///--- 坂判定 ---///
	bool CheckMoveUpSlope(const VECTOR& playerPos, const VECTOR& moveDir, float maxSlopeAngle);

	// 地面判定用（追加）
	float GetGroundHeight(float x, float z, float playerY);

	// Fieldモデルロード
	void FieldLoadModel();

	// CSV読み込み
	void LoadFieldPlacementCSV(const char* path);

    // FieldObject生成
	void FieldObjectCreate();

	const std::vector<FieldObject*>& GetFieldObjects() const
	{
		return m_fieldObjects;
	}
};


