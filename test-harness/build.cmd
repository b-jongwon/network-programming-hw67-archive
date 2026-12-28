@call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
@if errorlevel 1 exit /b %errorlevel%
@cl /nologo /W4 /WX /utf-8 /std:c17 /D_CRT_SECURE_NO_WARNINGS /I. /Fe:mux_client.exe ..\..\outputs\mux_client.c ws2_32.lib
@if errorlevel 1 exit /b %errorlevel%
@cl /nologo /W4 /WX /utf-8 /std:c17 /D_CRT_SECURE_NO_WARNINGS /I. /Fe:mux_server.exe ..\..\outputs\mux_server.c ws2_32.lib
