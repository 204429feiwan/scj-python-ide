@echo off
chcp 65001 >nul
setlocal EnableExtensions EnableDelayedExpansion

rem ============================================================
rem  EasyPythonIDE deploy script
rem  Run from project root: deploy.bat
rem ============================================================

set "ROOT=%~dp0"
set "ROOT=%ROOT:~0,-1%"
set "DIST=%ROOT%\dist\EasyPythonIDE"
set "BUILD_RELEASE=%ROOT%\cmake-build-release"
set "BUILD_DEBUG=%ROOT%\cmake-build-debug"

echo.
echo [1/5] Select build output...

set "BUILD_DIR="
if exist "%BUILD_RELEASE%\SCJdesign03_for_python_IDE.exe" (
    set "BUILD_DIR=%BUILD_RELEASE%"
    echo       Using Release: %BUILD_RELEASE%
) else if exist "%BUILD_DEBUG%\SCJdesign03_for_python_IDE.exe" (
    set "BUILD_DIR=%BUILD_DEBUG%"
    echo       Using Debug: %BUILD_DEBUG%
    echo       Tip: build Release in CLion for smaller package
) else (
    echo [ERROR] SCJdesign03_for_python_IDE.exe not found. Build in CLion first.
    exit /b 1
)

echo.
echo [2/5] Check bundled Python...

if not exist "%ROOT%\python\python.exe" (
    echo [ERROR] Missing %ROOT%\python\python.exe
    echo         Download Windows embeddable package from python.org
    exit /b 1
)

echo       Found: %ROOT%\python\python.exe

echo.
echo [3/5] Assemble dist/EasyPythonIDE...

if exist "%DIST%" rmdir /s /q "%DIST%"
mkdir "%DIST%"

for %%F in ("%BUILD_DIR%\SCJdesign03_for_python_IDE.exe") do copy /Y "%%~fF" "%DIST%\" >nul
for %%F in ("%BUILD_DIR%\*.dll") do copy /Y "%%~fF" "%DIST%\" >nul

for %%D in (platforms styles imageformats iconengines generic networkinformation tls) do (
    if exist "%BUILD_DIR%\%%D" (
        xcopy /E /I /Y /Q "%BUILD_DIR%\%%D" "%DIST%\%%D\" >nul
    )
)

xcopy /E /I /Y /Q "%ROOT%\python" "%DIST%\python\" >nul
xcopy /E /I /Y /Q "%ROOT%\projects" "%DIST%\projects\" >nul
copy /Y "%ROOT%\使用说明.txt" "%DIST%\" >nul

echo       Output: %DIST%

echo.
echo [4/5] Verify bundled Python...

"%DIST%\python\python.exe" -c "print('ok')" >nul 2>&1
if errorlevel 1 (
    echo [ERROR] Bundled Python failed to run.
    exit /b 1
)
echo       Bundled Python OK

echo.
echo [5/5] Create EasyPythonIDE.zip...

set "ZIP=%ROOT%\dist\EasyPythonIDE.zip"
if exist "%ZIP%" del /f /q "%ZIP%"

powershell -NoProfile -Command "Compress-Archive -Path '%DIST%\*' -DestinationPath '%ZIP%' -Force"
if errorlevel 1 (
    echo [WARN] Zip failed. Manually zip dist\EasyPythonIDE folder.
) else (
    echo       Created: %ZIP%
)

echo.
echo ============================================================
echo  Done!
echo  Folder: %DIST%
echo  Zip:    %ZIP%
echo  Send EasyPythonIDE.zip to users - extract and run exe.
echo ============================================================
echo.

endlocal
exit /b 0
