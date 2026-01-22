#include "DxlibBox.h"
#include "Master.h"

DxlibBox::DxlibBox()
{
	// 頂点配列とインデックス配列を0初期化
    ZeroMemory(vertex, sizeof(VERTEX3D) * 24);
    ZeroMemory(index, sizeof(short) * 36);

	// 基本状態を初期化
    pos = VGet(0.0f, 0.0f, 0.0f);
    rot = VGet(0.0f, 0.0f, 0.0f);
    scale = VGet(1.0f, 1.0f, 1.0f);
	offset = VGet(0.0f, 0.0f, 0.0f);
	parent = nullptr;
	graph = -1;

	// 単位行列で初期化
    CreateIdentityMatrix(&World);
}

DxlibBox::~DxlibBox()
{

}

void DxlibBox::Create(float Wigth, float height, float depth)// 幅、高さ。奥行き
{
	// 中心を基準とするため半分にする
	Wigth  /= 2;
	height /= 2;
	depth  /= 2;

	// ------ [正面] ------
//左上
	vertex[0].pos = VGet(-Wigth, height, -depth);	// 頂点座標
	vertex[0].norm = VGet(0.0f, 0.0f, -1.0f);			//  法線
	vertex[0].dif = GetColorU8(255, 255, 255, 255);
	vertex[0].u = 0.125f;
	vertex[0].v = 0.125f;

	// 右上
	vertex[1].pos = VGet(Wigth, height, -depth);
	vertex[1].norm = VGet(0.0f, 0.0f, -1.0f);
	vertex[1].dif = GetColorU8(255, 255, 255, 255);
	vertex[1].u = 0.25f;
	vertex[1].v = 0.125f;

	// 左下
	vertex[2].pos = VGet(-Wigth, -height, -depth);
	vertex[2].norm = VGet(0.0f, 0.0f, -1.0f);
	vertex[2].dif = GetColorU8(255, 255, 255, 255);
	vertex[2].u = 0.125f;
	vertex[2].v = 0.25f;


	// 右下
	vertex[3].pos = VGet(Wigth, -height, -depth);
	vertex[3].norm = VGet(0.0f, 0.0f, -1.0f);
	vertex[3].dif = GetColorU8(255, 255, 255, 255);
	vertex[3].u = 0.25f;
	vertex[3].v = 0.25f;


	// ------ [上面] ------
	//左上
	vertex[4].pos = VGet(-Wigth, height, depth);	// 頂点座標
	vertex[4].norm = VGet(0.0f, 1.0f, 0.0f);			//  法線
	vertex[4].dif = GetColorU8(255, 255, 255, 255);				// kurosetei 
	vertex[4].u = 0.125f;
	vertex[4].v = 0.0f;

	// 右上
	vertex[5].pos = VGet(Wigth, height, depth);
	vertex[5].norm = VGet(0.0f, 1.0f, 0.0f);
	vertex[5].dif = GetColorU8(255, 255, 255, 255);
	vertex[5].u = 0.25f;
	vertex[5].v = 0.0f;

	// 左下
	vertex[6].pos = VGet(-Wigth, height, -depth);
	vertex[6].norm = VGet(0.0f, 1.0f, 0.0f);
	vertex[6].dif = GetColorU8(255, 255, 255, 255);
	vertex[6].u = 0.125f;
	vertex[6].v = 0.125f;


	// 右下
	vertex[7].pos = VGet(Wigth, height, -depth);
	vertex[7].norm = VGet(0.0f ,1.0f, 0.0f);
	vertex[7].dif = GetColorU8(255, 255, 255, 255);
	vertex[7].u = 0.25f;
	vertex[7].v = 0.125;



	//------ [右面] ------
	//左上
	vertex[8].pos = VGet(Wigth, height, -depth);	// 頂点座標
	vertex[8].norm = VGet(1.0f, 0.0f, 0.0f);			//  法線
	vertex[8].dif = GetColorU8(255, 255, 255, 255);
	vertex[8].u = 0.25f;
	vertex[8].v = 0.125f;

	// 右上
	vertex[9].pos = VGet(Wigth, height, depth);
	vertex[9].norm = VGet(1.0f, .0f, 0.0f);
	vertex[9].dif = GetColorU8(255, 255, 255, 255);
	vertex[9].u = 0.375f;
	vertex[9].v = 0.125f;

	// 左下
	vertex[10].pos = VGet(Wigth, -height, -depth);
	vertex[10].norm = VGet(1.0f, 0.0f, 0.0f);
	vertex[10].dif = GetColorU8(255, 255, 255, 255);
	vertex[10].u = 0.25f;
	vertex[10].v = 0.25f;


	// 右下
	vertex[11].pos = VGet(Wigth, -height, depth);
	vertex[11].norm = VGet(1.0f, 0.0f, 0.0f);
	vertex[11].dif = GetColorU8(255, 255, 255, 255);
	vertex[11].u = 0.375f;
	vertex[11].v = 0.25;


	//----- [裏面] -----
	//左上
	vertex[12].pos = VGet(Wigth, height, depth);	// 頂点座標
	vertex[12].norm = VGet(0.0f, 0.0f, 1.0f);			//  法線
	vertex[12].dif = GetColorU8(255, 255, 255, 255);
	vertex[12].u = 0.375f;
	vertex[12].v = 0.125;

	// 右上
	vertex[13].pos = VGet(-Wigth, height, depth);
	vertex[13].norm = VGet(0.0f, 0.0f, 1.0f);
	vertex[13].dif = GetColorU8(255, 255, 255, 255);
	vertex[13].u = 0.5f;
	vertex[13].v = 0.125f;

	// 左下r
	vertex[14].pos = VGet(Wigth, -height, depth);
	vertex[14].norm = VGet(0.0f, 0.0f, 1.0f);
	vertex[14].dif = GetColorU8(255, 255, 255, 255);
	vertex[14].u = 0.375f;
	vertex[14].v = 0.25f;


	// 右下
	vertex[15].pos = VGet(-Wigth, -height, depth);
	vertex[15].norm = VGet(0.0f, 0.0f, 1.0f);
	vertex[15].dif = GetColorU8(255, 255, 255, 255);
	vertex[15].u = 0.5f;
	vertex[15].v = 0.25f;


	//----- [下面] -----
	//左上
	vertex[16].pos = VGet(Wigth, -height, depth);	// 頂点座標
	vertex[16].norm = VGet(0.0f, -1.0f, 0.0f);			//  法線
	vertex[16].dif = GetColorU8(255, 255, 255, 255);	// 白を設定
	vertex[16].u = 0.25f;
	vertex[16].v = 0;

	// 右上
	vertex[17].pos = VGet(-Wigth, -height, depth);
	vertex[17].norm = VGet(0.0f, -1.0f, 0.0f);
	vertex[17].dif = GetColorU8(255, 255, 255, 255);
	vertex[17].u = 0.375f;
	vertex[17].v = 0.0f;

	// 左下
	vertex[18].pos = VGet(Wigth, -height, -depth);
	vertex[18].norm = VGet(0.0f, -1.0f, 0.0f);
	vertex[18].dif = GetColorU8(255, 255, 255, 255);
	vertex[18].u = 0.25f;
	vertex[18].v = 0.125f;


	// 右下
	vertex[19].pos = VGet(-Wigth, -height, -depth);
	vertex[19].norm = VGet(0.0f, -1.0f, 0.0f);
	vertex[19].dif = GetColorU8(255, 255, 255, 255);
	vertex[19].u = 0.375f;
	vertex[19].v = 0.125f;


	//----- [左面] -----
	//左上
	vertex[20].pos = VGet(-Wigth, height, depth);	// 頂点座標
	vertex[20].norm = VGet(-1.0f, 0.0f, 0.0f);			//  法線
	vertex[20].dif = GetColorU8(255, 255, 255, 255);
	vertex[20].u = 0.0f;
	vertex[20].v = 0.125f;

	// 右上
	vertex[21].pos = VGet(-Wigth, height, -depth);
	vertex[21].norm = VGet(-1.0f, 0.0f, 0.0f);
	vertex[21].dif = GetColorU8(255, 255, 255, 255);
	vertex[21].u = 0.125f;
	vertex[21].v = 0.125f;

	// 左下
	vertex[22].pos = VGet(-Wigth, -height, depth);
	vertex[22].norm = VGet(-1.0f, 0.0f, 0.0f);
	vertex[22].dif = GetColorU8(255, 255, 255, 255);
	vertex[22].u = 0.0f;
	vertex[22].v = 0.25f;


	// 右下
	vertex[23].pos = VGet(-Wigth, -height, -depth);
	vertex[23].norm = VGet(-1.0f, 0.0f, 0.0f);
	vertex[23].dif = GetColorU8(255, 255, 255, 255);
	vertex[23].u = 0.125f;
	vertex[23].v = 0.25;


	for (int i = 0; i < 6; i++)
	{
		index[(i * 6) + 0] = 0 + (i * 4);
		index[(i * 6) + 1] = 1 + (i * 4);
		index[(i * 6) + 2] = 2 + (i * 4);
		index[(i * 6) + 3] = 1 + (i * 4);
		index[(i * 6) + 4] = 3 + (i * 4);
		index[(i * 6) + 5] = 2 + (i * 4);
	}
}


