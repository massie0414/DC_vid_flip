@echo off
rem Build with DreamSDK (C:\DreamSDK) from a normal Windows command prompt.
rem Usage: build.bat [make target]   e.g. build.bat clean
setlocal
set DREAMSDK_HOME=C:\DreamSDK
set CHERE_INVOKING=1
set MSYSTEM=MSYS
"%DREAMSDK_HOME%\usr\bin\bash.exe" --login -c "cd \"$(cygpath -u '%~dp0')\" && make %*"
exit /b %ERRORLEVEL%
