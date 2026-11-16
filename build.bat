@echo off
setlocal enabledelayedexpansion

echo ========================================================
echo    DANG BIEN DICH HE THONG QUAN LY NHA TRO - PBL2 (GUI)
echo ========================================================

:: Kiem tra trinh bien dich g++
where g++ >nul 2>nul
if %errorlevel% equ 0 (
    set GXX=g++
) else (
    if exist "C:\MinGW\bin\g++.exe" (
        set GXX=C:\MinGW\bin\g++.exe
    ) else (
        echo [LOI] Khong tim thay trinh bien dich g++ tren may!
        pause
        exit /b 1
    )
)

echo Trinh bien dich su dung: %GXX%

:: 1. Kiem tra va bien dich module Dear ImGui neu chua co
if not exist "ui\imgui\imgui.o" (
    echo [1/3] Dang tien bien dich module Dear ImGui...
    %GXX% -std=c++14 -I. -c ui/imgui/imgui.cpp -o ui/imgui/imgui.o
    %GXX% -std=c++14 -I. -c ui/imgui/imgui_draw.cpp -o ui/imgui/imgui_draw.o
    %GXX% -std=c++14 -I. -c ui/imgui/imgui_tables.cpp -o ui/imgui/imgui_tables.o
    %GXX% -std=c++14 -I. -c ui/imgui/imgui_widgets.cpp -o ui/imgui/imgui_widgets.o
    %GXX% -std=c++14 -I. -c ui/imgui/imgui_impl_win32.cpp -o ui/imgui/imgui_impl_win32.o
    %GXX% -std=c++14 -I. -c ui/imgui/imgui_impl_dx9.cpp -o ui/imgui/imgui_impl_dx9.o
) else (
    echo [1/3] Module Dear ImGui da co san.
)

:: 2. Bien dich tang UI (ImGuiApp.cpp)
echo [2/3] Dang bien dich tang Giao Dien GUI (ImGuiApp.cpp)...
%GXX% -std=c++14 -I. -c ui/ImGuiApp.cpp -o ui/ImGuiApp.o
if %errorlevel% neq 0 (
    echo [LOI] Bien dich ui/ImGuiApp.cpp that bai!
    pause
    exit /b 1
)

:: 3. Lien ket tao main.exe hoan chinh
echo [3/3] Dang lien ket tao file main.exe...
%GXX% -std=c++14 -I. main.cpp ui/ImGuiApp.o ui/imgui/imgui.o ui/imgui/imgui_draw.o ui/imgui/imgui_tables.o ui/imgui/imgui_widgets.o ui/imgui/imgui_impl_win32.o ui/imgui/imgui_impl_dx9.o -o main.exe -ld3d9 -lgdi32

if %errorlevel% equ 0 (
    echo ========================================================
    echo  [HOAN TAT] Da tao thanh cong file main.exe!
    echo ========================================================
    echo Ban co the chay truc tiep bang cach click dup chuot vao main.exe
) else (
    echo [LOI] Lien ket tao main.exe that bai!
)

pause
