#include "SceneGame.h"
#include "Master.h"
#include "game_player.h"
#include "game_enemy.h"
#include "game_MainCamera.h"
#include "game_filed.h"
#include "game_UI.h"
#include "FSMFactory.h"
#include "SoundManager.h"
#include "FontManager.h"


// マップの範囲
constexpr float MAPMIN_X = -5000.0f;
constexpr float MAPMAX_X = 5000.0f;
constexpr float MAPMIN_Z = -5000.0f;
constexpr float MAPMAX_Z = 5000.0f;

// 出現させたい数
constexpr int ENEMY_SPAWN_COUNT = 5; 

void SceneGame::Initialize(void)
{	
	Player* player = nullptr; 
	Enemy* enemy = nullptr;
	DrawBox(0, 0, 1280, 720, GetColor(0, 0, 0), TRUE);

	//--------------------------------------------------------------
	//1P側プレイヤーのインスタンスを作成する
	//---------------------------------------------------------------
	{
		player = new Player();
		player->Init();
		player->SetLayer(1);
		player->SetTag("player");
		player->SetPos(VGet(0.0f, 1000.0f, 0.0f));
		player->SetDir(VGet(0.0f, 0.0f, 0.0f)); // 1P側の初期方向を設定
		player->SetSpeed(10.0f);
		player->SetTeam(1);
		player->SetActive(TRUE); //初期状態でアクティブ
		player->SetHitRadius(100.0f);
		player->SetFSM(FSMFactory::Create("Player", player));

		m_objects.push_back(player);
	}

	
	//--------------------------------------------------------------
	//Enemyのインスタンスを作成する
	//--------------------------------------------------------------
	for (int i = 0; i < ENEMY_SPAWN_COUNT; i++)
	{
		enemy = new Enemy();
		enemy->Init();
		enemy->SetLayer(2);
		enemy->SetTag("enemy");

		// ランダムな座標を設定
		float posX = MAPMIN_X + (rand() / (float)RAND_MAX) * (MAPMAX_X - MAPMIN_X);
		float posZ = MAPMIN_Z + (rand() / (float)RAND_MAX) * (MAPMAX_Z - MAPMIN_Z);
		float posY = 1000.0f; // 地面に合わせて必要ならRayCastで調整
		enemy->SetPos(VGet(posX, posY, posZ));

		// ランダム方向を設定（XZ平面）
		float angle = (rand() / (float)RAND_MAX) * 2.0f * DX_PI; // 0～360度
		VECTOR dir = VGet(cosf(angle), 0.0f, sinf(angle));       // 水平単位ベクトル
		enemy->SetDir(dir);
		//enemy->SetDir(VGet(0.0f, 0.0f, 0.0f)); // 1P側の初期方向を設定

		// その他の初期設定
		enemy->SetSpeed(10.0f);
		enemy->SetTeam(1);
		enemy->SetActive(TRUE); //初期状態でアクティブ
		enemy->SetFSM(FSMFactory::Create("Enemy", enemy));
		enemy->SetHitRadius(100.0f);
		enemy->SetPlayerPtr(player);
		m_objects.push_back(enemy);
		g_enemyList.push_back(enemy);
		m_enemies.push_back(enemy);   // ★ 保存
	}

	////Enemy2のインスタンスを作成する
	//{
	//	Enemy* enemy2;
	//	enemy2 = new Enemy();
	//	enemy2->Init();
	//	enemy2->SetLayer(2);
	//	enemy2->SetTag("enemy2");
	//	enemy2->SetPos(VGet(2000.0f, 0.0f, 1000.0f));
	//	enemy2->SetDir(VGet(0.0f, 0.0f, 0.0f)); // 1P側の初期方向を設定
	//	enemy2->SetSpeed(10.0f);
	//	enemy2->SetTeam(1);
	//	enemy2->SetActive(TRUE); //初期状態でアクティブ
	//	enemy2->SetFSM(FSMFactory::Create("Enemy", enemy2));
	//	enemy2->SetHitRadius(100.0f);
	//	enemy2->SetPlayerPtr(player);
	//	m_objects.push_back(enemy2);
	//	g_enemyList.push_back(enemy2);
	//}

	//---------------------------------------------
	//MainCameraのインスタンスを作成する
	//---------------------------------------------
	{
		MainCamera* obj;
		obj = new MainCamera();
		obj->Init();
		obj->SetLayer(99);
		obj->SetTag("camera");
		obj->SetPos(VGet(0.0f, 0.0f, 0.0f));
		obj->SetDir(VGet(1.0f, 0.0f, 0.0f)); // 1P側の初期方向を設定
		obj->SetSpeed(0.0f);
		obj->SetTeam(1);
		obj->SetActive(TRUE); //初期状態でアクティブ
		m_objects.push_back(obj);
	}

	//---------------------------------------------
	//Fieldのインスタンスを作成する
	//----------------------------------------------
	{
		Field* field = nullptr;
		field = new Field();

		// GameObject共通初期化
		field->SetPos(VGet(0.0f, 0.0f, 0.0f));
		field->SetDir(VGet(1.0f, 0.0f, 0.0f)); // 1P側の初期方向を設定
		field->SetSpeed(0.0f);
		field->SetLayer(0);
		field->SetTag("field");
		field->SetTeam(1);
		field->SetActive(TRUE); //初期状態でアクティブ
		
		// Field固有初期化
		field->Init();

		// Player / Enemy を Field に登録
		field->SetPlayer(player);  // ここでPlayerを注
		field->SetEnemy(enemy);    // ここでEnemyを注

		// Player / Enemy 側にも Field を注入
		player->SetField(field);

		for (Enemy* e : m_enemies)
		{
			e->SetField(field);
		}

		m_objects.push_back(field);
	}

	//---------------------------------------------
	// GameUI のインスタンス作成
	//---------------------------------------------
	{
		GameUI* ui;
		ui = new GameUI();
		ui->Init();  // 必要なら
		ui->SetLayer(200);   // 画面上に描くので一番上など
		ui->SetTag("ui");

		player->SetUI(ui);			// プレイヤーにUIを渡す
		m_objects.push_back(ui);	// オブジェクトとして登録
		
	}

	//---------------------------------------------
	// オブジェクトマネージャーに登録
	//---------------------------------------------

	Master::objectManager->ClearObjects();
	for (auto obj : m_objects)
	{
		if (obj->IsActive() == false)// オブジェクトが非アクティブなら登録しない
		{
			continue;
		}

		Master::objectManager->AddObject(obj); //オブジェクトの登録
	}

	// 既存の初期化処理
	StartTimer(); 

	playTime = 0.0f;

    // BGM再生
	SoundManager::Instance().PlayBGM("Resource/Sound/GameMain/BGM/Stage01_BGM.mp3");

	// UIフォント取得
	m_uiFont = FontManager::GetInstance().GetFont("Arial", 32, 3, DX_FONTTYPE_ANTIALIASING_EDGE);
}

