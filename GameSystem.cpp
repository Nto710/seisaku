
#include "GameSystem.h"
#include "DxLib.h"
#include "Master.h"
#include "SceneGame.h"
#include "SceneLoading.h"
#include "SceneTitle.h"
#include "SceneClear.h"
#include "SceneGameOver.h"
#include <stdlib.h>
#include <time.h>
#include <EffekseerForDXLib.h>


//Masterの各インスタンスの初期化
ObjectManager* Master::objectManager = nullptr;
SceneManager* Master::sceneManager = nullptr;
ResourceManager* Master::resManager = nullptr;

// ゲーム結果（プレイ時間）
float Master::resultPlayTime = 0.0f;

//------------------------------------------------------------------
// コンストラクタ／デストラクタ
//------------------------------------------------------------------
GameSystem::GameSystem()
{

}

GameSystem::~GameSystem()
{

}

//-------------------------------------------------------------------------------------
// ゲームシステム初期化処理(ゲーム開始時に一度だけ呼ばれる。)
// DxLib の初期化、ウィンドウ設定、各マネージャーの生成、シーン登録などを行う。
//--------------------------------------------------------------------------------------
bool GameSystem::Initialize()
{
	// 乱数初期化（ゲーム内ランダム処理用）
	srand((unsigned)time(NULL));

	//---------------------------
	// DxLib の基本設定
	//---------------------------
	ChangeWindowMode(TRUE);		 //ウィンドウモードに変更
	SetAlwaysRunFlag(TRUE);		 //常に実行状態にする
	SetWaitVSyncFlag(FALSE);	 //垂直同期を無効にする(描画の遅延防止)
	SetGraphMode(1920, 1080, 32); //ウィンドウサイズを設定

	//DXライブラリ初期化処理
	if (DxLib_Init() == -1)
	{
		return false;	// エラーが起きたら直ちに終了
	}

    // Effekseer初期化処理
	if (Effekseer_Init(8000) == -1)
	{
		return false;	// エラーが起きたら直ちに終了
	}

	Effekseer_Sync3DSetting();


	//描画先画面を裏画面(バックバッファ)に設定
	SetDrawScreen(DX_SCREEN_BACK);

	//----------------------------------------------------------
	// 各マネージャー生成(Masterの各インスタンスを作成する)
	//----------------------------------------------------------
	Master::objectManager = new ObjectManager();
	Master::sceneManager = new SceneManager();
	Master::resManager = new ResourceManager();

	//---------------------------------
	// シーン登録と初期シーン設定
	//---------------------------------
	
	//シーンマネージャーにシーンを追加する
	//void SceneTransition(void);
	IScene* titleScene = new SceneTitle();
	Master::sceneManager->AddScene("TITLE", titleScene);

    IScene* loadingScene = new SceneLoading();
	Master::sceneManager->AddScene("LOADING", loadingScene);

	IScene* gameScene = new SceneGame();				// ゲーム本編シーンを生成
	Master::sceneManager->AddScene("GAME", gameScene);	// シーンを登録

	IScene* gameclearScene = new SceneClear();				   // ゲームクリアシーンを生成
	Master::sceneManager->AddScene("GAMECLEAR", gameclearScene); // シーンを登録);

	IScene* gameoverScene = new SceneGameOver();				   // ゲームクリアシーンを生成
	Master::sceneManager->AddScene("GAMEOVER", gameoverScene); // シーンを登録);

	//初期実行シーンをセットする
	Master::sceneManager->SetScene("TITLE");
	Master::sceneManager->SceneTransition();// シーンの遷移を行う

	return true;
}


//---------------------------------------------------------------------------------------
// ゲーム終了処理 (ゲーム終了時に呼ばれ、メモリ解放やDxLib終了処理を行う)
//----------------------------------------------------------------------------------------
void GameSystem::UnInitialize()
{
	// 各マネージャーの終了処理
	Master::resManager->Uninitialize();
	Master::objectManager->ClearObjectsForce();
	Master::sceneManager->Uninitialize();

	//Masterの各インスタンスを解放する
	SAFE_DELETE(Master::resManager);
	SAFE_DELETE(Master::objectManager);
	SAFE_DELETE(Master::sceneManager);

	Effkseer_End();
	//DXライブラリ使用の終了処理
	DxLib_End();
}

//---------------------------------------------------------------------------------------
// ゲームメインループ
// メイン処理の核。60FPSを目安にゲームの更新・描画・シーン遷移を繰り返す。
//----------------------------------------------------------------------------------------
void GameSystem::GameLoop()
{
	// 時間管理用カウンタを取得
	LONGLONG currentTime = GetNowHiPerformanceCount();
	LONGLONG lastTime = currentTime;

	//---------------------------
	// メインループ
	//---------------------------
	while (ProcessMessage() == 0 && CheckHitKey(KEY_INPUT_ESCAPE) == 0)
	{
		currentTime = GetNowHiPerformanceCount();

		// 約60FPSごとに更新
		if ((currentTime - lastTime) > 1000000.0f / 60)
		{
			lastTime = currentTime;

			// 画面を初期化
			ClearDrawScreen();

			//---------------------------
			// シーンの更新・描画処理
			//---------------------------
			Master::sceneManager->Update();      // ロジック更新
			Master::sceneManager->LateUpdate();  // 後処理（位置補正など）
			Master::sceneManager->Render();      // 描画

			UpdateEffekseer3D();
			DrawEffekseer3D();

			// 裏画面の内容を表画面に映す
			ScreenFlip();

			//---------------------------
			// シーン切り替え処理
			//---------------------------
			
			//シーンの遷移が必要な場合は行う
			Master::sceneManager->SceneTransition();
		}
	}
}
