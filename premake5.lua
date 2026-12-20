workspace "ACFT"
  configurations { "Dist", "Release", "Debug" }
  system "Windows"
  architecture "x64"
  cppdialect "C++23"
  systemversion "latest"

  startproject "Sandbox"

  outputdir = "%{cfg.buildcfg}-%{cfg.system}-%{cfg.architecture}"

  libdirs { "lib" }

  filter { "action:vs*" }
    buildoptions {
      "/utf-8"
    }

  filter { "system:Windows" }
    defines { "ACFT_PLATFORM_WINDOWS" }

  filter { "configurations:Debug" }
    defines { "NDEBUG", "ACFT_DEBUG", "ACFT_ENABLE_LOG" }
    optimize "Off"
  
  filter { "configurations:Release" }
    defines { "NDEBUG", "ACFT_ENABLE_LOG" }
    optimize "Speed"

  filter { "configurations:Dist" }
    defines { "NDEBUG" }
    optimize "Speed"
  
project "ACFT"
  kind "StaticLib"
  language "C++"
  location "ACFT"
  targetdir "bin"
  
  files {
    "%{prj.name}/src/**.ixx",
    "%{prj.name}/src/**.cpp",
    "%{prj.name}/src/**.h"
  }

  -- Frozen for this pass (see docs/reviews/2026-12-19-decisions.md).
  -- Keep the sources in place, but do not compile UI or Maths into ACFT.
  removefiles {
    "%{prj.name}/src/UI/**",
    "%{prj.name}/src/Maths/**"
  }

  targetdir ("bin/" .. outputdir .. "/%{prj.name}")
  objdir ("bin-int/" .. outputdir .. "/%{prj.name}")

  links {
    "opengl32",
    "glew32",
    "glfw3",
    "spdlog",
    "fmt"
  }

  includedirs {
    "ACFT/src",
    "ACFT/vendor",
    "ACFT/vendor/GL",
    "ACFT/vendor/GLFW",
    "ACFT/vendor/glm",
    "ACFT/vendor/entt/src"
  }

  filter { "files:ACFT/src/Config/Config-Thread.ixx" }
    defines { "ACFT_RENDER_THREAD" }

  filter { "toolset:msc*" }
    linkoptions { "/IGNORE:4006", "/IGNORE:4009" }


project "Sandbox"
  kind "ConsoleApp"
  language "C++"
  location "Sandbox"
  targetdir "bin"

  filter { "configurations:Dist" }
    kind "WindowedApp"
  filter {}

  files {
    "%{prj.name}/src/**.ixx",
    "%{prj.name}/src/**.cpp",
    "%{prj.name}/src/**.h"
  }

  includedirs {
    "ACFT/src",
    "ACFT/vendor",
    "ACFT/vendor/glm",
    "ACFT/vendor/entt/src",
  }

  targetdir ("bin/" .. outputdir .. "/%{prj.name}")
  objdir ("bin-int/" .. outputdir .. "/%{prj.name}")

  links { "ACFT" }
  
  postbuildcommands {
    "{COPYFILE} ../lib/*.dll %{cfg.targetdir}/",
    "{COPYDIR} resources/imgs/ %{cfg.targetdir}/resources/imgs/",
    "{COPYDIR} resources/shaders/ %{cfg.targetdir}/resources/shaders/"
  }

-- Minimal example for docs/creating-a-sandbox.md.
project "MinimalSandbox"
  kind "ConsoleApp"
  language "C++"
  location "MinimalSandbox"
  targetdir "bin"

  filter { "configurations:Dist" }
    kind "WindowedApp"
  filter {}

  files {
    "%{prj.name}/src/**.ixx",
    "%{prj.name}/src/**.cpp",
    "%{prj.name}/src/**.h"
  }

  includedirs {
    "ACFT/src",
    "ACFT/vendor",
    "ACFT/vendor/glm",
    "ACFT/vendor/entt/src",
  }

  targetdir ("bin/" .. outputdir .. "/%{prj.name}")
  objdir ("bin-int/" .. outputdir .. "/%{prj.name}")

  links { "ACFT" }
  postbuildcommands {
    "{COPYFILE} ../lib/*.dll %{cfg.targetdir}/",
    "if not exist \"%{cfg.targetdir}\\resources\\shaders\" mkdir \"%{cfg.targetdir}\\resources\\shaders\""
  }
