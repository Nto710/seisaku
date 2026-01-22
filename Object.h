#pragma once

#include "DxLib.h"
#include <string>
#include "Animator.h"
#include "AnimationClip.h"

//マクロ定義
#define SAFE_DELETE(p) if (p) { delete p; p = nullptr; }
#define SAFE_DELETE_ARRAY(p) if (p) { delete[] p; p = nullptr; }


class GameObject
{
protected:
	

	std::string m_tag;
	unsigned int m_layer;
	bool m_isActive;
	bool m_isDontDestroy;

	int m_team;
	VECTOR m_pos;
	VECTOR m_dir;
	VECTOR m_rot;
	float m_speed;
	Animator m_animator;

public:

	GameObject() = default;
	virtual ~GameObject() = default;

	virtual void UpdateMove() {}  

	void SetTag(const std::string& tag) { m_tag = tag; }
	void SetLayer(const unsigned int layer) { m_layer = layer; }
	void SetActive(const bool b) { m_isActive = b; }
	void SetDontDestroy(const bool b) { m_isDontDestroy = b; }

	void SetTeam(int t) { m_team = t; }
	void SetPos(const VECTOR& posiation) { m_pos = posiation; }
	void SetDir(const VECTOR& direction) { m_dir = direction; }
	void SetSpeed(const float spd) { m_speed = spd; }
	void SetRot(const VECTOR& rot) { m_rot = rot; }

	std::string GetTag(void) const { return m_tag; }
	unsigned int GetLayer(void) const { return m_layer; }
	bool IsActive(void) const { return m_isActive; }
	bool IsDontDestroy(void) const { return m_isDontDestroy; }

	int GetTeam(void) const { return m_team; }
	VECTOR GetPos(void) const { return m_pos; }
	VECTOR GetDir(void) const { return m_dir; }
	VECTOR GetRot(void) const { return m_rot; }
	float GetSpeed(void) const { return m_speed; }

	//　Animatorへのアクセス関数を追加
	Animator* GetAnimator() { return &m_animator; }

	virtual void Init(void) = 0;
	virtual void Uninit(void) = 0;
	virtual int Update(void) = 0;
	virtual void Draw(void) = 0;
};
