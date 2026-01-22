#pragma once

#include "CharaBase.h"
#include "game_player.h"
#include "FSM.h"

class MainCamera : public CharaBase
{
private:
	FSM* m_fsm;
	float m_frame;

	Player* m_player;


public:
	MainCamera();
	~MainCamera();

	void Init() override;
	void Uninit() override;
	int Update() override;
	void Draw() override;

	VECTOR target;

	// ロックオン解除フラグ
	//bool m_releaseLockOn;

	//// TargetされたEnemyのほうにカメラを固定
	//void LockOnTargetCamera();

	//// ロックオン解除処理
	//void OutLockOnTarget(GameObject Obj);


	void SetFSM(FSM* fsm);
};
