#include <DxLib.h>
#include <EffekseerForDXLib.h>
#include "Manager/InputManager.h"
#include "Manager/ResourceManager.h"
#include "Manager/SceneManager.h"
#include "Manager/EffekseerEffect.h"
#include "Audio/AudioManager.h"
#include "Manager/AppFlow.h"
#include "Application.h"

Application* Application::instance_ = nullptr;

const std::string Application::PATH_IMAGE = "Data/Image/";
const std::string Application::PATH_MODEL = "Data/Model/";
const std::string Application::PATH_EFFECT = "Data/Effect/";
const std::string Application::PATH_SHADER = "Data/Shader/";

void Application::CreateInstance(void)
{
	if (instance_ == nullptr)
	{
		instance_ = new Application();
	}
	instance_->Init();
}

Application& Application::GetInstance(void)
{
	return *instance_;
}

void Application::Init(void)
{

	// アプリケーションの初期設定
	SetWindowText("2416008 勝吉虹斗");

	// ウィンドウサイズ
	SetGraphMode(SCREEN_SIZE_X, SCREEN_SIZE_Y, 32);
	ChangeWindowMode(true);

	// DxLibの初期化
	SetUseDirect3DVersion(DX_DIRECT3D_11);
	isInitFail_ = false;
	SetWaitVSyncFlag(FALSE);

	if (DxLib_Init() == -1)
	{
		isInitFail_ = true;
		return;
	}

	// Effekseerの初期化
	if (!InitEffekseer())
	{
		MessageBoxA(NULL, "Effekseer_Init に失敗しました。DxLib と EffekseerForDXLib の版を確認してください。", "Error", MB_OK);
		isInitFail_ = true;
		return;
	}

	EffekseerEffect::CreateInstance();
	EffekseerEffect::GetInstance()->Init();

	AudioManager::CreateInstance();
	AudioManager::GetInstance()->Init();

	// キー制御初期化
	SetUseDirectInputFlag(true);
	InputManager::CreateInstance();

	// リソース管理初期化
	ResourceManager::CreateInstance();

	// シーン管理初期化
	SceneManager::CreateInstance();

}

void Application::Run(void)
{

	auto& inputManager = InputManager::GetInstance();
	auto& sceneManager = SceneManager::GetInstance();

	// ゲームループ
	while (ProcessMessage() == 0 && !AppFlow::IsQuitRequested())
	{
		inputManager.Update();
		sceneManager.Update();

		EffekseerEffect::GetInstance()->Update();

		sceneManager.Draw();

		//EffekseerEffect::GetInstance()->Draw();

		ScreenFlip();

		// 60fps に固定する
		static LONGLONG nextFrame = GetNowHiPerformanceCount();
		constexpr LONGLONG FRAME_US = 1000000 / 60;

		nextFrame += FRAME_US;


		const LONGLONG now = GetNowHiPerformanceCount();
		if (now > nextFrame + FRAME_US * 3)
		{
			nextFrame = now;
		}

		LONGLONG remain = nextFrame - GetNowHiPerformanceCount();
		if (remain > 2000)
		{
			Sleep(static_cast<DWORD>((remain - 2000) / 1000));
		}
		while (GetNowHiPerformanceCount() < nextFrame)
		{
		}
	}
}

void Application::Destroy(void)
{

	InputManager::GetInstance().Destroy();
	ResourceManager::GetInstance().Destroy();
	SceneManager::GetInstance().Destroy();

	EffekseerEffect::DeleteInstance();
	AudioManager::DeleteInstance();


	// Effekseerを終了する。
	Effkseer_End();

	// DxLib終了
	if (DxLib_End() == -1)
	{
		isReleaseFail_ = true;
	}

	delete instance_;
}

bool Application::IsInitFail(void) const
{
	return isInitFail_;
}

bool Application::IsReleaseFail(void) const
{
	return isReleaseFail_;
}

Application::Application(void)
{
	isInitFail_ = false;
	isReleaseFail_ = false;
}

bool Application::InitEffekseer(void)
{
	if (Effekseer_Init(8000) == -1)
	{
		OutputDebugStringA("[Effect] Effekseer_Init failed\n");
		return false;
	}

	SetChangeScreenModeGraphicsSystemResetFlag(FALSE);

	Effekseer_SetGraphicsDeviceLostCallbackFunctions();
	return true;
}
