
#include "SceneGame.h"
#include "Master.h"
#include "game_player.h"
#include "game_enemy.h"
#include "game_MainCamera.h"
#include "game_filed.h"
#include "game_UI.h"
#include "FSMFactory.h"

std::vector<Enemy*> enemies;

void SceneGame::Initialize(void)
{
	Player* player = nullptr;
	Enemy* enemy = nullptr;

	//1P側プレイヤーのインスタンスを作成する
	{
		//Player* player;
		player = new Player();
		player->Init();
		player->SetLayer(1);
		player->SetTag("player");
		player->SetPos(VGet(0.0f, 1000.0f, 0.0f));
		player->SetDir(VGet(0.0f, 0.0f, 0.0f)); // 1P側の初期方向を設定
		player->SetSpeed(10.0f);
		player->SetTeam(1);
		player->SetActive(TRUE); //初期状態でアクティブ
		player->SetFSM(FSMFactory::Create("Player", player));
		player->SetHitRadius(100.0f);
		m_objects.push_back(player);
	}

	//Enemyのインスタンスを作成する
	for (int i = 0; i < 1 ; i++)
	{
		//Enemy* enemy;
		enemy = new Enemy();
		enemy->Init();
		enemy->SetLayer(2);
		enemy->SetTag("enemy");
		enemy->SetPos(VGet(1000.0f * i, 1000.0f, 1000.0f));
		enemy->SetDir(VGet(0.0f, 0.0f, 0.0f)); // 1P側の初期方向を設定
		enemy->SetSpeed(10.0f);
		enemy->SetTeam(1);
		enemy->SetActive(TRUE); //初期状態でアクティブ
		enemy->SetFSM(FSMFactory::Create("Enemy", enemy));
		enemy->SetHitRadius(100.0f);
		enemy->SetPlayerPtr(player);
		m_objects.push_back(enemy);
		g_enemyList.push_back(enemy);
		enemies.push_back(enemy);   // ★ 保存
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

	//MainCameraのインスタンスを作成する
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

	//Fieldのインスタンスを作成する
	{
		// Field生成
		Field* field;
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
		
		for (Enemy* e : enemies)
		{
			e->SetField(field);
		}

		m_objects.push_back(field);
	}

	// GameUI のインスタンス作成
	{
		GameUI* ui;
		ui = new GameUI();
		ui->Init();  // 必要なら
		ui->SetLayer(200);   // 画面上に描くので一番上など
		ui->SetTag("ui");

		player->SetUI(ui);			// プレイヤーにUIを渡す
		m_objects.push_back(ui);	// オブジェクトとして登録
		
	}



	// オブジェクトマネージャーに登録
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

	DrawFormatString(50, 80, GetColor(255, 255, 255),"TIME: %02d:%02d", minutes, seconds);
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

	Master::objectManager->ClearObjectsForce();
}



void SceneGame::Update(void)
{
	// プレイ時間の加算
	playTime += 1.0f / 60.0f;         // 60FPS前提
	Master::resultPlayTime = playTime; // リザルト用に常に更新
	
	// オブジェクトの更新処理を行う
	Master::objectManager->UpdateObjects();

	// 経過時間の描画を関数化
	DrawPlayTime();

	// 生きているEnemyを取得 
	int AliveEnemy = AliveEnemyCount();

	// 残り敵数を描画
	DrawFormatString(50, 50, GetColor(255, 255, 255),"残り敵数: %d", AliveEnemy);

	// 残りの敵が０引きになったらリザルトへ
	if (AliveEnemy == 0)
	{
		Master::resultPlayTime = playTime;  // ← 関数で取得

		Master::sceneManager->SetScene("RESULT");
	}
}


void SceneGame::LateUpdate(void)
{
	//フィールド判定
	//for (auto obj : Master::objectManager->GetObjectList())
	//{
	//	if (obj->GetTag() == "fighter")
	//	{
	//		VECTOR pos = obj->GetPos();
	//		VECTOR dir = obj->GetDir();
	//		pos = VAdd(pos, VScale(dir, obj->GetSpeed())); // 位置を更新

	//		if (pos.x < (320.0f + 32.0f) || pos.x > (960.0f - 32.0f))
	//			dir.x = 0.0f; // X軸方向を0にする

	//		if (pos.y < (64.0f + 32.0f) || pos.y > (640.0f - 32.0f))
	//			dir.y = 0.0f; // Y軸方向を0にする

	//		obj->SetDir(dir); // 方向を更新
	//	}
	//}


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

		VECTOR move = VScale(obj->GetDir(), obj->GetSpeed());
		obj->UpdateMove();
	}
}


void SceneGame::Render(void)
{
	// オブジェクトの描画処理を行う
	Master::objectManager->RenderObjects();
}

