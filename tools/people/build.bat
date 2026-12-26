@echo off
rem Builds the people generator and the viewer into build_people.
rem   build.bat gen | view | all
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
set "HERE=%~dp0"
set "R=%HERE%..\..\src"
set "OUT=%HERE%..\..\build_people"
if not exist "%OUT%\obj" mkdir "%OUT%\obj"
set "SH=%HERE%..\..\shaders\"
set "SH=%SH:\=/%"
set F=/nologo /c /std:c++17 /EHsc /O2 /W0 /bigobj /DUNICODE /D_UNICODE /DNOMINMAX /DWIN32_LEAN_AND_MEAN /D_CRT_SECURE_NO_WARNINGS
if "%1"=="view" goto view
cl %F% /fp:fast "%HERE%main.cpp" /Fo"%OUT%\obj\gen_main.obj" || exit /b 1
cl %F% "%R%\anim\Skeleton.cpp" "%R%\game\Physique.cpp" /Fo"%OUT%\obj\\" || exit /b 1
link /nologo "%OUT%\obj\gen_main.obj" "%OUT%\obj\Skeleton.obj" "%OUT%\obj\Physique.obj" /OUT:"%OUT%\people_gen.exe" || exit /b 1
echo [people] generator ok
if "%1"=="gen" exit /b 0
:view
if not exist "%OUT%\vobj" mkdir "%OUT%\vobj"
cl %F% /MP /DPM_SHADER_DIR=L\"%SH%\" "%R%\core\Window.cpp" "%R%\render\Renderer.cpp" "%R%\render\RtEffects.cpp" "%R%\gpu\RayScene.cpp" "%R%\render\ShaderUtil.cpp" "%R%\render\PostFX.cpp" "%R%\render\IBL.cpp" "%R%\render\Textures.cpp" "%R%\render\SSAO.cpp" "%R%\render\Shadows.cpp" "%R%\render\Surface.cpp" "%R%\render\BlockCompress.cpp" "%R%\render\Png.cpp" "%R%\render\Jpeg.cpp" "%R%\anim\Skeleton.cpp" "%R%\game\Physique.cpp" "%R%\game\People.cpp" "%R%\anim\Locomotion.cpp" "%R%\game\Character.cpp" "%R%\world\Ground.cpp" "%HERE%viewer.cpp" /Fo"%OUT%\vobj\\" || exit /b 1
link /nologo /SUBSYSTEM:WINDOWS /ENTRY:wWinMainCRTStartup "%OUT%\vobj\*.obj" /OUT:"%OUT%\people_view.exe" d3d11.lib dxgi.lib d3dcompiler.lib dxguid.lib user32.lib gdi32.lib || exit /b 1
echo [people] viewer ok
