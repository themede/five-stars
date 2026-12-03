@echo off
rem Builds the soldier generator. Run the result with -hi -export to write the
rem mesh and the texture set into the current folder, or with -hi to preview.
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
set "HERE=%~dp0"
set "R=%HERE%..\..\src"
set "OUT=%HERE%..\..\build\soldier"
if not exist "%OUT%" mkdir "%OUT%"
set "SH=%HERE%..\..\shaders\"
set "SH=%SH:\=/%"
set F=/nologo /c /std:c++17 /EHsc /O2 /W0 /bigobj /DUNICODE /D_UNICODE /DNOMINMAX /DWIN32_LEAN_AND_MEAN
cl %F% /MP /DPM_SHADER_DIR=L\"%SH%\" "%R%\core\Window.cpp" "%R%\render\Renderer.cpp" "%R%\render\ShaderUtil.cpp" "%R%\render\PostFX.cpp" "%R%\render\IBL.cpp" "%R%\render\Textures.cpp" "%R%\render\SSAO.cpp" "%R%\render\Shadows.cpp" "%R%\render\Surface.cpp" "%R%\render\Png.cpp" "%R%\render\Jpeg.cpp" "%R%\anim\Skeleton.cpp" "%R%\game\Physique.cpp" /Fo"%OUT%\\" || exit /b 1
cl %F% /fp:fast "%HERE%main.cpp" /Fo"%OUT%\\" || exit /b 1
link /nologo /SUBSYSTEM:WINDOWS /ENTRY:wWinMainCRTStartup "%OUT%\*.obj" /OUT:"%OUT%\soldier_gen.exe" d3d11.lib dxgi.lib d3dcompiler.lib dxguid.lib user32.lib gdi32.lib || exit /b 1
echo [soldier] ok
