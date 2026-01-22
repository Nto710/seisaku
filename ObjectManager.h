#pragma once


#include "Object.h"
#include <list>
#include <string>


class ObjectManager
{
private:
	std::list<GameObject*> objList;

public:
	ObjectManager() = default;
	~ObjectManager() = default;

	void UpdateObjects();
	void RenderObjects();

	std::list<GameObject*> GetObjectsByTag(std::string tag);
	GameObject* GetObjectByTag(std::string tag);
	std::list<GameObject*>& GetObjectList() { return objList; }

	void AddObject(GameObject* obj);
	void ClearObjects();
	void ClearObjectsForce();
	void RemoveObject(GameObject* obj);
	void RemoveObjectByTag(std::string tag);
};
