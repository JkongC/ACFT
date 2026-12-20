module;

#include "Platform.h"

export module Config;

import <filesystem>;
import Image;
import Renderer;

namespace ACFT::Config
{	
	/* Notice that these configurations are static.
	* That is to say, they are only for initialization purpose.
	* Be cautious when you want to rely on them in runtime logic.
	* And, any valid modifications must be done before calling Engine::Start().
	* Setters return true when applied and false after LockConfig() (value unchanged;
	* a warning is logged when logging is compiled in).
	*/

	export ACFT_API void LockConfig();
	
	export ACFT_API bool SetRenderAPI(RenderAPI render_API);
	export ACFT_API RenderAPI GetRenderAPI();

	export ACFT_API bool SetShaderPath(std::filesystem::path path);
	export ACFT_API std::filesystem::path GetShaderPath();

	export ACFT_API bool SetWindowIcon(std::filesystem::path icon);
	export ACFT_API Image& GetWindowIcon();

	export ACFT_API bool SetWindowName(std::string name);
	export ACFT_API std::string_view GetWindowName();

	export ACFT_API bool SetWindowSize(int width, int height);
	export ACFT_API std::pair<int, int> GetWindowSize();

	export ACFT_API bool SetWindowUserArea(UserAreaRect user_area);
	export ACFT_API UserAreaRect GetWindowUserArea();
	
	export ACFT_API bool UseFPSProfiler(bool use);
	export ACFT_API bool IsFPSProfilerUsed();
}