void DxlibBox::SetPos(float PosX, float PosY, float PosZ)
{
	pos = VGet(PosX, PosY, PosZ);
}

void DxlibBox::SetRot(float RotX, float RotY, float RotZ)
{
	rot = VGet(RotX, RotY, RotZ);
}

void DxlibBox::SetScale(float ScaleX, float ScaleY, float ScaleZ)
{
	scale = VGet(ScaleX, ScaleY, ScaleZ);
}

void DxlibBox::SetPos(VECTOR _pos)
{
	pos = _pos;
}

void DxlibBox::SetRot(VECTOR _rot)
{
	rot = _rot;
}

void DxlibBox::SetScale(VECTOR _scl)
{
	scale = _scl;
}



void DxlibBox::SetOffset(float offsetX, float offsetY, float offsetZ)
{
	offset = VGet(offsetX, offsetY, offsetZ);
}

void DxlibBox::SetParent(MATRIX* p)
{
	parent = p;
}


void DxlibBox::SetTexture(std::string texName)
{
	graph = Master::resManager->LoadImageFromFile(texName);
}


void DxlibBox::SetColor(int r, int g, int b, int a /*= 255*/)
{
	// GetColorU8 は DxLib の COLOR_U8 を返すので Create() と同じ方式で代入
	auto col = GetColorU8(r, g, b, a);

	for (int i = 0; i < 24; ++i)
	{
		vertex[i].dif = col;
	}
}


