@echo off
REM Run from the "x86 Native Tools Command Prompt for VS"
cl /nologo /LD /O2 /MT /EHsc /std:c++17 cs_menu.cpp user32.lib gdi32.lib ws2_32.lib
cl /nologo /LD /O2 /MT version.cpp /link /OUT:version.dll
