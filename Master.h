#pragma once

#include "ObjectManager.h"
#include "SceneManager.h"
#include "ResourceManager.h"


class Master
{
public:
	static ObjectManager* objectManager;
	static SceneManager* sceneManager;
	static ResourceManager* resManager;
	 

	static float resultPlayTime;   // ゲーム中のプレイ時間（秒）
};
