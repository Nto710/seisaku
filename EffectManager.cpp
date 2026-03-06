
#include "EffectManager.h"
#include "EffekseerForDXLib.h"
#include <cassert>

//------------------------------------------------------------
// シングルトン取得
//------------------------------------------------------------
EffectManager& EffectManager::Instance()
{
    static EffectManager instance;
    return instance;
}

//------------------------------------------------------------
// エフェクトのロード
// ・同じエフェクトは二重ロードしない
//------------------------------------------------------------
int EffectManager::LoadEffect(const std::string& path)
{
    // 既にロード済みならそれを返す
    auto it = m_effects.find(path);
    if (it != m_effects.end())
    {
        return it->second;
    }

    // Effekseerでエフェクトをロード
    int handle = LoadEffekseerEffect(path.c_str());

    if (handle == -1)
    {
        //printfDx("【EffectManager】エフェクトのロードに失敗: %s\n", path.c_str());
        return -1;
    }

    // 登録
    m_effects[path] = handle;

    //printfDx("【EffectManager】エフェクトをロード: %s\n", path.c_str());

    return handle;
}

//------------------------------------------------------------
// エフェクト再生
//------------------------------------------------------------
int EffectManager::PlayEffect(const std::string& path, const EffectParam& param)
{
    // エフェクトデータを取得
    int effectHandle = LoadEffect(path);
    if (effectHandle == -1)
    {
        return -1;
    }

    // 再生
    int playHandle = PlayEffekseer3DEffect(effectHandle);

    // 再生位置を設定
    SetPosPlayingEffekseer3DEffect(playHandle, param.pos.x, param.pos.y, param.pos.z);

    //
    SetRotationPlayingEffekseer3DEffect(playHandle, param.rot.x, param.rot.y, param.rot.z);

    // スケール設定（斬撃・爆発などで便利）
    SetScalePlayingEffekseer3DEffect(playHandle, param.scale.x, param.scale.y, param.scale.z);

    return playHandle;
}

//------------------------------------------------------------
// Effekseer更新（毎フレーム必須）
//------------------------------------------------------------
void EffectManager::Update()
{
    UpdateEffekseer3D();
}

//------------------------------------------------------------
// Effekseer描画（毎フレーム必須）
//------------------------------------------------------------
void EffectManager::Draw()
{
    DrawEffekseer3D();
}

//------------------------------------------------------------
// 全エフェクト解放（ゲーム終了時）
//------------------------------------------------------------
void EffectManager::Uninitialize()
{
    for (auto& effect : m_effects)
    {
        DeleteEffekseerEffect(effect.second);
    }

    m_effects.clear();

    //printfDx("【EffectManager】全エフェクト解放\n");
}

