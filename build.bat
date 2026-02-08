@echo off
goto :main

REM -------------------------
REM build glfw
REM -------------------------
:BuildGLFW
set GLFW_DIR=src/third_party/glfw
set BUILD_DIR=%GLFW_DIR%/build

if not exist "%BUILD_DIR%" (
    mkdir "%BUILD_DIR%"
)

cmake -S "%GLFW_DIR%" -B "%BUILD_DIR%" ^
    -DBUILD_SHARED_LIBS=OFF ^
    -DGLFW_BUILD_EXAMPLES=OFF ^
    -DGLFW_BUILD_TESTS=OFF ^
    -DGLFW_BUILD_DOCS=OFF ^
    -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded ^
    -DGLFW_USE_WIN32=ON ^
    -DGLFW_USE_WGL=ON

cmake --build "%BUILD_DIR%" --config Release
goto :main

REM -------------------------
REM build shaderc
REM -------------------------
:BuildShaderC
echo Building shaderc...
set SHADERC_DIR=src/third_party/shaderc
set BUILD_DIR=%SHADERC_DIR%\build

if not exist "%SHADERC_DIR%\third_party\spirv-tools" (
    pushd "%SHADERC_DIR%"
    python utils\git-sync-deps
    popd
)

if not exist "%BUILD_DIR%" (
    mkdir "%BUILD_DIR%"
)

cmake -S "%SHADERC_DIR%" -B "%BUILD_DIR%" ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DSHADERC_SKIP_TESTS=ON ^
    -DSHADERC_SKIP_EXAMPLES=ON ^
    -DSHADERC_SKIP_COPYRIGHT_CHECK=ON ^
    -DSHADERC_ENABLE_WERROR_COMPILE=OFF ^
    -DBUILD_SHARED_LIBS=ON

cmake --build "%BUILD_DIR%" --config Release
goto :main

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
set GLFW_LIB=src\third_party\glfw\build\src\Release\glfw3.lib
if not exist "%GLFW_LIB%" (
    call :BuildGLFW
)

set SHADERC_DIR=src\third_party\shaderc
if not exist "%SHADERC_DIR%\build\CMakeCache.txt" (
    call :BuildShaderC
)

REM -------------------------
REM compiler flags
REM -------------------------
if "%~1"=="debug" (
    set CL_OPTS=/FC /GR /nologo /Zi /D_MENG_DEBUG_MODE
) else (
    set CL_OPTS=/FC /nologo /O2
)

REM -------------------------
REM build engine
REM -------------------------
if not exist "bin" (
    mkdir bin
)

if not exist "bin/%~1" (
    mkdir "bin/%~1"
)

set CODE=%cd%

set LINK_OPTS=/link ^
    /LIBPATH:"%CODE%\src\third_party\glfw\build\src\Release" ^
    /LIBPATH:"%CODE%\src\third_party\shaderc\build\libshaderc\Release" ^
    glfw3.lib ^
    shaderc_shared.lib ^
    gdi32.lib ^
    user32.lib ^
    kernel32.lib ^
    winmm.lib ^
    shell32.lib ^
    opengl32.lib

pushd "bin/%~1"

cl /I"%VULKAN_SDK%\Include" ^
    %CL_OPTS% ^
    "%CODE%\src\main.c" ^
    %LINK_OPTS% ^
    /out:menginer.exe || (
    echo Build failed.
    popd
    exit /b 1
)

copy /Y "%CODE%\%SHADERC_DLL%" "shaderc_shared.dll" >nul

popd

echo Build complete: bin/%~1/menginer.exe