MATRIX* DxlibBox::GetMatrix(void)
{
	return &World;
}

void DxlibBox::Tranceform(void)
{
	// 単位行列で初期化
	CreateIdentityMatrix(&World);					

	// 各種行列を作成
	MATRIX mScale, mRotX, mRotY, mRotZ, mTrans, mOffset;
	CreateScalingMatrix(&mScale, scale.x, scale.y, scale.z);
	CreateRotationXMatrix(&mRotX, rot.x);	// X軸回転の行列を作成する
	CreateRotationYMatrix(&mRotY, rot.y);	// Y軸回転の行列を作成する
	CreateRotationZMatrix(&mRotZ, rot.z);	// Z軸回転の行列を作成する
	CreateTranslationMatrix(&mTrans, pos.x, pos.y, pos.z);// 移動行列を作成する
	CreateTranslationMatrix(&mOffset, offset.x, offset.y, offset.z);
	

	// ワールドマトリックスはscale→Rotate→Translationの順でかけて作成します。
	CreateMultiplyMatrix(&World, &World, &mScale);	

	// オフセット移動を反映する。
	CreateMultiplyMatrix(&World, &World, &mOffset);

	// 回転行列をかける場合はYawPitchRollで掛ける
	//						  Y	  X   Z
	CreateMultiplyMatrix(&World, &World, &mRotY);
	CreateMultiplyMatrix(&World, &World, &mRotX);
	CreateMultiplyMatrix(&World, &World, &mRotZ);
	CreateMultiplyMatrix(&World, &World, &mTrans);


	// 親行列が設定されている場合は最後に掛ける
	if (parent != nullptr)
	{
		CreateMultiplyMatrix(&World, &World, parent);
	}
}

