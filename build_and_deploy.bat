@echo off
setlocal
cd /d "%~dp0"

set "WINLIBS=%LOCALAPPDATA%\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin"
set "PY312=%LOCALAPPDATA%\Programs\Python\Python312"
if exist "%WINLIBS%" set "PATH=%WINLIBS%;%PATH%"
if exist "%PY312%" set "PATH=%PY312%;%PY312%\Scripts;%PATH%"

set "NEED_RECONFIG=0"
if exist "build\CMakeCache.txt" (
    findstr /I /C:"CLIENT_EXECUTABLE:STRING=WNKL" "build\CMakeCache.txt" >nul 2>&1
    if %ERRORLEVEL% EQU 0 set "NEED_RECONFIG=1"
)

if "%NEED_RECONFIG%"=="1" (
    echo [Falconia] CMake onbellegi yenileniyor...
    del /f /q "build\CMakeCache.txt" >nul 2>&1
    rmdir /s /q "build\CMakeFiles" >nul 2>&1
)

if not exist "build\CMakeCache.txt" (
    echo [Falconia] CMake Release yapilandirmasi olusturuluyor...
    cmake -S . -B "build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DDOWNLOAD_GTEST=OFF -DCLIENT_EXECUTABLE=Falconia -DSERVER_EXECUTABLE=Falconia-Server
    if %ERRORLEVEL% NEQ 0 (
        echo [HATA] CMake yapilandirmasi basarisiz oldu!
        pause
        exit /b 1
    )
)

echo [Falconia] game-client ve game-server derleniyor (v3.12.0)...
cmake --build "build" --target game-client game-server copy_to_build_dir -j 8
if %ERRORLEVEL% NEQ 0 (
    echo [HATA] Derleme basarisiz oldu!
    pause
    exit /b 1
)

echo [Falconia] Cikti dosyalar dagitiliyor...
python deploy.py
if %ERRORLEVEL% NEQ 0 (
    echo [HATA] deploy.py basarisiz oldu!
    pause
    exit /b 1
)

echo.
echo [BASARILI] Falconia.exe (v3.12.0) ve Falconia-Server.exe derlendi ve aktarildi!
pause
