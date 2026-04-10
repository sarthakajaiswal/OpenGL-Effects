cl.exe /c /EHsc /I:C:\glew-2.1.0\include OGL.cpp imgui_manager.cpp
rc.exe OGL.rc
link.exe /OUT:OGL.exe sphere.lib *.obj OGL.res /LIBPATH:C:\glew-2.1.0\lib\release\x64 user32.lib gdi32.lib /SUBSYSTEM:WINDOWS

