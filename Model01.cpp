#include "Model01.h"

// コンストラクタ：マップ初期化
Model01::Model01() 
{
    m_boxMap.clear();
}

// デストラクタ：マップクリア
Model01::~Model01()
{
    Uninit();
}

// 当たり判定用のBoxモデルを追加（tag：登録名、 box：登録するDxlibBoxオブジェクト、
// 　　　　　　　parentName：親モデル名（空ならルート））
void Model01::AddModel(const std::string& tag, DxlibBox& box, const std::string& parentName)
{
    // 親Boxがある場合は親子付け
    if (!parentName.empty())
    {
        DxlibBox* tempbox = GetModel(parentName);

        if (tempbox != nullptr)
        {
            box.SetParent(tempbox->GetMatrix());
        }
    }

    // map<キー,要素>
    // mapはキーがなければ要素をpushback、キーが見つかれば要素を上書きする
    m_boxMap[tag] = box;
}

// 指定タグのモデルを取得
DxlibBox* Model01::GetModel(std::string tag)
{
    auto it = m_boxMap.find(tag);

    // タグで指定した用sが見つからないならnullptrを返す
    if (it == m_boxMap.end())
    {
       return nullptr;
    }

    // 要素のポインタを返す
    return &(it->second);
}

// 各モデルの変換行列を更新（親子付け反映）
DxlibBox* Model01::UpdateBoxTransform()
{
    for (auto& pair : m_boxMap)
    {
        pair.second.Tranceform();
    }

    return 0;
}


void Model01::SetParentMatrix(MATRIX& parentMat)
{
    //「m_swordHandle」を持つ（他の部位は親子関係で自動追従）
    DxlibBox* handle = GetModel("m_swordHandle");

    if (handle)
    {
        handle->SetParent(&parentMat);
    }
}

// 初期化処理
void Model01::Init(void)
{
    m_boxMap.clear();
}

// 終了条件
void Model01::Uninit(void)
{

    /*if (m_PModelHandle != -1)
    {
        MV1DeleteModel(m_PModelHandle);
        m_PModelHandle = -1;
    }*/

    m_boxMap.clear();
}


// 更新処理（毎フレーム呼び出し）
void Model01::Update(void)
{
    for (auto& box : m_boxMap)
    {
        (box.second).Tranceform();   // 親子付け
    }
  
}

// 描画処理
void Model01::Draw(void)
{
    for (auto& box : m_boxMap)
    {
        (box.second).Draw();
    }
}