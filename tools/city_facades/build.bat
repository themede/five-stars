@echo off
rem  build.bat tex     the texture generator  -> build_facades\texgen.exe
rem  build.bat view    the street viewer      -> build_facades\facade_view.exe
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
set "HERE=%~dp0"
set "R=%HERE%..\..\src"
set "OUT=%HERE%..\..\build_facades"
if not exist "%OUT%" mkdir "%OUT%"
if "%1"=="tex" goto tex
if "%1"=="view" goto view
echo usage: build.bat tex ^| view
exit /b 1
:tex
cl /nologo /std:c++17 /EHsc /O2 /fp:fast /W3 /utf-8 "%HERE%texgen.cpp" /Fo"%OUT%\\" /Fe"%OUT%\texgen.exe" user32.lib gdi32.lib || exit /b 1
echo [texgen] ok
exit /b 0
:view
set "SH=%HERE%..\..\shaders\"
set "SH=%SH:\=/%"
if not exist "%OUT%\view" mkdir "%OUT%\view"
set F=/nologo /c /std:c++17 /EHsc /O2 /W3 /permissive- /utf-8 /MP /DUNICODE /D_UNICODE /DNOMINMAX /DWIN32_LEAN_AND_MEAN
cl %F% /DPM_SHADER_DIR=L\"%SH%\" "%R%\core\Window.cpp" "%R%\render\Renderer.cpp" "%R%\render\RtEffects.cpp" "%R%\gpu\RayScene.cpp" "%R%\render\ShaderUtil.cpp" "%R%\render\PostFX.cpp" "%R%\render\IBL.cpp" "%R%\render\Textures.cpp" "%R%\render\SSAO.cpp" "%R%\render\Shadows.cpp" "%R%\render\Surface.cpp" "%R%\render\BlockCompress.cpp" "%R%\render\Png.cpp" "%R%\render\Jpeg.cpp" "%R%\render\Lighting.cpp" "%R%\render\MeshBuilder.cpp" "%R%\world\City.cpp" "%R%\world\Facades.cpp" "%R%\world\FacadesModules.cpp" "%R%\world\FacadesRender.cpp" "%HERE%viewer.cpp" /Fo"%OUT%\view\\" || exit /b 1
link /nologo /SUBSYSTEM:WINDOWS /ENTRY:wWinMainCRTStartup "%OUT%\view\*.obj" /OUT:"%OUT%\facade_view.exe" d3d11.lib dxgi.lib d3dcompiler.lib dxguid.lib user32.lib gdi32.lib || exit /b 1
echo [view] ok
