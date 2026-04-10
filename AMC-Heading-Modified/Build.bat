cl.exe /c /EHsc /Fo:output\ /I:C:\glew-2.1.0\include OGL.cpp imgui_manager.cpp alphabets.cpp
@REM rc.exe /fo output\OGL.res OGL.rc
link.exe /OUT:OGL.exe output\*.obj output\OGL.res /LIBPATH:C:\glew-2.1.0\lib\release\x64 user32.lib gdi32.lib /SUBSYSTEM:WINDOWS

