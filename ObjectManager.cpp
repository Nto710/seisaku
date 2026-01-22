
#include "ObjectManager.h"
#include <algorithm>
#include <vector>

//オブジェクトの更新処理を行う
void ObjectManager::UpdateObjects()
{
	for (auto it = objList.begin(); it != objList.end(); )
	{
		//Update関数が-1を返した場合はオブジェクトを削除する
		if ((*it)->Update() == -1)
		{
			it = objList.erase(it);//削除した場合はイテレータを更新
		}
		else
		{
			it++;//削除しなかった場合は次のオブジェクトへ進む
		}
	}
}

//オブジェクトの描画処理を行う
void ObjectManager::RenderObjects()
{
	for (GameObject* obj : objList)
	{
		obj->Draw();
	}
}

//　タグで指定されたオブジェクトのリストを取得する
std::list<GameObject*> ObjectManager::GetObjectsByTag(std::string tag)
{
	std::list<GameObject*> objectsWithTag;

	for (GameObject* obj : objList)
	{
		if (obj->GetTag() == tag)
		{
			objectsWithTag.push_back(obj);
		}
	}

	return objectsWithTag;
}

GameObject* ObjectManager::GetObjectByTag(std::string tag)
{
	for (GameObject* obj : objList)
	{
		if (obj->GetTag() == tag)
		{
			return obj;
		}
	}

	return nullptr;
}

//オブジェクトをリストに追加する
void ObjectManager::AddObject(GameObject* obj)
{
	if (objList.empty())
	{
		objList.push_back(obj);
	}

	else
	{
		//レイヤー番号により挿入位置を決定する（昇順の挿入ソート）
		auto it = objList.begin();
		while (it != objList.end() && (*it)->GetLayer() < obj->GetLayer())
			it++;

		objList.insert(it, obj);
	}
}

//DontDestroyフラグが立っていないオブジェクトを削除する
void ObjectManager::ClearObjects()
{
	if (objList.empty())
	{
		return;
	}

	objList.remove_if([](GameObject* obj)
		{
			return (!obj->IsDontDestroy());
		});
}

//全てのオブジェクトを削除する	
void ObjectManager::ClearObjectsForce()
{
	for (auto obj : objList)
	{
		obj->Uninit();
		delete obj;
		obj = nullptr;
	}

	objList.clear();
}

//ポインタが同一のオブジェクトを削除する
void ObjectManager::RemoveObject(GameObject* obj)
{
	if (objList.empty())
	{
		return;
	}

	objList.remove_if([obj](GameObject* o)
		{
			return (o == obj);
		});
}

//指定されたタグのオブジェクトを削除する
void ObjectManager::RemoveObjectByTag(std::string tag)
{
	if (objList.empty())
	{
		return;
	}

	objList.remove_if([&tag](GameObject* obj)
		{
			return (obj->GetTag() == tag);
		});
}