void DxlibBox::Draw(void)
{

	VERTEX3D tempVertex[24] = {};
	for (int i = 0; i < 24; i++)
	{
		tempVertex[i] = vertex[i];					// 頂点情報をコピー
		tempVertex[i].pos = VTransform(tempVertex[i].pos, World);		// 頂点をワールド変換する。
		tempVertex[i].norm = VTransformSR(tempVertex[i].norm, World);	// 法線をワールド変換する
	}

	// テクスチャが設定されているか？
	if (graph != -1)
	{
		DrawPolygonIndexed3D(tempVertex, 24, index, 12, graph, TRUE);
	}
	else
	{
		DrawPolygonIndexed3D(tempVertex, 24, index, 12, DX_NONE_GRAPH, TRUE);// テクスチャなし
	}
}


// ワールド座標（位置）を取得する関数
VECTOR DxlibBox::GetWorldPos()
{
	// ワールド行列の「4行目（_41, _42, _43）」が平行移動成分なので
	// これをそのまま位置ベクトルとして返す
	VECTOR worldPos = VGet(World.m[3][0], World.m[3][1], World.m[3][2]);
	return worldPos;
}

//  ワールド回転を取得する関数
// 回転角をラジアンで取得します。
// ※ World行列から近似的にオイラー角を算出しています。
VECTOR DxlibBox::GetWorldRot()
{
	VECTOR rotEuler;

	// ワールド行列の方向ベクトルを抽出
	float sy = -World.m[2][0];
	float cy = sqrtf(World.m[0][0] * World.m[0][0] + World.m[1][0] * World.m[1][0]);

	// Y軸回転（Yaw）
	rotEuler.y = atan2f(World.m[0][2], World.m[2][2]);

	// X軸回転（Pitch）
	rotEuler.x = atan2f(sy, cy);

	// Z軸回転（Roll）
	rotEuler.z = atan2f(World.m[1][0], World.m[0][0]);

	return rotEuler;
}



void DxlibBox::SetUVFront(float u, float v, float uw, float vh)
{
	vertex[0].u = u;
	vertex[0].v = v;
	vertex[1].u = u + uw;
	vertex[1].v = v;
	vertex[2].u = u;
	vertex[2].v = v + vh;
	vertex[3].u = u + uw;
	vertex[3].v = v + vh;
}

void DxlibBox::SetUVBack(float u, float v, float uw, float vh)
{
	vertex[12].u = u;
	vertex[12].v = v;
	vertex[13].u = u + uw;
	vertex[13].v = v;
	vertex[14].u = u;
	vertex[14].v = v + vh;
	vertex[15].u = u + uw;
	vertex[15].v = v + vh;
}
void DxlibBox::SetUVUp(float u, float v, float uw, float vh)
{
	vertex[4].u = u;
	vertex[4].v = v;
	vertex[5].u = u + uw;
	vertex[5].v = v;
	vertex[6].u = u;
	vertex[6].v = v + vh;
	vertex[7].u = u + uw;
	vertex[7].v = v + vh;
}
void DxlibBox::SetUVBottom(float u, float v, float uw, float vh)
{
	vertex[16].u = u;
	vertex[16].v = v;
	vertex[17].u = u + uw;
	vertex[17].v = v;
	vertex[18].u = u;
	vertex[18].v = v + vh;
	vertex[19].u = u + uw;
	vertex[19].v = v + vh;
}

void DxlibBox::SetUVRight(float u, float v, float uw, float vh)
{
	vertex[8].u = u;
	vertex[8].v = v;
	vertex[9].u = u + uw;
	vertex[9].v = v;
	vertex[10].u = u;
	vertex[10].v = v + vh;
	vertex[11].u = u + uw;
	vertex[11].v = v + vh;

}



void DxlibBox::SetUVLeft(float u, float v, float uw, float vh)
{
	vertex[20].u = u;
	vertex[20].v = v;
	vertex[21].u = u + uw;
	vertex[21].v = v;
	vertex[22].u = u;
	vertex[22].v = v + vh;
	vertex[23].u = u + uw;
	vertex[23].v = v + vh;
}