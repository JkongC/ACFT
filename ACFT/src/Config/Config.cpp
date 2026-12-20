module Config;

import <string_view>;
import Image;
import Renderer;
import Log;

namespace ACFT::Config
{
	static inline bool CONFIG_LOCKED = false;
	
	static bool CanSet(std::string_view setter)
	{
		if (CONFIG_LOCKED)
		{
			::ACFT_LOG_WARN("[Config] {} ignored: configuration is locked; configure before Engine::Start().", setter);
			return false;
		}
		return true;
	}

	static inline RenderAPI RENDER_API = RenderAPI::OpenGL;

	static inline std::filesystem::path SHADER_PATH = "resources/shaders";

	static inline Image WINDOW_ICON{};
	static inline std::string WINDOW_NAME = "AnotherCraft";
	static inline int WINDOW_WIDTH = 1440;
	static inline int WINDOW_HEIGHT = 960;
	static inline UserAreaRect WINDOW_USER_AREA{};

	static inline bool USE_FPS_PROFILER = false;
	
	void LockConfig()
	{
		CONFIG_LOCKED = true;
	}
	
	bool SetRenderAPI(RenderAPI render_API)
	{
		if (!CanSet("SetRenderAPI")) return false;
		RENDER_API = render_API;
		return true;
	}

	RenderAPI GetRenderAPI()
	{
		return RENDER_API;
	}

	bool SetShaderPath(std::filesystem::path path)
	{
		if (!CanSet("SetShaderPath")) return false;
		SHADER_PATH = path;
		return true;
	}

	std::filesystem::path GetShaderPath()
	{
		return SHADER_PATH;
	}

	bool SetWindowIcon(std::filesystem::path icon)
	{
		if (!CanSet("SetWindowIcon")) return false;
		WINDOW_ICON.InitImage(icon);
		return true;
	}

	Image& GetWindowIcon()
	{
		return WINDOW_ICON;
	}

	bool SetWindowName(std::string name)
	{
		if (!CanSet("SetWindowName")) return false;
		WINDOW_NAME = name;
		return true;
	}

	std::string_view GetWindowName()
	{
		return WINDOW_NAME;
	}

	bool SetWindowSize(int width, int height)
	{
		if (!CanSet("SetWindowSize")) return false;
		WINDOW_WIDTH = width;
		WINDOW_HEIGHT = height;
		return true;
	}

	std::pair<int, int> GetWindowSize()
	{
		return { WINDOW_WIDTH, WINDOW_HEIGHT };
	}

	bool SetWindowUserArea(UserAreaRect user_area)
	{
		if (!CanSet("SetWindowUserArea")) return false;
		WINDOW_USER_AREA = user_area;
		return true;
	}

	UserAreaRect GetWindowUserArea()
	{
		return WINDOW_USER_AREA;
	}

	bool UseFPSProfiler(bool use)
	{
		if (!CanSet("UseFPSProfiler")) return false;
		USE_FPS_PROFILER = use;
		return true;
	}

	bool IsFPSProfilerUsed()
	{
		return USE_FPS_PROFILER;
	}
}
