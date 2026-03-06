#include "SceneLoading.h" 
#include "DxLib.h" 
#include "Master.h" 
#include "SceneManager.h" 
#include "SoundManager.h" 
#include "EffectManager.h" 
#include "CharaBase.h" 
#include "game_player.h"
#include "game_enemy.h" 
#include "game_filed.h"
#include <future> 
#include "FontManager.h"

//constexpr const char* TITLE_BGM_PATH = "Resource/Sound/Title/Title BGM.mp3";

//-------------------------------------------------- 
// 初期化 
// -------------------------------------------------- 
void SceneLoading::Initialize()
{
	//m_step = LoadStep::ANIMATION;
	m_isFadeOut = false;
	m_alpha = 0.0f;
	m_dotCount = 0;
	m_dotTimer = 0;
	m_swordAngle = 0.0f;
	m_swordRotateSpeed = 0.15f;

	// 通常回転速度 
	m_stopSword = false;
	m_finishSEPlayed = false;


	///--- Tips処理の初期化 ---///
	m_tips.clear();
	m_tipAlpha = 0;
	m_tipChangeTimer = 0;



	///--- ローディング背景関係 ---///

	// Loading用の軽い画像だけロード（先に） 
    m_loadingImage = Master::resManager->GetImage("Resource/Image/Loading/Loading_BackGround.png"); 

	// 剣画像（軽いもの）
	// m_swordHandle = Master::resManager->GetImage("Resource/Image/Loading/Sword.png");

	// Load完了SEのロード 
	SoundManager::Instance().LoadSE("Resource/Sound/Loading/LoadFinished.mp3");

	// 非同期ロード開始 
	//m_isLoaded = false; 
	// m_loadTask = std::async(std::launch::async, [this]() { AsyncLoad(); }); 
}
	
// -------------------------------------------------- 
// 非同期ロード本体 
// -------------------------------------------------- 
/*void SceneLoading::AsyncLoad()
{
	// Player生成・ロード 
	player = new Player();
	LoadPlayer();
	
	// Enemy生成・ロード
	enemy = new Enemy();
	LoadEnemy(); 
	
	// Field生成・ロード 
	field = new Field(); 
	LoadStage(); 
	
	// UI / サウンド / エフェクト
	LoadUI(); 
	LoadSounds(); 
	LoadEffects(); 
	
	// ロード完了フラグ
	m_isLoaded = true;
}*/ 


//-------------------------------------------------- 
// 終了処理 
// -------------------------------------------------- 
void SceneLoading::Uninitialize()
{
	Master::resManager->UnloadImage(m_loadingImage);
	Master::resManager->UnloadImage(m_swordHandle);
} 


//-------------------------------------------------- 
// 更新処理 
// --------------------------------------------------
void SceneLoading::Update()
{
	// 剣の回転更新 
	if (!m_stopSword)
	{
		m_swordAngle += m_swordRotateSpeed;
	}

	// ステップ別処理
	switch (m_step)
	{

	// Player関係
	case LoadStep::LOAD_PLAYER:
		LoadPlayer();
		m_step = LoadStep::LOAD_ENEMY;
		break;

	// Enemy関係
	case LoadStep::LOAD_ENEMY:
		LoadEnemy();
		m_step = LoadStep::LOAD_STAGE;
		break;

	// Stage関係
	case LoadStep::LOAD_STAGE:
		LoadStage();
		m_step = LoadStep::LOAD_IMAGE;
		break;

	// UI画像ロード 
	case LoadStep::LOAD_IMAGE:
		LoadUI();
		m_step = LoadStep::LOAD_SOUND;
		break;

	// 音声（SE・BGN）ロード 
	case LoadStep::LOAD_SOUND:
		LoadSounds();
		m_step = LoadStep::LOAD_EFFECT;
		break;

	// Effectロード
	case LoadStep::LOAD_EFFECT:
		LoadEffects();
		m_step = LoadStep::FINISH;
		break;

	// ロード完了 
	case LoadStep::FINISH:
		//if (!m_isFadeOut)
		//{
		//	m_isFadeOut = true;
		//
		//	// フェードアウト開始
		//	m_stopSword = true;
		//
		//	// 剣停止演出開始 
		//}
		 
		SoundManager::Instance().PlaySE("Resource/Sound/Loading/LoadFinished.mp3");

		// ゲームシーンへ
		Master::sceneManager->SetScene("GAME");
		break;
	}

		//// フェードアウト処理 
		//if (m_isFadeOut)
		//{
		//	// 剣を徐々に減速 
		//	if (m_swordRotateSpeed > 0.0f)
		//	{
		//		m_swordRotateSpeed -= 0.01f;

		//		if (m_swordRotateSpeed <= 0.0f)
		//		{
		//			m_swordRotateSpeed = 0.0f;

		//			if (!m_finishSEPlayed)
		//			{
		//				SoundManager::Instance().PlaySE("Resource/Sound/Loading/LoadFinished.mp3");
		//				m_finishSEPlayed = true;
		//			}

		//			// 角度をキレイに揃えたい場合 
		//			m_swordAngle = 0.0f;
		//		}
		//	}
		//	m_alpha += m_fadeSpeed;

		//	if (m_alpha >= 255.0f)
		//	{
		//		m_alpha = 255.0f;

		//		// ゲームシーンへ
		//		Master::sceneManager->SetScene("GAME");
		//	}
		//}

		//// 「Loading...」のドット演出
		//m_dotTimer++;
		//if (m_dotTimer > 20)
		//{
		//	m_dotTimer = 0;
		//	m_dotCount = (m_dotCount + 1) % 4;
		//}
}

