@echo off
setlocal EnableDelayedExpansion
goto :main

REM -------------------------
REM build glfw
REM -------------------------
:BuildGLFW
echo Building GLFW...
set GLFW_DIR=src\third_party\glfw
set BUILD_DIR=%GLFW_DIR%\build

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
set SHADERC_DIR=src\third_party\shaderc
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

REM -------------------------
REM build lua
REM -------------------------
:BuildLua
echo Building Lua...
set LUA_ROOT=src\third_party\lua-5.5.0
set LUA_SRC=%LUA_ROOT%\src
set LUA_BUILD=%LUA_ROOT%\build

if not exist "%LUA_BUILD%" (
    mkdir "%LUA_BUILD%"
)

pushd "%LUA_BUILD%"

REM Compile all .c files. 
REM /MT: Static Runtime (Matches GLFW)
REM /O2: Optimization
REM /D_CRT_SECURE_NO_WARNINGS: Suppress errors about unsafe standard lib functions
cl /nologo /c /O2 /MT /D_CRT_SECURE_NO_WARNINGS "%..\src\*.c%"

REM Remove standalone interpreter/compiler entry points
if exist lua.obj del lua.obj
if exist luac.obj del luac.obj

REM Create static library
lib /nologo /OUT:lua.lib *.obj

REM Cleanup objects
del *.obj

popd
goto :main

REM -------------------------
REM Main Entry Point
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

set CODE=%cd%

REM -------------------------
REM Check Dependencies
REM -------------------------

REM 1. GLFW
set GLFW_LIB=src\third_party\glfw\build\src\Release\glfw3.lib
if not exist "%GLFW_LIB%" (
    call :BuildGLFW
)

REM 2. ShaderC
set SHADERC_DIR=src\third_party\shaderc
if not exist "%SHADERC_DIR%\build\CMakeCache.txt" (
    call :BuildShaderC
)

REM 3. Lua
set LUA_LIB=src\third_party\lua-5.5.0\build\lua.lib
if not exist "%LUA_LIB%" (
    call :BuildLua
)

REM -------------------------
REM Compiler Flags
REM -------------------------
REM Added /I for Lua include path
if "%~1"=="debug" (
    set CL_OPTS=/FC /GR /nologo /Zi /MTd /D_MENG_DEBUG_MODE
) else (
    set CL_OPTS=/FC /nologo /O2 /MT
)

REM -------------------------
REM Linking & Build
REM -------------------------
if not exist "bin" mkdir bin
if not exist "bin\%~1" mkdir "bin\%~1"

REM Define DLL location for copying later
set SHADERC_DLL=src\third_party\shaderc\build\libshaderc\Release\shaderc_shared.dll

set LINK_OPTS=/link ^
    /LIBPATH:"%CODE%\src\third_party\glfw\build\src\Release" ^
    /LIBPATH:"%CODE%\src\third_party\shaderc\build\libshaderc\Release" ^
    /LIBPATH:"%CODE%\src\third_party\lua-5.5.0\build" ^
    glfw3.lib ^
    shaderc_shared.lib ^
    lua.lib ^
    gdi32.lib ^
    user32.lib ^
    kernel32.lib ^
    winmm.lib ^
    shell32.lib ^
    opengl32.lib

pushd "bin\%~1"

echo Compiling Engine...
cl /I"%VULKAN_SDK%\Include" ^
   /I"%CODE%\src\third_party\lua-5.5.0\src" ^
   %CL_OPTS% ^
   "%CODE%\src\main.c" ^
   %LINK_OPTS% ^
   /out:menginer.exe || (
   echo Build failed.
   popd
   exit /b 1
)

REM Copy ShaderC DLL to bin folder
copy /Y "%CODE%\%SHADERC_DLL%" "shaderc_shared.dll" >nul

popd

echo Build complete: bin/%~1/menginer.exe
