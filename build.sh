@echo off
setlocal EnableDelayedExpansion

goto :main

REM -------------------------
REM build glfw
REM -------------------------
:BuildGLFW
echo Building GLFW (static)...
set GLFW_DIR=src\third_party\glfw
set BUILD_DIR=%GLFW_DIR%\build

if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"

cmake -S "%GLFW_DIR%" -B "%BUILD_DIR%" ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DBUILD_SHARED_LIBS=OFF ^
    -DGLFW_BUILD_EXAMPLES=OFF ^
    -DGLFW_BUILD_TESTS=OFF ^
    -DGLFW_BUILD_DOCS=OFF ^
    -DCMAKE_MSVC_RUNTIME_LIBRARY="MultiThreaded$<$<CONFIG:Debug>:Debug>"

cmake --build "%BUILD_DIR%" --config Release
goto :eof

REM -------------------------
REM build shaderc
REM -------------------------
:BuildShaderC
echo Building shaderc...
set SHADERC_DIR=src\third_party\shaderc
set BUILD_DIR=%SHADERC_DIR%\build

if not exist "%SHADERC_DIR%\third_party\spirv-tools" (
    pushd "%SHADERC_DIR%"
    python utils\git-sync-deps
    popd
)

if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"

cmake -S "%SHADERC_DIR%" -B "%BUILD_DIR%" ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DSHADERC_SKIP_TESTS=ON ^
    -DSHADERC_SKIP_EXAMPLES=ON ^
    -DSHADERC_SKIP_COPYRIGHT_CHECK=ON ^
    -DSHADERC_ENABLE_WERROR_COMPILE=OFF ^
    -DBUILD_SHARED_LIBS=ON

cmake --build "%BUILD_DIR%" --config Release

REM Copy DLL to build directory
copy /Y "%BUILD_DIR%\libshaderc\Release\shaderc_shared.dll" "%MENG_BUILD_DIR%\" >nul
goto :eof

REM -------------------------
REM main
REM -------------------------
:main
if "%~1"=="" (
    echo Usage: build.bat [debug^|release]
    exit /b 1
)

if "%VULKAN_SDK%"=="" (
    echo ERROR: VULKAN_SDK environment variable not set
    echo Please install Vulkan SDK from https://vulkan.lunarg.com/
    exit /b 1
)

REM -------------------------
REM build deps
REM -------------------------
set MENG_BUILD_DIR=bin\%~1
if not exist "%MENG_BUILD_DIR%" mkdir "%MENG_BUILD_DIR%"

REM Statically link GLFW
set GLFW_LIB=src\third_party\glfw\build\src\Release\glfw3.lib
if not exist "%GLFW_LIB%" call :BuildGLFW

REM Dynamically link shaderc
set SHADERC_DLL=%MENG_BUILD_DIR%\shaderc_shared.dll
if not exist "%SHADERC_DLL%" call :BuildShaderC

REM -------------------------
REM compiler flags
REM -------------------------
set CL_COMMON_FLAGS=/nologo /W4 /FC /std:c17

if "%~1"=="debug" (
    set CL_FLAGS=%CL_COMMON_FLAGS% /Od /Zi /D_MENG_DEBUG_MODE
) else (
    set CL_FLAGS=%CL_COMMON_FLAGS% /O2
)

REM -------------------------
REM linker flags
REM -------------------------
set LINK_FLAGS=/link ^
    /LIBPATH:"%CD%\src\third_party\glfw\build\src\Release" ^
    /LIBPATH:"%CD%\src\third_party\shaderc\build\libshaderc\Release" ^
    glfw3.lib ^
    shaderc_shared.lib ^
    gdi32.lib ^
    user32.lib ^
    kernel32.lib ^
    winmm.lib ^
    shell32.lib

REM -------------------------
REM build engine
REM -------------------------
pushd "%MENG_BUILD_DIR%"

cl /I"%VULKAN_SDK%\Include" ^
    %CL_FLAGS% ^
    "%CD%\..\..\src\main.c" ^
    %LINK_FLAGS% ^
    /out:menginer.exe || (
    echo Build failed.
    popd
    exit /b 1
)

popd

echo Build complete: %MENG_BUILD_DIR%\menginer.exe

endlocal