void SceneLoading::LateUpdate()
{
	// 特に無し 
} 

//-------------------------------------------------- 
// 描画処理 
// -------------------------------------------------- 
void SceneLoading::Render()
{  
	///--- 画面サイズ取得 ---///
	int screenW, screenH;
	GetWindowSize(&screenW, &screenH);

	///--- Loading画像背景を描画 ---///
	if (m_loadingImage != -1)
	{
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 128); // 0〜255（128 = 半透明）
		DrawExtendGraph(0, 0, screenW, screenH, m_loadingImage, TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0); // 元に戻す
	}

	///--- 剣回転（常に表示）---///
	if (m_swordHandle != -1)
	{
		DrawRotaGraph(screenW / 2, screenH / 2, 0.25, m_swordAngle, m_swordHandle, TRUE);
	}

	///--- Now Loading...文字の描画 ---///

	// Fontの設定
	int LoadingFont = FontManager::GetInstance().GetFont("Arial", 52, 6);

	const char* text = "Now Loading...";

	// 描画する文字列の横幅を取得
	int textW = GetDrawStringWidthToHandle(text, strlen(text), LoadingFont);

	// フォントの高さを取得
	int textH = GetFontSizeToHandle(LoadingFont);

	// 端からの余白
	int margin = 20;

	// 右下に配置する座標を計算
	int posX = screenW - textW - margin;
	int posY = screenH - textH - margin;

	// Now Loading... の描画
	DrawStringToHandle(posX, posY, text, GetColor(255, 255, 255), LoadingFont);
	

	/*
	// Loading...文字 
	std::string text = "Loading";

	for (int i = 0; i < m_dotCount; i++) 
	{
		text += ".";
	}
	
	DrawString(600, 400, text.c_str(), GetColor(255, 255, 255));
	
	// フェードアウト 
	if (m_isFadeOut) 
	{ 
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(m_alpha));
		DrawBox(0, 0, 1280, 720, GetColor(0, 0, 0), TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0); 
	} 
	*/
}


