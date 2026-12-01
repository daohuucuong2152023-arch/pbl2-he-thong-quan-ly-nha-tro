@echo off
REM Build giao dien ImGui cho he thong quan ly nha tro (Windows + MinGW g++)
REM Bat buoc dung -std=gnu++14 (khong phai c++14) de _wfopen cua imgui.cpp hoat dong.

setlocal
cd /d "%~dp0"

echo [1/2] Dang bien dich...
g++ -std=gnu++14 -O2 -o QuanLyNhaTro.exe ^
    main.cpp ^
    ui\imgui\imgui.cpp ^
    ui\imgui\imgui_draw.cpp ^
    ui\imgui\imgui_tables.cpp ^
    ui\imgui\imgui_widgets.cpp ^
    ui\imgui\imgui_impl_win32.cpp ^
    ui\imgui\imgui_impl_opengl2.cpp ^
    -lgdi32 -lopengl32 -limm32

if errorlevel 1 (
    echo.
    echo [LOI] Bien dich that bai.
    exit /b 1
)

echo [2/2] Xong: QuanLyNhaTro.exe
echo Chay bang: QuanLyNhaTro.exe
endlocal