// 生きているEnemyを取得
int SceneGame::AliveEnemyCount()
{
	int m_EnemyCount = 0;

	// Enemyの全敵リスト
	for (auto& enemy : g_enemyList)
	{
		// Enemyがいなかったら無視
		if (!enemy)
		{
			continue;
		}

		// 生存している敵を数える
		if (!enemy->IsDead())
		{
			m_EnemyCount++;
		}
	}

	return m_EnemyCount;
}

//----------------------------------------------------------------------------------------------
// ゲームタイマー関連の関数
//-------------------------------------------------------------------------------------------

// タイマー開始
void SceneGame::StartTimer()
{
	m_PlayTimerCount = GetNowCount();
}

// 経過時間（秒）
int  SceneGame::GetElapsedTime()
{
	int now = GetNowCount();

	return (now - m_PlayTimerCount) / 1000;
}

// プレイ時間描画
void SceneGame::DrawPlayTime()
{
	int elapsed = GetElapsedTime();
	int minutes = elapsed / 60;
	int seconds = elapsed % 60;

	//DrawFormatStringToHandle(50, 80, GetColor(255, 255, 255), m_uiFont, "[ %02d:%02d ]", minutes, seconds);
}



void SceneGame::Uninitialize(void)
{
	// シーン内のオブジェクトを削除
	//for (auto obj : m_objects)
	//{
	//	SAFE_DELETE(obj);
	//}

	m_objects.clear(); // オブジェクトのクリア
	g_enemyList.clear();
	clsDx();

	SoundManager::Instance().StopBGM();
	Master::objectManager->ClearObjectsForce();
}