//--------------------------------------------------
// Playerロード 
// ------------------------------------------------ 
void SceneLoading::LoadPlayer()
{
	auto* res = Master::resManager;

	//player = new Player();

	Player player;

	///--- プレイヤー用モデル・テクスチャのロード ---///

	// プレイヤー用専用テクスチャをロード 
	res->LoadImageFromFile("Resource/Player/skins-body.png");

	// 共通人型モデル（Player / Enemy 共用）
	player.CreateModel("Resource/Player/skins-body.png");

	///--- プレイヤー用アニメーションのロード---///
	player.PlayerAllAnim();

	///--- プレイヤー用SE / ボイスのロード ---/// 
	// 基本動作SE 
	SoundManager::Instance().LoadSE("Resource/Sound/GameMain/PlayerSE/PWalk.mp3");// WalkSE 
	SoundManager::Instance().LoadSE("Resource/Sound/GameMain/PlayerSE/PRun.mp3"); // RunSE 
	SoundManager::Instance().LoadSE("Resource/Sound/GameMain/PlayerSE/PJump_Up.mp3"); // JumpUpSE 
	SoundManager::Instance().LoadSE("Resource/Sound/GameMain/PlayerSE/PJump_Land.mp3"); // JumpLandingSE
	SoundManager::Instance().LoadSE("Resource/Sound/GameMain/PlayerSE/PStep.mp3"); // StepSE 
	SoundManager::Instance().LoadSE("Resource/Sound/GameMain/PlayerSE/PLockOn.mp3"); // LockOnSE 
	SoundManager::Instance().LoadSE("Resource/Sound/GameMain/PlayerSE/PLockOnChange.mp3"); // LockOnSE 

	SoundManager::Instance().SetSEVolume("Resource/Sound/GameMain/EnemySE/EWalk.mp3", 50);
	SoundManager::Instance().SetSEVolume("Resource/Sound/GameMain/EnemySE/ERun.mp3", 80);

	// 攻撃関係SE
	SoundManager::Instance().LoadSE("Resource/Sound/GameMain/PlayerSE/PRightAttack1.mp3"); // RightAttack1SE 
	SoundManager::Instance().LoadSE("Resource/Sound/GameMain/PlayerSE/PRightAttack2.mp3"); // RightAttack2SE 
	SoundManager::Instance().LoadSE("Resource/Sound/GameMain/PlayerSE/PRightAttack3.mp3"); // RightAttack3SE 
	SoundManager::Instance().LoadSE("Resource/Sound/GameMain/PlayerSE/PHeavyAttack1.mp3"); // HeavyAttack1SE 
	SoundManager::Instance().LoadSE("Resource/Sound/GameMain/PlayerSE/PHeavyAttack2.mp3"); // HeavyAttack2SE 
	SoundManager::Instance().LoadSE("Resource/Sound/GameMain/PlayerSE/PChargeAttack01.mp3"); // ChargeAttack01SE(風切り音) 
	SoundManager::Instance().LoadSE("Resource/Sound/GameMain/PlayerSE/PChargeAttack02.mp3"); // ChargeAttack02SE（剣振り） 
	SoundManager::Instance().LoadSE("Resource/Sound/GameMain/PlayerSE/PWideAttack.mp3"); // WideAttack 

	// 被攻撃SE
	SoundManager::Instance().LoadSE("Resource/Sound/GameMain/PlayerSE/PAttack_ByHit.mp3"); // AttackHitSE 
	SoundManager::Instance().LoadSE("Resource/Sound/GameMain/PlayerSE/PGuard_Assume.mp3"); // GuardAssumeSE(構え) 
	SoundManager::Instance().LoadSE("Resource/Sound/GameMain/PlayerSE/PGuard_Hit.mp3"); // GuardHitSE 
	SoundManager::Instance().LoadSE("Resource/Sound/GameMain/PlayerSE/PDead.mp3"); // DeadSE 

	///--- プレイヤー用エフェクトのロード ---/// 
	
	//攻撃関係エフェクト
	EffectManager::Instance().LoadEffect("Resource/Effect/SwordEffect/Basic/PRightAttack.efkefc");	// 弱攻撃エフェクト
	EffectManager::Instance().LoadEffect("Resource/Effect/SwordEffect/Basic/PHeavyAttack.efkefc");	// 強攻撃エフェクト
	EffectManager::Instance().LoadEffect("Resource/Effect/SwordEffect/Basic/PChargeAttack.efkefc"); // 突進攻撃（スキル1）エフェクト
	EffectManager::Instance().LoadEffect("Resource/Effect/SwordEffect/Basic/PWideAttack.efkefc");   // 広範囲攻撃（スキル２）エフェクト
    //EffectManager::Instance().LoadEffect("Resource/Effect/SwordEffect/Other/SonicBoom.efkefc");		// ソニックブームエフェクト（スキル1）

	// 被弾時エフェクト
	//EffectManager::Instance().LoadEffect("Resource/Effect/SwordEffect/Basic/PAttack_ByHit.efkefc");	// AttackHitエフェクト
	//EffectManager::Instance().LoadEffect("Resource/Effect/SwordEffect/Basic/PGuard_Hit.efkefc");	// PGuard_Hitエフェクト
	//EffectManager::Instance().LoadEffect("Resource/Effect/SwordEffect/Basic/PDead.efkefc");			// Deadエフェクト
}
	
