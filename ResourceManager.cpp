
#include "ResourceManager.h"
#include <cassert>
#include "DxLib.h"


// 画像の読み込み
int ResourceManager::LoadImageFromFile(std::string name)
{
	//mapに名前が登録されていなかったら読み込む
	if (m_images.find(name) == m_images.end())
	{
		m_images[name] = LoadGraph(name.c_str());
	}

	//画像のハンドルを返す
	return m_images[name];
}

// 画像のハンドルを名前で取得する
int ResourceManager::GetImage(std::string name)
{
	if (m_images.find(name) == m_images.end())
	{
		/*assert(false);
		return -1;
	}*/

		int handle = LoadGraph(name.c_str());
		if (handle == -1)
		{
			// ファイルが存在しない、または読み込み失敗
			//printfDx("【ResourceManager】画像のロードに失敗しました: %s\n", name.c_str());
			return -1;
		}

		// 成功したら登録
		m_images[name] = handle;
		//printfDx("【ResourceManager】画像をロードしました: %s\n", name.c_str());
	}

	// 既に登録済みならそのハンドルを返す
	return m_images[name];
}


// 指定された名前の画像を解放する
void ResourceManager::UnloadImage(std::string name)
{
	auto it = m_images.find(name);

	//名前が見つからなかったら何もしない
	if (it == m_images.end())
		return;

	DeleteGraph((*it).second);

	m_images.erase(it);
}

// 指定されたハンドルの画像を解放する
void ResourceManager::UnloadImage(int handle)
{
	for (auto it = m_images.begin(); it != m_images.end(); it++) {
		if (it->second == handle)
		{
			DeleteGraph(it->second);
			it = m_images.erase(it);  // eraseの戻り値は次の要素のイテレータ
			break;
		}
	}
}

// すべての画像を解放する
void ResourceManager::Uninitialize(void)
{
	for (auto image : m_images)
		DeleteGraph(image.second);

	m_images.clear();
}
 