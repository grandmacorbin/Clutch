workspace "Clutch"
    architecture "x64"
    startproject "Sandbox"

    disablewarnings { "4251" }

    configurations
    {
        "Debug",
        "Release",
        "Dist"
    }

outputdir = "%{cfg.buildcfg}-%{cfg.system}-%{cfg.architecture}"
VULKAN_SDK = os.getenv("VULKAN_SDK")

IncludeDir = {}
IncludeDir["GLFW"] = "Clutch/vendor/glfw/include"
IncludeDir["VulkanSDK"] = "%{VULKAN_SDK}/Include"

include "Clutch/vendor/glfw"

project "Clutch"
    location "Clutch"
    kind "SharedLib"
    language "C++"

    targetdir ("bin/" .. outputdir .. "/%{prj.name}")
    objdir ("bin-int/" .. outputdir .. "/%{prj.name}")

    pchheader "ctpch.h"
    pchsource "Clutch/src/ctpch.cpp"

    files
    {
        "%{prj.name}/src/**.h",
        "%{prj.name}/src/**.cpp",
        "%{prj.name}/src/**.slang",
        "%{prj.name}/vendor/volk/volk.c",
        "%{prj.name}/vendor/volk/volk.h",
        "%{prj.name}/vendor/imgui/*.cpp",
        "%{prj.name}/vendor/imgui/*.h",
        "%{prj.name}/vendor/imgui/backends/imgui_impl_glfw.cpp",
        "%{prj.name}/vendor/imgui/backends/imgui_impl_glfw.h",
        "%{prj.name}/vendor/imgui/backends/imgui_impl_vulkan.cpp",
        "%{prj.name}/vendor/imgui/backends/imgui_impl_vulkan.h"
    }

    includedirs
    {
        "%{prj.name}/src",
        "%{prj.name}/vendor/spdlog/include",
        "%{prj.name}/vendor/volk",
        "%{prj.name}/vendor/glm",
        "%{prj.name}/vendor/imgui",
        "%{prj.name}/vendor/imgui/backends",
        "%{prj.name}/vendor/TinyObjLoader/",
        "%{prj.name}/vendor/stb",
        "%{prj.name}/vendor/cgltf",
        "%{IncludeDir.GLFW}",
        "%{IncludeDir.VulkanSDK}"
    }

    links
    {
        "GLFW",
    }

    filter "system:windows"
        cppdialect "C++20"
        staticruntime "Off"
        systemversion "latest"
        buildoptions "/utf-8"

        defines
        {
            "CT_PLATFORM_WINDOWS",
            "CT_BUILD_DLL",
            "IMGUI_IMPL_VULKAN_NO_PROTOTYPES",
            "IMGUI_IMPL_VULKAN_USE_VOLK"
        }

        postbuildcommands
        {
            ("{COPY} %{cfg.buildtarget.relpath} ../bin/" .. outputdir .. "/Sandbox")
        }

    filter "files:Clutch/vendor/volk/volk.c"
        enablepch "off"

    filter "files:Clutch/vendor/imgui/**.cpp"
        enablepch "off"
    filter {}

    filter "configurations:Debug"
        defines "CT_DEBUG"
        buildoptions "/MDd"
        symbols "On"
    
    filter "configurations:Release"
        defines "CT_RELEASE"
        buildoptions "/MD"
        optimize "On"

    filter "configurations:Dist"
        defines "CT_DIST"
        buildoptions "/MD"
        optimize "On"

    filter "files:**.slang"
        buildmessage "Compiling Shader %{file.relpath}"
        buildcommands
        {
            '"%{VULKAN_SDK}/Bin/slangc.exe" "%{file.relpath}" -o "%{cfg.targetdir}/shaders/%{file.basename}.spv"'
        }
        buildoutputs
        {
            "%{cfg.targetdir}/shaders/%{file.basename}.spv"
        }

    filter {}

project "Sandbox"
    location "Sandbox"
    kind "ConsoleApp"
    language "C++"

    targetdir ("bin/" .. outputdir .. "/%{prj.name}")
    objdir ("bin-int/" .. outputdir .. "/%{prj.name}")
    debugdir ("bin/" .. outputdir .. "/%{prj.name}")

    files
    {
        "%{prj.name}/src/**.h",
        "%{prj.name}/src/**.cpp"
    }

    includedirs
    {
        "Clutch/vendor/spdlog/include",
        "Clutch/vendor/glm",
        "Clutch/src",
        "%{IncludeDir.GLFW}"
    }

    links
    {
        "Clutch"
    }

    postbuildcommands
    {
        "{COPY} ../assets ../bin/" .. outputdir .. "/Sandbox/assets"
    }

    filter "system:windows"
        cppdialect "C++20"
        staticruntime "Off"
        systemversion "latest"
        buildoptions "/utf-8"

        defines
        {
            "CT_PLATFORM_WINDOWS",
            "FMT_HEADER_ONLY"
        }

    filter "configurations:Debug"
        defines "CT_DEBUG"
        buildoptions "/MDd"
        symbols "On"
    
    filter "configurations:Release"
        defines "CT_RELEASE"
        buildoptions "/MD"
        optimize "On"

    filter "configurations:Dist"
        defines "CT_DIST"
        buildoptions "/MD"
        optimize "On"