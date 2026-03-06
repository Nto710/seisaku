#pragma once
#include "CharaBase.h"
#include "Model01.h"
#include "Dxlib.h"
#include <string>


enum class SwordType
{
    PlayerSword,
    EnemySword
};


class Weapon : public CharaBase
{
private:

    // 剣モデル構成
    DxlibBox m_swordHandle;       // 持ち手
    DxlibBox m_swordTsuba;        // 鍔
    DxlibBox m_swordBladeBase;    // 刃(根本)
    DxlibBox m_swordBladeMid;     // 刃(中間)
    DxlibBox m_swordBladeUpper;   // 刃(上部)
    DxlibBox m_swordBladeTip;     // 刃(先端)

    Model01  m_swordModel;    // モデル構造管理（= ModelGroup）

    VECTOR m_handpos;              // 現在の位置（プレイヤーの手に合わせる）
    VECTOR m_handrot;              // 現在の回転

public:
    // 剣の生成
    void CreateSword(SwordType type = SwordType::PlayerSword);

    // 剣の位置と回転を更新（手の位置に追従）
    void Update(MATRIX& larmMatrix);

    // 描画処理
    void Draw();

    // セッター
    void SetPos(const VECTOR& pos) { m_handpos = pos; }
    void SetRot(const VECTOR& rot) { m_handrot = rot; }

    // ゲッター
    VECTOR GetPos() const { return m_handpos; }
    VECTOR GetRot() const { return m_handrot; }
    DxlibBox* GetSwordHandle() { return &m_swordHandle; }   // Weapon 側：剣の根本を取得する getter

    // 当たり判定チェック（敵の位置・半径を渡して判定）
    bool CheckHitEnemy(VECTOR enemyPos, float enemyRadius);
 
    // Player から右腕にアタッチするためにモデル情報を取得できるようにする
    Model01* GetModel() { return &m_swordModel; }

    // 剣の先端位置取得
    VECTOR GetTipWorldPos();
};
