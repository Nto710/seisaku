#pragma once

#include "FSM.h"
#include  "CharaBase.h"  

enum ENEMY_STATE
{
	ENEMY_STATE_IDLE,			// ‘Ò‹@
	ENEMY_STATE_ALERT,			// Œ©“¦‚µŒx‰ú
	ENEMY_STATE_PATROL,			// „‰ñ
	ENEMY_STATE_CHASE,			// ’Ç]		
	ENEMY_STATE_NORMALATTACK1,	// ’ÊíUŒ‚1
	ENEMY_STATE_NORMALATTACK2,	// ’ÊíUŒ‚2
	ENEMY_STATE_NORMALATTACK3,	// ’ÊíUŒ‚3
	ENEMY_STATE_ATTACKREADY1,	// ’ÊíUŒ‚1‚Ì—\”õ“®ì
	ENEMY_STATE_ATTACKREADY2,   // ’ÊíUŒ‚2‚Ì—\”õ“®ì
	ENEMY_STATE_ATTACKREADY3,   // ’ÊíUŒ‚3‚Ì—\”õ“®ì
	ENEMY_STATE_COOLDOWN,		// ƒN[ƒ‹ƒ_ƒEƒ“

	ENEMY_STATE_NUM
};

//====================================
//  ƒAƒCƒhƒ‹ó‘Ô
//===================================
class ESIdle : public IState
{
public:
	void OnEnter(GameObject* parent) override;
	void OnExit(GameObject* parent) override;
	int Update(GameObject* parent) override;

};

//====================================
//  Œ©“¦‚µŒx‰úó‘Ô
//===================================
class ESAlert : public IState
{
public:
	void OnEnter(GameObject* parent) override;
	void OnExit(GameObject* parent) override;
	int Update(GameObject* parent) override;

};

//====================================
//  „‰ñó‘Ô
//===================================
class ESPatrol : public IState
{
public:
	void OnEnter(GameObject* parent) override;
	void OnExit(GameObject* parent) override;
	int Update(GameObject* parent) override;
};

//====================================
//  ’Ç]ó‘Ô
//===================================
class ESChase: public IState
{
public:
	void OnEnter(GameObject* parent) override;
	void OnExit(GameObject* parent) override;
	int Update(GameObject* parent) override;

private:
	float m_lostPlayerTimer;
	const float LOST_TIME = 60.0f; // 60ƒtƒŒ[ƒ€
};

//====================================
//  ’ÊíUŒ‚‚Pó‘Ô
//===================================
class ESNormalAttack1 : public IState
{
public:
	void OnEnter(GameObject* parent) override;
	void OnExit(GameObject* parent) override;
	int Update(GameObject* parent) override;
private:
	float m_CurrentAnimCount;
};


//====================================
//  ’ÊíUŒ‚‚Qó‘Ô
//===================================
class ESNormalAttack2 : public IState
{
public:
	void OnEnter(GameObject* parent) override;
	void OnExit(GameObject* parent) override;
	int Update(GameObject* parent) override;
private:
	float m_CurrentAnimCount;
};

//====================================
//  ’ÊíUŒ‚‚Ró‘Ô
//===================================
class ESNormalAttack3 : public IState
{
public:
	void OnEnter(GameObject* parent) override;
	void OnExit(GameObject* parent) override;
	int Update(GameObject* parent) override;
private:
	float m_CurrentAnimCount = 0;
};


//====================================
//  ’ÊíUŒ‚‚P—\”õ“®ìó‘Ô
//===================================
class ESAttackReady1 : public IState
{
public:
	void OnEnter(GameObject* parent) override;
	void OnExit(GameObject* parent) override;
	int Update(GameObject* parent) override;

};

//====================================
//  ’ÊíUŒ‚‚Q—\”õ“®ìó‘Ô
//===================================
class ESAttackReady2 : public IState
{
public:
	void OnEnter(GameObject* parent) override;
	void OnExit(GameObject* parent) override;
	int Update(GameObject* parent) override;

};


//====================================
//  ’ÊíUŒ‚‚R—\”õ“®ìó‘Ô
//===================================
class ESAttackReady3 : public IState
{
public:
	void OnEnter(GameObject* parent) override;
	void OnExit(GameObject* parent) override;
	int Update(GameObject* parent) override;

};

//====================================
// ƒN[ƒ‹ƒ_ƒEƒ“ó‘Ô
//===================================
class ESCoolDown : public IState
{
public:
	void OnEnter(GameObject* parent) override;
	void OnExit(GameObject* parent) override;
	int  Update(GameObject* parent) override;
};

// UŒ‚‚Ì‹¤’ÊŠÖ”
void UpdateMoveSkillEnemy(GameObject* parent, float moveAmount);