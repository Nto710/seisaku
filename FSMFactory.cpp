
#include "FSMFactory.h"
#include "game_playerstate.h"
#include "game_enemystate.h"

FSM* FSMFactory::Create(const std::string& fsmType, GameObject* obj)
{
	FSM* fsm = nullptr;

	if (fsmType == "Player")
	{
		fsm = new FSM;
		fsm->RegisterState(PLAYER_STATE_IDLE,         new PSIdle());			// ‘Ò‹@
		fsm->RegisterState(PLAYER_STATE_WALK,         new PSWalk());			// •à‚«
		fsm->RegisterState(PLAYER_STATE_RUN,          new PSRun());				// ‘–‚è
		fsm->RegisterState(PLAYER_STATE_JUMPUP,       new PSJumpUp());			// ƒWƒƒƒ“ƒvã¸
		fsm->RegisterState(PLAYER_STATE_JUMPFALL,     new PSJumpFall());		// ƒWƒƒƒ“ƒv‰º~
		fsm->RegisterState(PLAYER_STATE_FORWARDSTEP,  new PSForwardStep());		// ‘O•û‰ñ”ğ
		fsm->RegisterState(PLAYER_STATE_BACKSTEP,     new PSBackStep());		// Œã•û‰ñ”ğ
		fsm->RegisterState(PLAYER_STATE_RIGHTSTEP,    new PSRightStep());		// ‰¡‰ñ”ği‰Ej
		fsm->RegisterState(PLAYER_STATE_LEFTSTEP,     new PSLeftStep());		// ‰¡‰ñ”ği¶j
		fsm->RegisterState(PLAYER_STATE_GUARD,        new PSGuard());			// ƒK[ƒh
		fsm->RegisterState(PLAYER_STATE_LOCKON,       new PSLockOn());			// ƒƒbƒNƒIƒ“
		fsm->RegisterState(PLAYER_STATE_RIGHTATTACK1, new PSRightAttack1());	// ãUŒ‚‚P
		fsm->RegisterState(PLAYER_STATE_RIGHTATTACK2, new PSRightAttack2());	// ãUŒ‚‚Q
		fsm->RegisterState(PLAYER_STATE_RIGHTATTACK3, new PSRightAttack3());	// ãUŒ‚‚R
		fsm->RegisterState(PLAYER_STATE_HEAVYATTACK1, new PSHeavyAttack1());	// ‹­UŒ‚‚P
		fsm->RegisterState(PLAYER_STATE_HEAVYATTACK2, new PSHeavyAttack2());	// ‹­UŒ‚‚Q
		fsm->RegisterState(PLAYER_STATE_CHATGEATTACK, new PSChatgeAttack());	// ƒXƒLƒ‹‚P(“ËiUŒ‚)
		fsm->RegisterState(PLAYER_STATE_WIDEATTACK,   new PSWideAttack());		// ƒXƒLƒ‹‚Q(L”ÍˆÍUŒ‚)
		//fsm->RegisterState(PLAYER_STATE_TAKEDAMAGE,   new PSTakeDamage());		// ”íUŒ‚ó‘Ô
		//fsm->RegisterState(PLAYER_STATE_DEAD,         new PSDead());	    	// €–Só‘Ô

		fsm->SetCurrentState(PLAYER_STATE_IDLE, obj);						//‰ŠúState‚Ìİ’è
	}

	if (fsmType == "Enemy")
	{
		fsm = new FSM;
		fsm->RegisterState(ENEMY_STATE_IDLE,		  new ESIdle());		    // ‘Ò‹@
		fsm->RegisterState(ENEMY_STATE_ALERT,	      new ESAlert());		    // Œ©“¦‚µŒx‰ú
		fsm->RegisterState(ENEMY_STATE_PATROL,        new ESPatrol());		    // „‰ñ
		fsm->RegisterState(ENEMY_STATE_CHASE,		  new ESChase());		    // ’Ç]
		fsm->RegisterState(ENEMY_STATE_NORMALATTACK1, new ESNormalAttack1());	// ’ÊíUŒ‚‚P
		fsm->RegisterState(ENEMY_STATE_NORMALATTACK2, new ESNormalAttack2());	// ’ÊíUŒ‚‚Q
		fsm->RegisterState(ENEMY_STATE_NORMALATTACK3, new ESNormalAttack3());	// ’ÊíUŒ‚‚P
		fsm->RegisterState(ENEMY_STATE_ATTACKREADY1,  new ESAttackReady1());	// —\”õ“®ì1
		fsm->RegisterState(ENEMY_STATE_ATTACKREADY2,  new ESAttackReady2());	// —\”õ“®ì1
		fsm->RegisterState(ENEMY_STATE_ATTACKREADY3,  new ESAttackReady3());	// —\”õ“®ì1
		fsm->RegisterState(ENEMY_STATE_COOLDOWN,	  new ESCoolDown());		// ƒN[ƒ‹ƒ_ƒEƒ“

		fsm->SetCurrentState(PLAYER_STATE_IDLE, obj);						//‰ŠúState‚Ìİ’è
	}


	return fsm;
}
