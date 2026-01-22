#pragma once

#include <map>
#include <string>


class ResourceManager
{
private:
	std::map<std::string, int> m_images;

public:
	ResourceManager() = default;
	~ResourceManager() = default;

	int LoadImageFromFile(std::string name);
	int GetImage(std::string name);

	void UnloadImage(std::string name);
	void UnloadImage(int handle);
	void Uninitialize(void);
};
