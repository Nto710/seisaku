#pragma once

#include "object.h"
#include "IState.h"
#include <map>

// デバッグ用！！
// 後で消して！
const std::string g_StateNames[static_cast<int>(10)] =
{
	"待機",
	"歩き",
	"走り",
	"ジャンプ上昇",
	"前方回避",
	"後方回避",
	"右方向に回避",
	"左方向に回避",
	"剣でガードする",
	"右振りアタック",
};


class FSM
{
private:
	int currentState;	//現在実行しているStateのID
	std::map<int, IState*> stateMap;//IDとStateの関連付け

public:
	FSM();
	virtual ~FSM();

	void RegisterState(const int id, IState* state);
	void SetCurrentState(const int id, GameObject* parent);

	// Player側で判定を呼ぶ。ゲッター
	int GetCurrentState() { return currentState; }

	void Update(GameObject* parent);
};
