#if defined(ACFT_PLATFORM_WINDOWS)
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#endif

#include "ACFTEngine.h"

using namespace ACFT;

class MinimalApp final : public Application
{
public:
	void Init() override
	{
		r_Renderer = Renderer::Get();
		r_Renderer->SetClearColor(0.08f, 0.10f, 0.14f, 1.0f);
		r_Renderer->EnableVSync();
	}

	void OnEvent(Ref<Event> event) override
	{
		auto* key = event->GetInfo<KeyInfo>();
		if (key && key->keycode == Keys::ESCAPE && key->action == InputAction::release)
		{
			Renderer::GetWindow()->MarkShouldClose();
		}
	}

	void OnUpdate(float) override {}

	void OnRender() override
	{
		r_Renderer->BeginScene();
		r_Renderer->EndScene();
	}

private:
	Ref<Renderer> r_Renderer;
};

#if defined(ACFT_PLATFORM_WINDOWS) && !defined(ACFT_ENABLE_LOG)
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
	ACFT::Config::SetWindowName("MinimalSandbox");
	ACFT::Config::SetWindowSize(800, 600);
	ACFT::Engine::BindApplication(ACFT::Application::Create<MinimalApp>());
	return ACFT::Engine::Start();
}
#else
int main(int argc, char** argv)
{
	ACFT::Config::SetWindowName("MinimalSandbox");
	ACFT::Config::SetWindowSize(800, 600);
	ACFT::Engine::BindApplication(ACFT::Application::Create<MinimalApp>());
	return ACFT::Engine::Start(argc, argv);
}
#endif
