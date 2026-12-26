@echo off
rem Builds the street furniture generator (gen) and the viewer (view).
rem   build.bat gen | view | all
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
set "HERE=%~dp0"
set "R=%HERE%..\..\src"
set "OUT=%HERE%..\..\build_props"
if not exist "%OUT%" mkdir "%OUT%"
if not exist "%OUT%\view" mkdir "%OUT%\view"
set "SH=%HERE%..\..\shaders\"
set "SH=%SH:\=/%"
set F=/nologo /c /std:c++17 /EHsc /O2 /bigobj /DUNICODE /D_UNICODE /DNOMINMAX /DWIN32_LEAN_AND_MEAN /D_CRT_SECURE_NO_WARNINGS
if "%1"=="view" goto view
cl %F% /W0 /fp:fast "%HERE%main.cpp" /Fo"%OUT%\\" || exit /b 1
link /nologo /SUBSYSTEM:CONSOLE "%OUT%\main.obj" /OUT:"%OUT%\city_props_gen.exe" user32.lib || exit /b 1
echo [gen] ok
if "%1"=="gen" exit /b 0
:view
cl %F% /W3 /MP /DPM_SHADER_DIR=L\"%SH%\" "%R%\core\Window.cpp" "%R%\render\Renderer.cpp" "%R%\render\RtEffects.cpp" "%R%\gpu\RayScene.cpp" "%R%\render\ShaderUtil.cpp" "%R%\render\PostFX.cpp" "%R%\render\IBL.cpp" "%R%\render\Textures.cpp" "%R%\render\SSAO.cpp" "%R%\render\Shadows.cpp" "%R%\render\Surface.cpp" "%R%\render\BlockCompress.cpp" "%R%\render\Png.cpp" "%R%\render\Jpeg.cpp" "%R%\world\StreetProps.cpp" "%R%\world\StreetPropsRender.cpp" "%R%\world\Landmarks.cpp" "%R%\world\City.cpp" "%R%\world\Roads.cpp" "%R%\world\Ground.cpp" /Fo"%OUT%\view\\" || exit /b 1
cl %F% /W3 /DPM_SHADER_DIR=L\"%SH%\" "%HERE%view.cpp" /Fo"%OUT%\view\\" || exit /b 1
link /nologo /SUBSYSTEM:WINDOWS /ENTRY:wWinMainCRTStartup "%OUT%\view\*.obj" /OUT:"%OUT%\city_props_view.exe" d3d11.lib dxgi.lib d3dcompiler.lib dxguid.lib user32.lib gdi32.lib || exit /b 1
echo [view] ok
