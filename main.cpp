#include <windows.h>
#include <GL/gl.h>
#include <tchar.h>
#include <iomanip>
#include <iostream>

#include "service/DuLieu.h"
#include "ui/imgui/imgui.h"
#include "ui/imgui/imgui_impl_opengl2.h"
#include "ui/imgui/imgui_impl_win32.h"
#include "ui/GuiTheme.h"
#include "ui/GuiApp.h"

using namespace std;

struct WGL_WindowData {
    HDC hDC;
};

static HGLRC          g_hRC = nullptr;
static WGL_WindowData g_MainWindow = { nullptr };
static int            g_Width = 1300;
static int            g_Height = 800;

static bool CreateDeviceWGL(HWND hWnd, WGL_WindowData* data);
static void CleanupDeviceWGL(HWND hWnd, WGL_WindowData* data);
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
static LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// Nap font he thong co ho tro day du dau tieng Viet
static bool loadFonts(ImGuiIO& io, float scale) {
    const char* fontPaths[] = {
        "C:\\Windows\\Fonts\\segoeui.ttf",
        "C:\\Windows\\Fonts\\arial.ttf",
        "C:\\Windows\\Fonts\\tahoma.ttf"
    };
    const char* chosen = nullptr;
    for (int i = 0; i < 3; i++) {
        FILE* f = fopen(fontPaths[i], "rb");
        if (f) { fclose(f); chosen = fontPaths[i]; break; }
    }
    if (!chosen) return false;

    ImFontConfig cfg;
    cfg.OversampleH = 2;
    cfg.OversampleV = 2;
    cfg.PixelSnapH = false;

    // Tieng Viet + cac ky tu giao dien dung (gach ngang dai, mui ten, bullet, ngoac kep)
    static const ImWchar ranges[] = {
        0x0020, 0x00FF, // Latin co ban + Supplement (co ., -, d, ², ·)
        0x0102, 0x0103, // A a
        0x0110, 0x0111, // Ð d
        0x0128, 0x0129, // I i
        0x0168, 0x0169, // U u
        0x01A0, 0x01A1, // O o
        0x01AF, 0x01B0, // U u
        0x1EA0, 0x1EF9, // khoi nguyen am tieng Viet
        0x2013, 0x2014, // – —
        0x2018, 0x2019, // ‘ ’
        0x201C, 0x201D, // “ ”
        0x2022, 0x2022, // •
        0x2026, 0x2026, // …
        0x2190, 0x2192, // ? ?
        0,
    };
    gui::fonts().body  = io.Fonts->AddFontFromFileTTF(chosen, 17.0f * scale, &cfg, ranges);
    gui::fonts().title = io.Fonts->AddFontFromFileTTF(chosen, 21.0f * scale, &cfg, ranges);
    gui::fonts().big   = io.Fonts->AddFontFromFileTTF(chosen, 29.0f * scale, &cfg, ranges);
    gui::fonts().tiny = io.Fonts->AddFontFromFileTTF(chosen, 14.0f * scale, &cfg, ranges);
    return gui::fonts().body != nullptr;
}

