@echo off
rem Planets: The Exploration of Space
rem Original developer: Robinson Technologies (RTS), author Seth Able Robinson.
rem Copyright (C) 1992-2026 Elwynor.
rem This program is free software: you can redistribute it and/or modify it
rem under the terms of the GNU Affero General Public License as published by
rem the Free Software Foundation, either version 3 of the License, or (at your
rem option) any later version.  It is distributed WITHOUT ANY WARRANTY; without
rem even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
rem PURPOSE.  See the GNU Affero General Public License (file LICENSE) for more
rem details, or <https://www.gnu.org/licenses/>.
rem Builds a door IGM with Visual Studio.   build.bat <igm.c>
rem Run it from the "x64 Native Tools Command Prompt".
if "%~1"=="" echo usage: build.bat igm.c
if "%~1"=="" exit /b 1
cl /nologo /O2 /W4 /MT /D_CRT_SECURE_NO_WARNINGS /D_CRT_NONSTDC_NO_WARNINGS /DTEOSIGM_DOOR /I"%~dp0." /Fo"%TEMP%\\" /Fe"%~dpn1.exe" "%~1" "%~dp0igmhost.c" "%~dp0teosrul.c" ws2_32.lib
