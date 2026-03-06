#include "FontManager.h"
#include "DxLib.h"

FontManager& FontManager::GetInstance()
{
    static FontManager instance;
    return instance;
}

int FontManager::GetFont(
    const std::string& name,
    int size,
    int thickness,
    int fontType
)
{
    std::string key =
        name + "_" +
        std::to_string(size) + "_" +
        std::to_string(thickness);

    auto it = m_fonts.find(key);
    if (it != m_fonts.end())
        return it->second;

    int handle = CreateFontToHandle(
        name.c_str(),
        size,
        thickness,
        fontType
    );

    m_fonts[key] = handle;
    return handle;
}

void FontManager::Uninitialize()
{
    for (auto& f : m_fonts)
        DeleteFontToHandle(f.second);

    m_fonts.clear();
}
