@echo off
rem Builds the ground tools into build_ground\ (from anywhere):
rem   build.bat gen      the texture generator  (ground_gen.exe <out dir> [set ...])
rem   build.bat engine   snapshot of src\ and shaders\, and the engine objects the viewer links
rem   build.bat view     the viewer: copies OUR files over the snapshot and links against it
rem The snapshot is what keeps the viewer building while other work is going on in src\.
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
set "HERE=%~dp0"
for %%I in ("%HERE%..\..") do set "ROOT=%%~fI"
set "OUT=%ROOT%\build_ground"
set "SNAP=%OUT%\snap"
set "R=%SNAP%\src"
if not exist "%OUT%" mkdir "%OUT%"
if not exist "%OUT%\eng" mkdir "%OUT%\eng"
set "SH=%SNAP%\shaders\"
set "SH=%SH:\=/%"
set F=/nologo /c /std:c++17 /EHsc /O2 /W3 /permissive- /bigobj /DUNICODE /D_UNICODE /DNOMINMAX /DWIN32_LEAN_AND_MEAN
if "%1"=="gen" goto gen
if "%1"=="engine" goto engine
goto view

:gen
cl %F% /fp:fast "%HERE%gen.cpp" /Fo"%OUT%\gen.obj" || exit /b 1
link /nologo /SUBSYSTEM:CONSOLE "%OUT%\gen.obj" /OUT:"%OUT%\ground_gen.exe" || exit /b 1
echo [gen] ok
exit /b 0

:engine
robocopy "%ROOT%\src" "%SNAP%\src" /MIR /NFL /NDL /NJH /NJS >nul
robocopy "%ROOT%\shaders" "%SNAP%\shaders" /MIR /NFL /NDL /NJH /NJS >nul
del /q "%OUT%\eng\*.obj" 2>nul
cl %F% /MP /DPM_SHADER_DIR=L\"%SH%\" "%R%\render\Renderer.cpp" "%R%\render\RtEffects.cpp" "%R%\gpu\RayScene.cpp" "%R%\render\ShaderUtil.cpp" "%R%\render\PostFX.cpp" "%R%\render\IBL.cpp" "%R%\render\Textures.cpp" "%R%\render\SSAO.cpp" "%R%\render\Shadows.cpp" "%R%\render\Surface.cpp" "%R%\render\BlockCompress.cpp" "%R%\render\Png.cpp" "%R%\render\Jpeg.cpp" "%R%\render\MeshBuilder.cpp" "%R%\render\Lighting.cpp" "%R%\anim\Skeleton.cpp" "%R%\game\Physique.cpp" "%R%\game\Soldier.cpp" "%R%\world\City.cpp" "%R%\world\Roads*.cpp" "%R%\world\Sidewalks.cpp" "%R%\world\Water.cpp" "%R%\world\WaterRender.cpp" "%R%\world\Weather.cpp" "%R%\world\Wind.cpp" /Fo"%OUT%\eng\\" || exit /b 1
echo [engine] ok
exit /b 0

:view
for %%f in (Terrain.h Terrain.cpp Grass.h Grass.cpp Ground.h Ground.cpp) do if exist "%ROOT%\src\world\%%f" copy /y "%ROOT%\src\world\%%f" "%R%\world\" >nul
for %%f in (terrain.hlsl grass.hlsl) do if exist "%ROOT%\shaders\%%f" copy /y "%ROOT%\shaders\%%f" "%SNAP%\shaders\" >nul
if not exist "%SNAP%\tools\city_ground" mkdir "%SNAP%\tools\city_ground"
copy /y "%HERE%viewer.cpp" "%SNAP%\tools\city_ground\" >nul
set "GR="
set "GD="
set "GO="
if exist "%R%\world\Grass.cpp" set "GR="%R%\world\Grass.cpp""
if exist "%R%\world\Grass.cpp" set "GD=/DWITH_GRASS"
if exist "%R%\world\Grass.cpp" set "GO="%OUT%\Grass.obj""
cl %F% /MP %GD% /DPM_SHADER_DIR=L\"%SH%\" "%SNAP%\tools\city_ground\viewer.cpp" "%R%\world\Terrain.cpp" %GR% "%R%\world\Ground.cpp" /Fo"%OUT%\\" || exit /b 1
link /nologo /SUBSYSTEM:WINDOWS /ENTRY:wWinMainCRTStartup "%OUT%\viewer.obj" "%OUT%\Terrain.obj" %GO% "%OUT%\Ground.obj" "%OUT%\eng\*.obj" /OUT:"%OUT%\ground_view.exe" d3d11.lib dxgi.lib d3dcompiler.lib dxguid.lib user32.lib gdi32.lib || exit /b 1
echo [view] ok
