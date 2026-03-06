#pragma once

#include "FSM.h"
#include "CharaBase.h"  
#include "game_UI.h"



enum PLAYER_STATE
{
	PLAYER_STATE_IDLE,			// ‘Ò‹@
	PLAYER_STATE_WALK,			// •à‚«
	PLAYER_STATE_RUN,			// ‘–‚è
	PLAYER_STATE_JUMPUP,		// ƒWƒƒƒ“ƒvã¸
	PLAYER_STATE_JUMPFALL,		// ƒWƒƒƒ“ƒv‰º~
	PLAYER_STATE_FORWARDSTEP,	// ‘O•û‰ñ”ğ	
	PLAYER_STATE_BACKSTEP,		// Œã•û‰ñ”ğ 
	PLAYER_STATE_RIGHTSTEP,		// ‰E•ûŒü‚É‰ñ”ğ 
	PLAYER_STATE_LEFTSTEP,		// ¶•ûŒü‚É‰ñ”ğ 
	PLAYER_STATE_GUARD,			// Œ•‚ÅƒK[ƒh‚·‚é(ó‚¯‚Ì‚à‚¢‚éH)
	PLAYER_STATE_LOCKON,		// ƒƒbƒNƒIƒ“
	PLAYER_STATE_RIGHTATTACK1,	// ‰EU‚è:ãUŒ‚‚P 
	PLAYER_STATE_RIGHTATTACK2,	// ¶U‚è:ãUŒ‚‚Q 
	PLAYER_STATE_RIGHTATTACK3,  // cU‚èFãUŒ‚3 
	PLAYER_STATE_HEAVYATTACK1,	// ‹­UŒ‚‚P		@ 
	PLAYER_STATE_HEAVYATTACK2,	// ‹­UŒ‚‚Q		   
	PLAYER_STATE_CHATGEATTACK,	// “ËiUŒ‚FƒXƒLƒ‹‚P
	PLAYER_STATE_WIDEATTACK,	// L”ÍˆÍUŒ‚FƒXƒLƒ‹‚Q 
	PLAYER_STATE_TAKEDAMAGE,	// ”íUŒ‚
	PLAYER_STATE_DEAD,			// €–S‚Ìˆ—

	PLAYER_STATE_NUM
};


//====================================
//  ƒAƒCƒhƒ‹ó‘Ô
//===================================
class PSIdle : public IState
{
public:
	void OnEnter(GameObject* parent) override;
	void OnExit(GameObject* parent) override;
	int Update(GameObject* parent) override;
};

//======================================
//•à‚«ó‘Ô
//====================================
class PSWalk : public IState
{
public:
	void OnEnter(GameObject* parent) override;
	void OnExit(GameObject* parent) override;
	int Update(GameObject* parent) override;
private:

	bool m_IsWalking = false;   // •à‚«ˆÚ“®’†‚©
    int m_WalkAnimFrame = 0;  // •à‚«ƒAƒjƒ[ƒVƒ‡ƒ“ƒtƒŒ[ƒ€ƒJƒEƒ“ƒg
};

//======================================
//‘–‚èó‘Ô
//====================================
class PSRun : public IState
{
public:
	void OnEnter(GameObject* parent) override;
	void OnExit(GameObject* parent) override;
	int Update(GameObject* parent) override;
private:

	bool IsRuninnng = false;
};


//====================================
//ƒWƒƒƒ“ƒvUPó‘Ô
//====================================
class PSJumpUp : public IState
{
public:
	void OnEnter(GameObject* parent) override;
	void OnExit(GameObject* parent) override;
	int Update(GameObject* parent) override;

private:

};

//====================================
//ƒWƒƒƒ“ƒvFalló‘Ô
//====================================
class PSJumpFall : public IState
{
public:
	void OnEnter(GameObject* parent) override;
	void OnExit(GameObject* parent) override;
	int Update(GameObject* parent) override;

private:

};

//====================================
//‘O•û‰ñ”ğó‘Ô
//====================================
class PSForwardStep : public IState
{
public:
	void OnEnter(GameObject* parent) override;
	void OnExit(GameObject* parent) override;
	int Update(GameObject* parent) override;

private:
	float m_CurrentAnimCount;
};


//====================================
//Œã•û‰ñ”ğó‘Ô
//====================================
class PSBackStep : public IState
{
public:
	void OnEnter(GameObject* parent) override;
	void OnExit(GameObject* parent) override;
	int Update(GameObject* parent) override;

private:
	float m_CurrentAnimCount;
		
	CharaBase* charabase;
};


//====================================
//‰¡‰ñ”ği‰Ejó‘Ô
//====================================
class PSRightStep : public IState
{
public:
	void OnEnter(GameObject* parent) override;
	void OnExit(GameObject* parent) override;
	int Update(GameObject* parent) override;

private:
	float m_CurrentAnimCount;
};


//====================================
//‰¡‰ñ”ği¶jó‘Ô
//====================================
class PSLeftStep : public IState
{
public:
	void OnEnter(GameObject* parent) override;
	void OnExit(GameObject* parent) override;
	int Update(GameObject* parent) override;

private:
	float m_CurrentAnimCount;
};