int main() {
    cout << fixed << setprecision(2);

    // Sac net tren man hinh high-DPI truoc khi tao cua so
    ImGui_ImplWin32_EnableDpiAwareness();

    DuLieu db;
    db.docTatCa();

    // Dang ky cua so Win32 (CS_OWNDC bat buoc cho OpenGL tren Windows)
    WNDCLASSEXW wc = {
        sizeof(wc), CS_OWNDC, WndProc, 0L, 0L,
        GetModuleHandle(nullptr), nullptr, nullptr, nullptr, nullptr,
        L"QuanLyNhaTroImGui", nullptr
    };
    ::RegisterClassExW(&wc);
    HWND hwnd = ::CreateWindowW(
        wc.lpszClassName,
        L"Há»‡ thá»‘ng Quáº£n lÃ½ NhÃ  trá» â€” PBL2",
        WS_OVERLAPPEDWINDOW,
        80, 60, g_Width, g_Height,
        nullptr, nullptr, wc.hInstance, nullptr
    );

    if (!CreateDeviceWGL(hwnd, &g_MainWindow)) {
        CleanupDeviceWGL(hwnd, &g_MainWindow);
        ::DestroyWindow(hwnd);
        ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }
    wglMakeCurrent(g_MainWindow.hDC, g_hRC);

    ::ShowWindow(hwnd, SW_SHOWDEFAULT);
    ::UpdateWindow(hwnd);

    // Khoi tao Dear ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr; // Khong tao file imgui.ini rac trong thu muc du an

    gui::applyModernTheme();

    // Lay he so DPI cua cua so de phong to giao dien tren man hinh high-DPI
    float dpiScale = ImGui_ImplWin32_GetDpiScaleForHwnd(hwnd);
    if (dpiScale < 1.0f) dpiScale = 1.0f;
    ImGui::GetStyle().ScaleAllSizes(dpiScale);

    if (!loadFonts(io, dpiScale)) {
        io.Fonts->AddFontDefault();
    }

    ImGui_ImplWin32_InitForOpenGL(hwnd);
    ImGui_ImplOpenGL2_Init();

    GuiApp app(db, gui::fonts().title);
    ImVec4 clearColor = gui::colors::bgMain();

    bool done = false;
    while (!done) {
        MSG msg;
        while (::PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
            ::TranslateMessage(&msg);
            ::DispatchMessage(&msg);
            if (msg.message == WM_QUIT) done = true;
        }
        if (done) break;

        ImGui_ImplOpenGL2_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        app.render(io.DeltaTime);
        if (app.shouldExit()) done = true;

        ImGui::Render();
        glViewport(0, 0, g_Width, g_Height);
        glClearColor(clearColor.x, clearColor.y, clearColor.z, clearColor.w);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());

        ::SwapBuffers(g_MainWindow.hDC);
        ::Sleep(16); // Giu ~60 FPS nhe nhang, tranh full CPU
    }

    if (app.isLoggedIn()) db.luuTatCa();

    ImGui_ImplOpenGL2_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    CleanupDeviceWGL(hwnd, &g_MainWindow);
    wglDeleteContext(g_hRC);
    ::DestroyWindow(hwnd);
    ::UnregisterClassW(wc.lpszClassName, wc.hInstance);

    return 0;
}

static bool CreateDeviceWGL(HWND hWnd, WGL_WindowData* data) {
    HDC hDc = ::GetDC(hWnd);
    PIXELFORMATDESCRIPTOR pfd = {};
    pfd.nSize = sizeof(pfd);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;

    const int pf = ::ChoosePixelFormat(hDc, &pfd);
    if (pf == 0) return false;
    if (::SetPixelFormat(hDc, pf, &pfd) == FALSE) return false;
    ::ReleaseDC(hWnd, hDc);

    data->hDC = ::GetDC(hWnd);
    if (!g_hRC) g_hRC = wglCreateContext(data->hDC);
    return g_hRC != nullptr;
}

static void CleanupDeviceWGL(HWND hWnd, WGL_WindowData* data) {
    wglMakeCurrent(nullptr, nullptr);
    ::ReleaseDC(hWnd, data->hDC);
}

static LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam)) return true;

    switch (msg) {
        case WM_SIZE:
            if (wParam != SIZE_MINIMIZED) {
                g_Width = LOWORD(lParam);
                g_Height = HIWORD(lParam);
            }
            return 0;
        case WM_SYSCOMMAND:
            if ((wParam & 0xfff0) == SC_KEYMENU) return 0;
            break;
        case WM_DESTROY:
            ::PostQuitMessage(0);
            return 0;
    }
    return ::DefWindowProcW(hWnd, msg, wParam, lParam);
}
