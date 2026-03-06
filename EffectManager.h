#pragma once
#include <string>
#include <unordered_map>
#include "DxLib.h"   // VECTOR 用（これはOK）

//------------------------------------------------------------
// Effekseer（エフェクト）専用管理クラス
// ・エフェクトのロード
// ・再生
// ・更新
// ・描画
// を一元管理する
//------------------------------------------------------------

struct EffectParam
{
    VECTOR pos = VGet(0, 0, 0);
    VECTOR rot = VGet(0, 0, 0);
    VECTOR scale = VGet(1, 1, 1);

    // Effekseer向け補正
    VECTOR rotOffset = VGet(0, 0, 0);
};

class EffectManager
{
public:
    // シングルトン取得
    static EffectManager& Instance();


    // エフェクトをロード（既にあれば再利用）
    int LoadEffect(const std::string& path);

    // エフェクトを再生
    // 戻り値：再生ハンドル（停止・操作したい場合に使う）
    int PlayEffect(const std::string& path, const EffectParam& param);

    // 更新(毎フレーム呼ぶ)
    void Update();

    //描画（ 毎フレーム呼ぶ）
    void Draw();

    // 全エフェクト解放（終了時）
    void Uninitialize();

private:
    // 外部から生成させない
    EffectManager() = default;
    ~EffectManager() = default;
    EffectManager(const EffectManager&) = delete;
    EffectManager& operator=(const EffectManager&) = delete;


    // エフェクトデータ管理
    // key   : ファイルパス
    // value : Effekseerエフェクトハンドル
    std::unordered_map<std::string, int> m_effects;
};

