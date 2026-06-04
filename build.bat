@echo off
echo ================================
echo    ProjectsUnderVS - Builder
echo ================================
echo.
echo Available projects:
echo.

set count=0
for /d %%i in (projects\*) do (
    set /a count+=1
    echo  [!count!] %%~ni
)

echo.
set /p choice="Enter project name (folder name): "

if not exist "projects\%choice%" (
    echo.
    echo [ERROR] Project not found: %choice%
    pause
    exit /b
)

if not exist "projects\%choice%\src\main.cpp" (
    echo.
    echo [ERROR] main.cpp not found in projects\%choice%\src\
    pause
    exit /b
)

echo.
echo [Building] %choice%...
echo.

C:\msys64\mingw64\bin\g++.exe "projects\%choice%\src\main.cpp" ^
-o "projects\%choice%\src\output.exe" ^
-I "C:\msys64\mingw64\include" ^
-L "C:\msys64\mingw64\lib" ^
-lfreeglut -lopengl32 -lglu32 -mwindows

if %errorlevel% == 0 (
    echo.
    echo [SUCCESS] Build successful!
    echo [Running] %choice%...
    echo.
    start "" "projects\%choice%\src\output.exe"
) else (
    echo.
    echo [FAILED] Build failed! Check errors above.
    pause
)