//-------------------------------------------------- 
// Enemyロード 
// -------------------------------------------------- 
void SceneLoading::LoadEnemy()
{
	auto* res = Master::resManager;

	//enemy = new Enemy(); 

	///--- エネミーモデル・テクスチャのロード ---///

	// エネミー専用テクスチャをロード 
	res->LoadImageFromFile("Resource/Enemy/blood-knight.png");

	// 共通人型モデル（Player / Enemy 共用） 
	//enemy->CreateModel("Resource/Enemy/blood-knight.png");

	///--- エネミー用アニメーションのロード---/// 
	//enemy->PlayerAllAnim();

	///--- エネミー用SE / ボイスのロード ---/// 

	// 基本動作SE
	SoundManager::Instance().LoadSE("Resource/Sound/GameMain/EnemySE/EWalk.mp3");// WalkSE 
	SoundManager::Instance().SetSEVolume("Resource/Sound/GameMain/EnemySE/EWalk.mp3",130);

	SoundManager::Instance().LoadSE("Resource/Sound/GameMain/EnemySE/ERun.mp3"); // RunSE 
	SoundManager::Instance().SetSEVolume("Resource/Sound/GameMain/EnemySE/ERun.mp3", 130);

	// 攻撃関係SE
	SoundManager::Instance().LoadSE("Resource/Sound/GameMain/EnemySE/ENormalAttack1.mp3"); // NormalAttack1SE 
	SoundManager::Instance().LoadSE("Resource/Sound/GameMain/EnemySE/ENormalAttack2.mp3"); // NormalAttack2SE 
	SoundManager::Instance().LoadSE("Resource/Sound/GameMain/EnemySE/ENormalAttack3.mp3"); // NormalAttack3SE 

	// 被攻撃SE
	SoundManager::Instance().LoadSE("Resource/Sound/GameMain/EnemySE/ERightAttack_ByHit.mp3"); // RightAttack_ByHitSE 
	SoundManager::Instance().LoadSE("Resource/Sound/GameMain/EnemySE/EHeavyAttack_ByHit.mp3"); // HeavyAttack_ByHitE 
	SoundManager::Instance().LoadSE("Resource/Sound/GameMain/EnemySE/EDead.mp3"); // DeadSE 

	///--- エネミー用エフェクトのロード ---///
	// 斬撃・ヒット・回避など 

	//EffectManager::Instance().LoadEffect("Resource/Effect/SwordEffect/Basic/ENormalAttack.efkefc"); 
}

//-------------------------------------------------- 
// Stageロード 
//--------------------------------------------------
void SceneLoading::LoadStage() 
{ 
	//field = new Field(); 
	
	// Field固有初期化
	//field->Init();

	// CSVの読み込み
	//field->LoadFieldPlacementCSV("Resource/Field/MainStage/Obj_Placement.csv"); 
	
	// Field関係のモデルをロード 
	//field->FieldLoadModel(); 
	
	// FieldObject生成
	//field->FieldObjectCreate(); 
}


//-------------------------------------------------- 
// 画像ロード 
//-------------------------------------------------- 

void SceneLoading::LoadUI() 
{
	auto* res = Master::resManager; 
	
	// UI（GameScene用）
	res->LoadImageFromFile("Resource/Image/GameMain/Player_Icon.png"); 
	res->LoadImageFromFile("Resource/Image/GameMain/ChargeAttack_Icon.png");
	res->LoadImageFromFile("Resource/Image/GameMain/WideAttack_Icon.png"); 
	
	// ロックオンマーカー 
	res->LoadImageFromFile("Resource/Image/GameMain/TargetMarker.png"); 
	
	// HPゲージ（まだ）

} 

//-------------------------------------------------- 
// サウンドロード 
// -------------------------------------------------- 
void SceneLoading::LoadSounds()
{
	auto& sound = SoundManager::Instance();

	// ゲーム中のBGM 
	sound.LoadBGM("Resource/Sound/GameMain/BGM/Stage01_BGM.mp3"); 

	// 音量設定
	sound.SetBGMVolume("Resource/Sound/GameMain/BGM/Stage01_BGM.mp3", 100);

	// Player、Enemy以外のSE 
	//sound.LoadSE("順次追加"); 

	// スキル発動可能SEなど... 
}

//-------------------------------------------------- 
// Effectロード（将来拡張用）
// ------------------------------------------------- 
void SceneLoading::LoadEffects()
{
	// Effekseer等を使う場合ここで
	// EffectManager::Instance().Load("xxx.efk"); 
}