//======================================
//ƒK[ƒhó‘Ô
//====================================
class PSGuard : public IState
{
public:
	void OnEnter(GameObject* parent) override;
	void OnExit(GameObject* parent) override;
	int Update(GameObject* parent) override;
};

//====================================
//ƒƒbƒNƒIƒ“ó‘Ô
//====================================
class PSLockOn : public IState
{
public:
	void OnEnter(GameObject* parent) override;
	void OnExit(GameObject* parent) override;
	int Update(GameObject* parent) override;
private:
	// ó‘ÔŠÇ—
	FSM* m_fsm;

};


//====================================
//ãUŒ‚‚P(‰EU‚è)ó‘Ô
//====================================
class PSRightAttack1 : public IState
{
public:
	void OnEnter(GameObject* parent) override;
	void OnExit(GameObject* parent) override;
	int Update(GameObject* parent) override;;

private:
	float m_CurrentAnimCount;	// Œ»İ‚ÌƒAƒjƒ[ƒVƒ‡ƒ“ƒtƒŒ[ƒ€‚ÌƒJƒEƒ“ƒg

	bool isAttack1Pressed;
};


//====================================
//ãUŒ‚‚Q(¶U‚è)ó‘Ô
//====================================
class PSRightAttack2 : public IState
{
public:
	void OnEnter(GameObject* parent) override;
	void OnExit(GameObject* parent) override;
	int Update(GameObject* parent) override;

private:
	float m_CurrentAnimCount;

	bool isAttack2Pressed;
};


//====================================
//ãUŒ‚‚R(ca‚è)ó‘Ô
//====================================
class PSRightAttack3 : public IState
{
public:
	void OnEnter(GameObject* parent) override;
	void OnExit(GameObject* parent) override;
	int Update(GameObject* parent) override;

private:
	float m_CurrentAnimCount;
};


//====================================
//‹­UŒ‚‚Pó‘Ô
//====================================
class PSHeavyAttack1 : public IState
{
public:
	void OnEnter(GameObject* parent) override;
	void OnExit(GameObject* parent) override;
	int Update(GameObject* parent) override;

private:
	float m_CurrentAnimCount;

	bool isHeavyAttack1Pressed;
};


//====================================
//‹­UŒ‚2ó‘Ô
//====================================
class PSHeavyAttack2 : public IState
{
public:
	void OnEnter(GameObject* parent) override;
	void OnExit(GameObject* parent) override;
	int Update(GameObject* parent) override;

private:
	float m_CurrentAnimCount;
};


//====================================
//“ËiUŒ‚(ƒXƒLƒ‹‚P)ó‘Ô
//====================================
class PSChatgeAttack : public IState
{
public:
	void OnEnter(GameObject* parent) override;
	void OnExit(GameObject* parent) override;
	int  Update(GameObject* parent) override;

private:
	int cost = 20;

	int CoolDownTime = 100;

	int SkillColDown = 900;

	float m_CurrentAnimCount;

	bool m_isChargeMoving = false;

};


//====================================
//L”ÍˆÍUŒ‚(ƒXƒLƒ‹‚Q)ó‘Ô
//====================================
class PSWideAttack : public IState
{
public:
	void OnEnter(GameObject* parent) override;
	void OnExit(GameObject* parent) override;
	int Update(GameObject* parent) override;

private:
	int cost = 30;

	int CoolDownTime = 110;

	int SkillColDown = 1200;

	float m_CurrentAnimCount;

	bool m_isWideMoving = false;
};

/*
//====================================
//”íUŒ‚ó‘Ô
//====================================
class PSTakeDamage : public IState
{
public:
	void OnEnter(GameObject* parent) override;
	void OnExit(GameObject* parent) override;
	int Update(GameObject* parent) override;

private:
	float m_CurrentAnimCount;
};


//====================================
//€–Só‘Ô
//====================================
class PSDead: public IState
{
public:
	void OnEnter(GameObject* parent) override;
	void OnExit(GameObject* parent) override;
	int Update(GameObject* parent) override;
};
*/
//===============================================
//y‹¤’ÊŠÖ”zˆÚ“®ˆ—‚ğ‚Ü‚Æ‚ß‚½ŠÖ”
//===============================================
void PUpdateMove(GameObject* parent, float speed, bool requireDash);


//=====================================================
//y‹¤’ÊŠÖ”zƒƒbƒNƒIƒ“’†‚ÌˆÚ“®ˆ—‚ğ‚Ü‚Æ‚ß‚½ŠÖ”
//=====================================================
bool UpdateMoveLockOn(GameObject* parent, float speed, bool requireDash);

//=====================================================
//y‹¤’ÊŠÖ”z‰ñ”ğˆ—‚ğ‚Ü‚Æ‚ß‚½ŠÖ”
//=====================================================
int PUpdateAvoid(GameObject* parent, VECTOR inputDir, float speed);

