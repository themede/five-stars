@echo off
rem Builds the viewer: roads through the engine's renderer, one BMP per shot.
rem build_view.bat [quick]   quick = only the road module and the viewer itself
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
set "HERE=%~dp0"
set "R=%HERE%../../src"
set "OUT=%HERE%..\..\build_roads"
if not exist "%OUT%\vobj" mkdir "%OUT%\vobj"
set "SH=%HERE%..\..\shaders\"
set "SH=%SH:\=/%"
set F=/nologo /std:c++17 /EHsc /O2 /MP /DUNICODE /D_UNICODE /DNOMINMAX /DWIN32_LEAN_AND_MEAN
if "%1"=="quick" goto quick
cl /c %F% /W0 /DPM_SHADER_DIR=L\"%SH%\" "%R%/core/Window.cpp" "%R%/render/Renderer.cpp" "%R%/render/RtEffects.cpp" "%R%/gpu/RayScene.cpp" "%R%/render/ShaderUtil.cpp" "%R%/render/PostFX.cpp" "%R%/render/IBL.cpp" "%R%/render/Textures.cpp" "%R%/render/SSAO.cpp" "%R%/render/Shadows.cpp" "%R%/render/Surface.cpp" "%R%/render/BlockCompress.cpp" "%R%/render/Png.cpp" "%R%/render/Jpeg.cpp" "%R%/render/Lighting.cpp" "%R%/render/GpuProfiler.cpp" "%R%/render/MeshBuilder.cpp" "%R%/anim/Skeleton.cpp" "%R%/game/Physique.cpp" "%R%/game/Soldier.cpp" /Fo"%OUT%\vobj\\" || exit /b 1
:quick
cl /c %F% /W4 "%R%/world/Roads.cpp" "%R%/world/RoadsLayout.cpp" "%R%/world/RoadsVisual.cpp" "%R%/world/RoadsRender.cpp" /Fo"%OUT%\vobj\\" || exit /b 1
cl /c %F% /W0 "%HERE%viewer.cpp" /Fo"%OUT%\vobj\\" || exit /b 1
link /nologo /SUBSYSTEM:WINDOWS /ENTRY:wWinMainCRTStartup "%OUT%\vobj\*.obj" /OUT:"%OUT%\roads_view.exe" d3d11.lib dxgi.lib d3dcompiler.lib dxguid.lib user32.lib gdi32.lib || exit /b 1
echo [roads] ok
