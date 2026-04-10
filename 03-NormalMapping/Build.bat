cl.exe /c /EHsc /I:C:\glew-2.1.0\include OGL2.cpp 
rc.exe OGL.rc
link.exe OGL2.obj OGL.res /LIBPATH:C:\glew-2.1.0\lib\release\x64 user32.lib gdi32.lib /SUBSYSTEM:WINDOWS
OGL2
del OGL2.exe
