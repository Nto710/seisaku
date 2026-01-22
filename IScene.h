#pragma once

#include <vector>
#include "Object.h"

class IScene
{
protected:
	std::vector<GameObject*> m_objects;

public:
	IScene() = default;
	virtual ~IScene() = default;

	virtual void Initialize(void) = 0;
	virtual void Uninitialize(void) = 0;
	virtual void Update(void) = 0;
	virtual void LateUpdate(void) = 0;
	virtual void Render(void) = 0;
};

