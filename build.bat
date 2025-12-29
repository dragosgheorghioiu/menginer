@echo off
setlocal enabledelayedexpansion
if "%~1"=="" (
    echo Usage: build.bat [debug^|release]
    exit /b 1
)
if "%VULKAN_SDK%"=="" (
    echo ERROR: VULKAN_SDK environment variable not set
    echo Please install Vulkan SDK from https://vulkan.lunarg.com/
    exit /b 1
)
set BACKEND=win32
set GLFW_CMAKE_FLAGS=-DGLFW_BUILD_WIN32=ON -DGLFW_BUILD_WAYLAND=OFF -DGLFW_BUILD_X11=OFF

REM Determine configuration and set appropriate GLFW library path
if /i "%~1"=="debug" (
    set CONFIG=debug
    set GLFW_LIB=src\third_party\glfw\build\src\Debug\glfw3.lib
    set CMAKE_CONFIG=Debug
    set CFLAGS=/Od /Zi /W4 /WX /std:c17 /D_CRT_SECURE_NO_WARNINGS /D_GNU_SOURCE /MDd /fsanitize=address
    set LDFLAGS=/DEBUG /DYNAMICBASE /NXCOMPAT
) else if /i "%~1"=="release" (
    set CONFIG=release
    set GLFW_LIB=src\third_party\glfw\build\src\Release\glfw3.lib
    set CMAKE_CONFIG=Release
    set CFLAGS=/O2 /W4 /WX /std:c17 /D_CRT_SECURE_NO_WARNINGS /D_GNU_SOURCE /MD /DNDEBUG
    set LDFLAGS=/RELEASE /DYNAMICBASE /NXCOMPAT /OPT:REF /OPT:ICF
) else (
    echo Invalid argument: %~1
    echo Usage: build.bat [debug^|release]
    exit /b 1
)

set GLFW_LIBS=gdi32.lib user32.lib shell32.lib

if not exist "!GLFW_LIB!" (
    echo Building GLFW (static, %BACKEND%, !CMAKE_CONFIG!^)...
    set GLFW_DIR=src\third_party\glfw
    set BUILD_DIR=!GLFW_DIR!\build
    
    if not exist "!BUILD_DIR!" mkdir "!BUILD_DIR!"
    
    cmake -S "!GLFW_DIR!" -B "!BUILD_DIR!" ^
        -DCMAKE_BUILD_TYPE=!CMAKE_CONFIG! ^
        -DBUILD_SHARED_LIBS=OFF ^
        -DGLFW_BUILD_EXAMPLES=OFF ^
        -DGLFW_BUILD_TESTS=OFF ^
        -DGLFW_BUILD_DOCS=OFF ^
        -DCMAKE_POSITION_INDEPENDENT_CODE=ON ^
        %GLFW_CMAKE_FLAGS%
    
    cmake --build "!BUILD_DIR!" --config !CMAKE_CONFIG! --parallel
)

set CFLAGS=%CFLAGS% /I"%VULKAN_SDK%\Include" /Isrc\third_party\glfw\include

if not exist "bin\%CONFIG%" mkdir "bin\%CONFIG%"

REM Compile
echo Compiling menginer (%CONFIG%^)...
cl %CFLAGS% src\main.c ^
    "!GLFW_LIB!" ^
    %GLFW_LIBS% ^
    legacy_stdio_definitions.lib ^
    /Fe"bin\%CONFIG%\menginer.exe" ^
    /link %LDFLAGS%

if %ERRORLEVEL% neq 0 (
    echo Build failed!
    exit /b 1
)

