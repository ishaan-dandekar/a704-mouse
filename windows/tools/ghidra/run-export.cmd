@echo off
setlocal
set "JAVA_HOME=%TEMP%\Windows-Recon-Ghidra\jdk-25.0.5.1+2"
set "PATH=%JAVA_HOME%\bin;%PATH%"
set "APPDATA=%TEMP%\Windows-Recon-Ghidra\roaming"
"%JAVA_HOME%\bin\java.exe" "-Djava.system.class.loader=ghidra.GhidraClassLoader" -cp "%TEMP%\Windows-Recon-Ghidra\ghidra_12.2_PUBLIC\Ghidra\Framework\Utility\lib\Utility.jar;%~dp0bootstrap" StaticBootstrap "%~dp0." "%TEMP%\Windows-Recon-Ghidra\project" MouseResearch
exit /b %ERRORLEVEL%
