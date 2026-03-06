#pragma once
#include <map>
#include <string>
#include <DxLib.h>

class FontManager
{
public:
    static FontManager& GetInstance();

    int GetFont(
        const std::string& name,
        int size,
        int thickness = 3,
        int fontType = DX_FONTTYPE_NORMAL
    );

    void Uninitialize();

private:
    std::map<std::string, int> m_fonts;
};