void SceneGame::Update(void)
{
	// プレイ時間の加算
	playTime += 1.0f / 60.0f;         // 60FPS前提
	Master::resultPlayTime = playTime; // リザルト用に常に更新

	// オブジェクトの更新処理を行う
	Master::objectManager->UpdateObjects();

	///--- Enemy 死亡完了チェック＆削除 ---///
	for (auto it = m_enemies.begin(); it != m_enemies.end(); )
	{
		Enemy* enemy = *it;

		if (!enemy)
		{
			it = m_enemies.erase(it);
			continue;
		}

		if (enemy->IsDeadFinished())
		{
			// ObjectManager から削除
			Master::objectManager->RemoveObject(enemy);

			// g_enemyList からも削除
			auto git = std::find(g_enemyList.begin(), g_enemyList.end(), enemy);
			if (git != g_enemyList.end())
			{
				g_enemyList.erase(git);
			}

			// enemies から削除
			it = m_enemies.erase(it);

			continue;
		}

		++it;
	}

	// フォントが正しく取得できているか確認
	if (m_uiFont != -1)
	{
		//残り敵数取得
		int aliveEnemy = AliveEnemyCount();

		// 経過時間計算
		int elapsed = GetElapsedTime();
		int minutes = elapsed / 60;
		int seconds = elapsed % 60;


		// 残り敵数描画（左上）
		//DrawFormatStringToHandle(40, 40, GetColor(255, 255, 255), m_uiFont, "Alive Enemy: %d", aliveEnemy);

		// 経過時間の描画を関数化
		DrawPlayTime();

		// 生きているEnemyを取得 
		int AliveEnemy = AliveEnemyCount();

		///--- 敵が0体ならクリア処理 ---///
		if (aliveEnemy == 0)
		{
			Master::resultPlayTime = playTime;

			SoundManager::Instance().PlayBGM("Resource/Sound/GameMain/OtherSE/StageClearSE.mp3");

			Master::sceneManager->SetScene("GAMECLEAR");
		}
	}
}


void SceneGame::LateUpdate(void)
{

	/////////////ここで最終的にPosを上書きしている。
	////座標更新
	//for (auto obj : Master::objectManager->GetObjectList())
	//{
	//	obj->SetPos(VAdd(obj->GetPos(), VScale(obj->GetDir(), obj->GetSpeed())));
	//}

	// SceneGame は「移動量を渡すだけ」
	for (auto obj : Master::objectManager->GetObjectList())
	{
		if (!obj)
		{
			continue;
		}


		//だめーぞも取る
        VECTOR pos = obj->GetPos();
		if (pos.y < -100)
		{
            pos.x = 0.0f;
            pos.z = 0.0f;
            pos.y = 1000.0f; // 一定以下ならリセット
		}

        obj->SetPos(pos);

		VECTOR move = VScale(obj->GetDir(), obj->GetSpeed());
		obj->UpdateMove();
	}
}


void SceneGame::Render(void)
{
	//3D

	// オブジェクトの描画処理を行う
	Master::objectManager->RenderObjects();

	//2D

	if (m_uiFont == -1)
	{
		return;
	}

	int aliveEnemy = AliveEnemyCount();

	int elapsed = GetElapsedTime();
	int minutes = elapsed / 60;
	int seconds = elapsed % 60;

	// 残り敵
	DrawFormatStringToHandle(30, 710, GetColor(255, 255, 255), m_uiFont, "Alive Enemy: %d", aliveEnemy);

	// 経過時間
	DrawFormatStringToHandle(1700, 40, GetColor(255, 255, 255), m_uiFont, "[ %02d:% 02d ]", minutes, seconds);
}

