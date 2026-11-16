#include "ImGuiApp.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d9.h>
#include <tchar.h>
#include <algorithm>
#include <cstdio>
#include <sstream>
#include <iomanip>

#include "imgui/imgui.h"
#include "imgui/imgui_impl_win32.h"
#include "imgui/imgui_impl_dx9.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

static LPDIRECT3D9 g_pD3D = nullptr;
static LPDIRECT3DDEVICE9 g_pd3dDevice = nullptr;
static D3DPRESENT_PARAMETERS g_d3dpp = {};

static bool CreateDeviceD3D(HWND hWnd) {
    if ((g_pD3D = Direct3DCreate9(D3D_SDK_VERSION)) == nullptr)
        return false;

    ZeroMemory(&g_d3dpp, sizeof(g_d3dpp));
    g_d3dpp.Windowed = TRUE;
    g_d3dpp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    g_d3dpp.BackBufferFormat = D3DFMT_UNKNOWN;
    g_d3dpp.EnableAutoDepthStencil = TRUE;
    g_d3dpp.AutoDepthStencilFormat = D3DFMT_D16;
    g_d3dpp.PresentationInterval = D3DPRESENT_INTERVAL_ONE;

    if (g_pD3D->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hWnd,
        D3DCREATE_HARDWARE_VERTEXPROCESSING, &g_d3dpp, &g_pd3dDevice) < 0) {
        if (g_pD3D->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hWnd,
            D3DCREATE_SOFTWARE_VERTEXPROCESSING, &g_d3dpp, &g_pd3dDevice) < 0)
            return false;
    }
    return true;
}

static void CleanupDeviceD3D() {
    if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = nullptr; }
    if (g_pD3D) { g_pD3D->Release(); g_pD3D = nullptr; }
}

static void ResetDevice() {
    ImGui_ImplDX9_InvalidateDeviceObjects();
    HRESULT hr = g_pd3dDevice->Reset(&g_d3dpp);
    if (hr == D3DERR_INVALIDCALL)
        IM_ASSERT(0);
    ImGui_ImplDX9_CreateDeviceObjects();
}

static LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;

    switch (msg) {
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED)
            return 0;
        g_d3dpp.BackBufferWidth = LOWORD(lParam);
        g_d3dpp.BackBufferHeight = HIWORD(lParam);
        ResetDevice();
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU)
            return 0;
        break;
    case WM_DESTROY:
        ::PostQuitMessage(0);
        return 0;
    }
    return ::DefWindowProcA(hWnd, msg, wParam, lParam);
}

static std::string formatMoney(double val) {
    long long n = (long long)val;
    std::string s = std::to_string(n);
    int insertPosition = (int)s.length() - 3;
    while (insertPosition > 0) {
        s.insert(insertPosition, ",");
        insertPosition -= 3;
    }
    return s + " VND";
}

static bool containsIgnoreCase(const std::string& haystack, const std::string& needle) {
    if (needle.empty()) return true;
    auto it = std::search(
        haystack.begin(), haystack.end(),
        needle.begin(), needle.end(),
        [](char ch1, char ch2) { return toupper((unsigned char)ch1) == toupper((unsigned char)ch2); }
    );
    return (it != haystack.end());
}

ImGuiApp::ImGuiApp(RoomService& rs,
                   TenantService& ts,
                   ContractService& cs,
                   InvoiceService& is,
                   CheckinService& cis,
                   DichVuService& dvs,
                   UndoService& us)
    : roomService(rs),
      tenantService(ts),
      contractService(cs),
      invoiceService(is),
      checkinService(cis),
      dichVuService(dvs),
      undoService(us),
      running(true),
      canLuu(true),
      currentTab(0),
      isLoggedIn(false),
      toastIsError(false),
      toastTimer(0.0f),
      showModalThemPhong(false),
      inputDienTich(20.0f),
      inputGiaPhong(2500000.0f),
      showModalSuaPhong(false),
      editDienTich(20.0f),
      editGiaPhong(2500000.0f),
      editTrangThaiIdx(0),
      showModalChiTietPhong(false),
      showModalDangKyCheckin(false),
      showModalXuLyCheckin(false),
      checkinThoiHan(6),
      checkinCoc(2500000.0f),
      showModalSuaKhach(false),
      showModalTraPhong(false),
      showModalGiaHan(false),
      giaHanSoThang(6),
      showModalSuaCoc(false),
      suaCocTien(2500000.0f),
      showModalLapHoaDon(false),
      hdDienCu(0), hdDienMoi(0),
      hdNuocCu(0), hdNuocMoi(0),
      hdDonGiaDien(3500), hdDonGiaNuoc(15000),
      hdGiaPhong(2500000),
      showModalSuaChiSoHD(false),
      suaChiSoDienCu(0), suaChiSoDienMoi(0),
      suaChiSoNuocCu(0), suaChiSoNuocMoi(0),
      showModalThemDichVu(false),
      dvDonGia(50000),
      showModalSuaDichVu(false),
      dvSuaDonGia(50000),
      showModalConfirmDelete(false),
      filterChiPhongTrong(false),
      filterChiKhachDangO(true),
      filterChiHDConHieuLuc(true),
      filterChiHoaDonChuaThu(false)
{
    strcpy(loginUser, "admin");
    strcpy(loginPass, "123456");
    loginError = "";

    bufMaPhong[0] = '\0';
    editMaPhong[0] = '\0';
    chiTietMaPhong[0] = '\0';
    regHoTen[0] = '\0';
    regCccd[0] = '\0';
    regSdt[0] = '\0';
    checkinMaPhong[0] = '\0';
    checkinNgay[0] = '\0';
    editMaKhach[0] = '\0';
    editTenKhach[0] = '\0';
    editCccdKhach[0] = '\0';
    editSdtKhach[0] = '\0';
    checkoutMaKhach[0] = '\0';
    giaHanMaHD[0] = '\0';
    suaCocMaHD[0] = '\0';
    hdMaPhong[0] = '\0';
    hdThangNam[0] = '\0';
    suaChiSoMaHD[0] = '\0';
    dvTen[0] = '\0';
    dvSuaMa[0] = '\0';
    dvSuaTen[0] = '\0';
    filterPhong[0] = '\0';
    filterKhach[0] = '\0';
    filterHopDong[0] = '\0';
    filterHoaDon[0] = '\0';
    filterHoaDonTheoPhong[0] = '\0';

    SYSTEMTIME st;
    GetLocalTime(&st);
    char curDate[32], curMonth[32];
    sprintf(curDate, "%04d-%02d-%02d", st.wYear, st.wMonth, st.wDay);
    sprintf(curMonth, "%04d-%02d", st.wYear, st.wMonth);
    strcpy(checkinNgay, curDate);
    strcpy(hdThangNam, curMonth);
}

void ImGuiApp::showToast(const std::string& msg, bool isError) {
    toastMessage = msg;
    toastIsError = isError;
    toastTimer = 5.0f;
}

void ImGuiApp::setupTheme() {
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* colors = style.Colors;

    style.WindowRounding    = 6.0f;
    style.ChildRounding     = 4.0f;
    style.FrameRounding     = 4.0f;
    style.PopupRounding     = 6.0f;
    style.ScrollbarRounding = 4.0f;
    style.GrabRounding      = 4.0f;
    style.TabRounding       = 4.0f;

    style.WindowPadding     = ImVec2(14, 14);
    style.FramePadding      = ImVec2(8, 6);
    style.ItemSpacing       = ImVec2(10, 8);
    style.ItemInnerSpacing  = ImVec2(6, 6);

    colors[ImGuiCol_Text]                  = ImVec4(0.95f, 0.96f, 0.98f, 1.00f);
    colors[ImGuiCol_TextDisabled]          = ImVec4(0.50f, 0.54f, 0.60f, 1.00f);
    colors[ImGuiCol_WindowBg]              = ImVec4(0.11f, 0.12f, 0.15f, 1.00f);
    colors[ImGuiCol_ChildBg]               = ImVec4(0.14f, 0.15f, 0.19f, 1.00f);
    colors[ImGuiCol_PopupBg]               = ImVec4(0.13f, 0.14f, 0.18f, 0.98f);
    colors[ImGuiCol_Border]                = ImVec4(0.24f, 0.27f, 0.34f, 1.00f);
    colors[ImGuiCol_BorderShadow]          = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_FrameBg]               = ImVec4(0.18f, 0.20f, 0.26f, 1.00f);
    colors[ImGuiCol_FrameBgHovered]        = ImVec4(0.25f, 0.28f, 0.37f, 1.00f);
    colors[ImGuiCol_FrameBgActive]         = ImVec4(0.30f, 0.34f, 0.45f, 1.00f);
    colors[ImGuiCol_TitleBg]               = ImVec4(0.10f, 0.11f, 0.14f, 1.00f);
    colors[ImGuiCol_TitleBgActive]         = ImVec4(0.13f, 0.15f, 0.20f, 1.00f);
    colors[ImGuiCol_TitleBgCollapsed]      = ImVec4(0.08f, 0.09f, 0.11f, 1.00f);
    colors[ImGuiCol_MenuBarBg]             = ImVec4(0.14f, 0.15f, 0.19f, 1.00f);
    colors[ImGuiCol_ScrollbarBg]           = ImVec4(0.10f, 0.11f, 0.14f, 0.50f);
    colors[ImGuiCol_ScrollbarGrab]         = ImVec4(0.28f, 0.31f, 0.39f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabHovered]  = ImVec4(0.35f, 0.39f, 0.49f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabActive]   = ImVec4(0.42f, 0.47f, 0.58f, 1.00f);
    colors[ImGuiCol_CheckMark]             = ImVec4(0.26f, 0.85f, 0.58f, 1.00f);
    colors[ImGuiCol_SliderGrab]            = ImVec4(0.24f, 0.65f, 0.95f, 1.00f);
    colors[ImGuiCol_SliderGrabActive]      = ImVec4(0.35f, 0.75f, 1.00f, 1.00f);
    colors[ImGuiCol_Button]                = ImVec4(0.20f, 0.24f, 0.32f, 1.00f);
    colors[ImGuiCol_ButtonHovered]         = ImVec4(0.28f, 0.34f, 0.46f, 1.00f);
    colors[ImGuiCol_ButtonActive]          = ImVec4(0.35f, 0.42f, 0.56f, 1.00f);
    colors[ImGuiCol_Header]                = ImVec4(0.20f, 0.24f, 0.32f, 1.00f);
    colors[ImGuiCol_HeaderHovered]         = ImVec4(0.26f, 0.32f, 0.43f, 1.00f);
    colors[ImGuiCol_HeaderActive]          = ImVec4(0.32f, 0.39f, 0.52f, 1.00f);
    colors[ImGuiCol_Separator]             = ImVec4(0.24f, 0.27f, 0.34f, 1.00f);
    colors[ImGuiCol_SeparatorHovered]      = ImVec4(0.35f, 0.42f, 0.55f, 1.00f);
    colors[ImGuiCol_SeparatorActive]       = ImVec4(0.45f, 0.55f, 0.70f, 1.00f);
    colors[ImGuiCol_ResizeGrip]            = ImVec4(0.24f, 0.27f, 0.34f, 1.00f);
    colors[ImGuiCol_ResizeGripHovered]     = ImVec4(0.35f, 0.42f, 0.55f, 1.00f);
    colors[ImGuiCol_ResizeGripActive]      = ImVec4(0.45f, 0.55f, 0.70f, 1.00f);
    colors[ImGuiCol_Tab]                   = ImVec4(0.15f, 0.17f, 0.22f, 1.00f);
    colors[ImGuiCol_TabHovered]            = ImVec4(0.26f, 0.32f, 0.44f, 1.00f);
    colors[ImGuiCol_TabSelected]           = ImVec4(0.18f, 0.45f, 0.80f, 1.00f);
    colors[ImGuiCol_TableHeaderBg]         = ImVec4(0.16f, 0.18f, 0.24f, 1.00f);
    colors[ImGuiCol_TableBorderStrong]     = ImVec4(0.28f, 0.31f, 0.39f, 1.00f);
    colors[ImGuiCol_TableBorderLight]      = ImVec4(0.20f, 0.22f, 0.28f, 1.00f);
    colors[ImGuiCol_TableRowBg]            = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_TableRowBgAlt]         = ImVec4(1.00f, 1.00f, 1.00f, 0.025f);
}

void ImGuiApp::renderLoginScreen() {
    ImGuiIO& io = ImGui::GetIO();
    float boxWidth = 420.0f;
    float boxHeight = 280.0f;

    ImGui::SetNextWindowPos(ImVec2((io.DisplaySize.x - boxWidth) * 0.5f, (io.DisplaySize.y - boxHeight) * 0.45f));
    ImGui::SetNextWindowSize(ImVec2(boxWidth, boxHeight));

    ImGuiWindowFlags flags = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                            ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar;

    ImGui::Begin("LoginWindow", nullptr, flags);

    ImGui::Spacing();
    ImGui::TextColored(ImVec4(0.30f, 0.75f, 1.00f, 1.0f), "  QUAN LY NHA TRO - PBL2 (C++)");
    ImGui::TextDisabled("  Dang Nhap Tai Khoan Quan Tri");
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::Text("Tai khoan:");
    ImGui::SetNextItemWidth(boxWidth - 30);
    ImGui::InputText("##loginUser", loginUser, sizeof(loginUser));

    ImGui::Spacing();
    ImGui::Text("Mat khau:");
    ImGui::SetNextItemWidth(boxWidth - 30);
    bool enterPressed = ImGui::InputText("##loginPass", loginPass, sizeof(loginPass),
                                         ImGuiInputTextFlags_Password | ImGuiInputTextFlags_EnterReturnsTrue);

    if (!loginError.empty()) {
        ImGui::Spacing();
        ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "%s", loginError.c_str());
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.18f, 0.50f, 0.85f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.25f, 0.60f, 0.95f, 1.0f));
    if (ImGui::Button("Dang Nhap", ImVec2(140, 32)) || enterPressed) {
        if (std::string(loginUser) == "admin" && std::string(loginPass) == "123456") {
            isLoggedIn = true;
            loginError = "";
            showToast("Dang nhap thanh cong voi quyen Quan tri vien!");
        } else {
            loginError = "Sai tai khoan hoac mat khau (Goi y: admin / 123456)";
        }
    }
    ImGui::PopStyleColor(2);

    ImGui::SameLine();
    if (ImGui::Button("Thoat Ung Dung", ImVec2(130, 32))) {
        canLuu = false;
        running = false;
    }

    ImGui::End();
}

void ImGuiApp::renderHeader() {
    int undoCount = undoService.kichThuoc();
    bool canUndo = undoService.coTheHoanTac();

    ImGuiIO& io = ImGui::GetIO();
    // Phim tat Ctrl+Z de Undo
    if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Z, false) && canUndo) {
        std::string tb;
        if (undoService.thucHienHoanTac(tb)) showToast(tb, false);
        else showToast(tb, true);
    }

    ImGui::BeginGroup();
    ImGui::TextColored(ImVec4(0.30f, 0.75f, 1.00f, 1.0f), "HE THONG QUAN LY NHA TRO");
    ImGui::SameLine();
    ImGui::TextDisabled("| Nguoi dung: Admin");
    ImGui::EndGroup();

    ImGui::SameLine(ImGui::GetWindowWidth() - 440);

    // Undo button
    if (!canUndo) ImGui::BeginDisabled();
    char undoLabel[64];
    sprintf(undoLabel, "Hoan tac (Ctrl+Z) [%d]", undoCount);
    if (ImGui::Button(undoLabel, ImVec2(170, 26))) {
        std::string tb;
        if (undoService.thucHienHoanTac(tb)) showToast(tb, false);
        else showToast(tb, true);
    }
    if (!canUndo) ImGui::EndDisabled();

    ImGui::SameLine();
    if (ImGui::Button("Dang xuat", ImVec2(100, 26))) {
        isLoggedIn = false;
        loginError = "";
    }

    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.65f, 0.20f, 0.20f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.80f, 0.25f, 0.25f, 1.0f));
    if (ImGui::Button("Luu & Thoat", ImVec2(110, 26))) {
        canLuu = true;
        running = false;
    }
    ImGui::PopStyleColor(2);

    // Toast notification bar
    if (toastTimer > 0.0f && !toastMessage.empty()) {
        ImGui::Separator();
        if (toastIsError) {
            ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "[THONG BAO] %s", toastMessage.c_str());
        } else {
            ImGui::TextColored(ImVec4(0.2f, 0.9f, 0.4f, 1.0f), "[THANH CONG] %s", toastMessage.c_str());
        }
    }
    ImGui::Separator();
}

void ImGuiApp::renderDashboardTab() {
    int tongPhong = 0, phongTrong = 0;
    roomService.demPhong(tongPhong, phongTrong);
    int khachDangO = tenantService.demKhachDangO();
    int choCheckin = checkinService.soLuongDangCho();
    int hoaDonChuaThu = invoiceService.demHoaDonChuaThu();
    double tongNoChuaThu = 0;
    invoiceService.layDanhSachHoaDon(true, tongNoChuaThu);

    ImGui::Spacing();
    ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.9f, 1.0f), "BANG THONG KE CHUNG");
    ImGui::Spacing();

    // 4 Stat Cards
    float cardWidth = (ImGui::GetContentRegionAvail().x - 30) / 4.0f;
    float cardHeight = 85.0f;

    // Card 1: Phong
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.16f, 0.24f, 0.35f, 1.0f));
    ImGui::BeginChild("CardPhong", ImVec2(cardWidth, cardHeight), true);
    ImGui::TextDisabled("TONG SO PHONG");
    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "%d Phong", tongPhong);
    ImGui::Text("Trong: %d  |  Dang o: %d", phongTrong, tongPhong - phongTrong);
    ImGui::EndChild();
    ImGui::PopStyleColor();

    ImGui::SameLine();
    // Card 2: Khach
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.16f, 0.30f, 0.24f, 1.0f));
    ImGui::BeginChild("CardKhach", ImVec2(cardWidth, cardHeight), true);
    ImGui::TextDisabled("KHACH DANG O");
    ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.6f, 1.0f), "%d Nguoi", khachDangO);
    ImGui::Text("Hop dong con hieu luc");
    ImGui::EndChild();
    ImGui::PopStyleColor();

    ImGui::SameLine();
    // Card 3: Hang doi Checkin
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.32f, 0.26f, 0.16f, 1.0f));
    ImGui::BeginChild("CardQueue", ImVec2(cardWidth, cardHeight), true);
    ImGui::TextDisabled("HANG DOI CHECK-IN");
    ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.4f, 1.0f), "%d Khach", choCheckin);
    ImGui::Text("Xep hang cho phong");
    ImGui::EndChild();
    ImGui::PopStyleColor();

    ImGui::SameLine();
    // Card 4: Hoa don chua thu
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.32f, 0.16f, 0.20f, 1.0f));
    ImGui::BeginChild("CardHoaDon", ImVec2(cardWidth, cardHeight), true);
    ImGui::TextDisabled("HOA DON CHUA THU");
    ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "%d Hoa don", hoaDonChuaThu);
    ImGui::Text("No: %s", formatMoney(tongNoChuaThu).c_str());
    ImGui::EndChild();
    ImGui::PopStyleColor();

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // So do phong truc quan (Room Matrix)
    ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.9f, 1.0f), "SO DO PHONG NHA TRO (Click vao phong de xem chi tiet)");
    ImGui::SameLine();
    ImGui::TextDisabled("(Xanh: Trong | Do: Dang thue | Vang: Sua chua)");

    DoublyLinkedList<Room> dsPhong = roomService.layTatCaPhong();
    int col = 0;
    int maxCols = 6;
    float roomBtnW = (ImGui::GetContentRegionAvail().x - 50) / (float)maxCols;

    dsPhong.traverseForward([&](const Room& r) {
        ImVec4 btnColor(0.20f, 0.52f, 0.28f, 1.0f); // Trong
        if (r.getTrangThai() == "Dang thue") {
            btnColor = ImVec4(0.65f, 0.22f, 0.22f, 1.0f);
        } else if (r.getTrangThai() == "Dang sua chua") {
            btnColor = ImVec4(0.65f, 0.50f, 0.15f, 1.0f);
        }

        ImGui::PushStyleColor(ImGuiCol_Button, btnColor);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(btnColor.x + 0.15f, btnColor.y + 0.15f, btnColor.z + 0.15f, 1.0f));

        char btnTxt[64];
        sprintf(btnTxt, "%s\n%.0f m2\n%s", r.getMaPhong().c_str(), r.getDienTich(), r.getTrangThai().c_str());
        if (ImGui::Button(btnTxt, ImVec2(roomBtnW, 65))) {
            strcpy(chiTietMaPhong, r.getMaPhong().c_str());
            showModalChiTietPhong = true;
        }

        ImGui::PopStyleColor(2);

        col++;
        if (col < maxCols) {
            ImGui::SameLine();
        } else {
            col = 0;
        }
    });

    if (dsPhong.isEmpty()) {
        ImGui::TextDisabled("Chua co phong nao trong he thong. Vui long them phong moi.");
    }
}

void ImGuiApp::renderRoomsTab() {
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.15f, 0.55f, 0.45f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.20f, 0.68f, 0.55f, 1.0f));
    if (ImGui::Button("+ Them Phong Mới", ImVec2(160, 28))) {
        bufMaPhong[0] = '\0';
        inputDienTich = 20.0f;
        inputGiaPhong = 2500000.0f;
        showModalThemPhong = true;
    }
    ImGui::PopStyleColor(2);

    ImGui::SameLine();
    ImGui::SetNextItemWidth(200);
    ImGui::InputTextWithHint("##filterPhong", "Tim ma phong...", filterPhong, sizeof(filterPhong));

    ImGui::SameLine();
    ImGui::Checkbox("Chi xem phong trong", &filterChiPhongTrong);

    ImGui::Spacing();

    static ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY;
    if (ImGui::BeginTable("TableRooms", 6, flags, ImVec2(0, ImGui::GetContentRegionAvail().y - 10))) {
        ImGui::TableSetupColumn("Ma Phong", ImGuiTableColumnFlags_WidthFixed, 90.0f);
        ImGui::TableSetupColumn("Dien Tich (m2)", ImGuiTableColumnFlags_WidthFixed, 110.0f);
        ImGui::TableSetupColumn("Gia Co Ban", ImGuiTableColumnFlags_WidthFixed, 140.0f);
        ImGui::TableSetupColumn("Trang Thai", ImGuiTableColumnFlags_WidthFixed, 120.0f);
        ImGui::TableSetupColumn("Khach Thue Hien Tai", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Thao Tac", ImGuiTableColumnFlags_WidthFixed, 180.0f);
        ImGui::TableHeadersRow();

        DoublyLinkedList<Room> dsPhong = roomService.layTatCaPhong();
        dsPhong.traverseForward([&](const Room& r) {
            if (filterChiPhongTrong && !r.isTrong()) return;
            if (!containsIgnoreCase(r.getMaPhong(), filterPhong)) return;

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextColored(ImVec4(0.3f, 0.8f, 1.0f, 1.0f), "%s", r.getMaPhong().c_str());

            ImGui::TableSetColumnIndex(1);
            ImGui::Text("%.1f m2", r.getDienTich());

            ImGui::TableSetColumnIndex(2);
            ImGui::Text("%s", formatMoney(r.getGiaCoBan()).c_str());

            ImGui::TableSetColumnIndex(3);
            if (r.isTrong()) {
                ImGui::TextColored(ImVec4(0.3f, 0.9f, 0.4f, 1.0f), "[TRONG]");
            } else if (r.getTrangThai() == "Dang thue") {
                ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "[DANG THUE]");
            } else {
                ImGui::TextColored(ImVec4(0.9f, 0.8f, 0.3f, 1.0f), "[SUA CHUA]");
            }

            ImGui::TableSetColumnIndex(4);
            Tenant t;
            if (tenantService.timKhachDangOTheoPhong(r.getMaPhong(), t)) {
                ImGui::Text("%s (%s - %s)", t.getHoTen().c_str(), t.getMaNguoiThue().c_str(), t.getSoDienThoai().c_str());
            } else {
                ImGui::TextDisabled("---");
            }

            ImGui::TableSetColumnIndex(5);
            ImGui::PushID(r.getMaPhong().c_str());
            if (ImGui::SmallButton("Chi tiet")) {
                strcpy(chiTietMaPhong, r.getMaPhong().c_str());
                showModalChiTietPhong = true;
            }
            ImGui::SameLine();
            if (ImGui::SmallButton("Sua")) {
                strcpy(editMaPhong, r.getMaPhong().c_str());
                editDienTich = (float)r.getDienTich();
                editGiaPhong = (float)r.getGiaCoBan();
                if (r.getTrangThai() == "Trong") editTrangThaiIdx = 0;
                else if (r.getTrangThai() == "Dang thue") editTrangThaiIdx = 1;
                else editTrangThaiIdx = 2;
                showModalSuaPhong = true;
            }
            ImGui::SameLine();
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.6f, 0.2f, 0.2f, 1.0f));
            if (ImGui::SmallButton("Xoa")) {
                confirmDeleteType = "PHONG";
                confirmDeleteId = r.getMaPhong();
                confirmDeletePrompt = "Ban co chac chan muon xoa phong " + r.getMaPhong() + "?";
                showModalConfirmDelete = true;
            }
            ImGui::PopStyleColor();
            ImGui::PopID();
        });

        ImGui::EndTable();
    }
}

void ImGuiApp::renderTenantsTab() {
    ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.4f, 1.0f), "HANG DOI DANG KY CHECK-IN (QUEUE)");
    ImGui::SameLine();
    if (ImGui::Button("+ Dang Ky Check-in Mới")) {
        regHoTen[0] = '\0';
        regCccd[0] = '\0';
        regSdt[0] = '\0';
        showModalDangKyCheckin = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("Duyet Check-in Khach Dau Hang")) {
        Tenant dauHang;
        if (checkinService.layKhachDauHang(dauHang)) {
            DoublyLinkedList<Room> trong = roomService.layPhongTrong();
            if (!trong.isEmpty()) {
                trong.traverseForward([&](const Room& x) { if (checkinMaPhong[0] == '\0') strcpy(checkinMaPhong, x.getMaPhong().c_str()); });
            }
            showModalXuLyCheckin = true;
        } else {
            showToast("Khong co khach nao trong hang doi!", true);
        }
    }

    DoublyLinkedList<Tenant> dsCho = checkinService.layDanhSachHangDoi();
    if (ImGui::BeginTable("TableQueue", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg, ImVec2(0, 110))) {
        ImGui::TableSetupColumn("STT", ImGuiTableColumnFlags_WidthFixed, 40.0f);
        ImGui::TableSetupColumn("Ma Khach", ImGuiTableColumnFlags_WidthFixed, 90.0f);
        ImGui::TableSetupColumn("Ho Ten", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("CCCD", ImGuiTableColumnFlags_WidthFixed, 130.0f);
        ImGui::TableSetupColumn("So Dien Thoai", ImGuiTableColumnFlags_WidthFixed, 120.0f);
        ImGui::TableHeadersRow();

        int stt = 1;
        dsCho.traverseForward([&](const Tenant& t) {
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0); ImGui::Text("%d", stt++);
            ImGui::TableSetColumnIndex(1); ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.4f, 1.0f), "%s", t.getMaNguoiThue().c_str());
            ImGui::TableSetColumnIndex(2); ImGui::Text("%s", t.getHoTen().c_str());
            ImGui::TableSetColumnIndex(3); ImGui::Text("%s", t.getCccd().c_str());
            ImGui::TableSetColumnIndex(4); ImGui::Text("%s", t.getSoDienThoai().c_str());
        });
        ImGui::EndTable();
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::TextColored(ImVec4(0.4f, 0.9f, 0.6f, 1.0f), "DANH SACH KHACH THUE (TENANTS)");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(180);
    ImGui::InputTextWithHint("##filterKhach", "Tim ten, CCCD, phong...", filterKhach, sizeof(filterKhach));
    ImGui::SameLine();
    ImGui::Checkbox("Chi khach dang o", &filterChiKhachDangO);

    if (ImGui::BeginTable("TableTenants", 8, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY, ImVec2(0, ImGui::GetContentRegionAvail().y - 10))) {
        ImGui::TableSetupColumn("Ma Khach", ImGuiTableColumnFlags_WidthFixed, 80.0f);
        ImGui::TableSetupColumn("Ho Ten", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("CCCD", ImGuiTableColumnFlags_WidthFixed, 110.0f);
        ImGui::TableSetupColumn("SĐT", ImGuiTableColumnFlags_WidthFixed, 100.0f);
        ImGui::TableSetupColumn("Phong", ImGuiTableColumnFlags_WidthFixed, 70.0f);
        ImGui::TableSetupColumn("Tien Coc", ImGuiTableColumnFlags_WidthFixed, 120.0f);
        ImGui::TableSetupColumn("Trang Thai", ImGuiTableColumnFlags_WidthFixed, 100.0f);
        ImGui::TableSetupColumn("Thao Tac", ImGuiTableColumnFlags_WidthFixed, 160.0f);
        ImGui::TableHeadersRow();

        DoublyLinkedList<Tenant> dsKhach = tenantService.layDanhSachKhach(filterChiKhachDangO);
        dsKhach.traverseForward([&](const Tenant& t) {
            std::string searchBuf = t.getHoTen() + " " + t.getCccd() + " " + t.getMaPhong() + " " + t.getMaNguoiThue();
            if (!containsIgnoreCase(searchBuf, filterKhach)) return;

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0); ImGui::TextColored(ImVec4(0.4f, 0.9f, 0.6f, 1.0f), "%s", t.getMaNguoiThue().c_str());
            ImGui::TableSetColumnIndex(1); ImGui::Text("%s", t.getHoTen().c_str());
            ImGui::TableSetColumnIndex(2); ImGui::Text("%s", t.getCccd().c_str());
            ImGui::TableSetColumnIndex(3); ImGui::Text("%s", t.getSoDienThoai().c_str());
            ImGui::TableSetColumnIndex(4); ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "%s", t.getMaPhong().c_str());
            ImGui::TableSetColumnIndex(5); ImGui::Text("%s", formatMoney(t.getTienCoc()).c_str());
            ImGui::TableSetColumnIndex(6);
            if (t.getTrangThai() == "Dang o") {
                ImGui::TextColored(ImVec4(0.3f, 0.9f, 0.4f, 1.0f), "Dang o");
            } else {
                ImGui::TextDisabled("Da tra phong");
            }

            ImGui::TableSetColumnIndex(7);
            ImGui::PushID(t.getMaNguoiThue().c_str());
            if (ImGui::SmallButton("Sua")) {
                strcpy(editMaKhach, t.getMaNguoiThue().c_str());
                strcpy(editTenKhach, t.getHoTen().c_str());
                strcpy(editCccdKhach, t.getCccd().c_str());
                strcpy(editSdtKhach, t.getSoDienThoai().c_str());
                showModalSuaKhach = true;
            }
            ImGui::SameLine();
            if (t.getTrangThai() == "Dang o") {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.7f, 0.4f, 0.1f, 1.0f));
                if (ImGui::SmallButton("Tra phong")) {
                    strcpy(checkoutMaKhach, t.getMaNguoiThue().c_str());
                    showModalTraPhong = true;
                }
                ImGui::PopStyleColor();
            } else {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.6f, 0.2f, 0.2f, 1.0f));
                if (ImGui::SmallButton("Xoa")) {
                    confirmDeleteType = "KHACH";
                    confirmDeleteId = t.getMaNguoiThue();
                    confirmDeletePrompt = "Xac nhan xoa ho so khach: " + t.getHoTen() + "?";
                    showModalConfirmDelete = true;
                }
                ImGui::PopStyleColor();
            }
            ImGui::PopID();
        });

        ImGui::EndTable();
    }
}

void ImGuiApp::renderContractsTab() {
    ImGui::SetNextItemWidth(200);
    ImGui::InputTextWithHint("##filterHD", "Tim hop dong, phong, khach...", filterHopDong, sizeof(filterHopDong));
    ImGui::SameLine();
    ImGui::Checkbox("Chi con hieu luc", &filterChiHDConHieuLuc);

    ImGui::Spacing();

    if (ImGui::BeginTable("TableContracts", 8, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY, ImVec2(0, ImGui::GetContentRegionAvail().y - 10))) {
        ImGui::TableSetupColumn("Ma Hop Dong", ImGuiTableColumnFlags_WidthFixed, 100.0f);
        ImGui::TableSetupColumn("Ma Phong", ImGuiTableColumnFlags_WidthFixed, 80.0f);
        ImGui::TableSetupColumn("Ma Khach", ImGuiTableColumnFlags_WidthFixed, 90.0f);
        ImGui::TableSetupColumn("Ngay Bat Dau", ImGuiTableColumnFlags_WidthFixed, 100.0f);
        ImGui::TableSetupColumn("Thoi Han", ImGuiTableColumnFlags_WidthFixed, 80.0f);
        ImGui::TableSetupColumn("Tien Coc", ImGuiTableColumnFlags_WidthFixed, 120.0f);
        ImGui::TableSetupColumn("Trang Thai", ImGuiTableColumnFlags_WidthFixed, 110.0f);
        ImGui::TableSetupColumn("Thao Tac", ImGuiTableColumnFlags_WidthFixed, 180.0f);
        ImGui::TableHeadersRow();

        DoublyLinkedList<Contract> dsHD = contractService.layDanhSachHopDong(filterChiHDConHieuLuc);
        dsHD.traverseForward([&](const Contract& c) {
            std::string searchBuf = c.getMaHopDong() + " " + c.getMaPhong() + " " + c.getMaNguoiThue();
            if (!containsIgnoreCase(searchBuf, filterHopDong)) return;

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0); ImGui::TextColored(ImVec4(0.8f, 0.5f, 1.0f, 1.0f), "%s", c.getMaHopDong().c_str());
            ImGui::TableSetColumnIndex(1); ImGui::Text("%s", c.getMaPhong().c_str());
            ImGui::TableSetColumnIndex(2); ImGui::Text("%s", c.getMaNguoiThue().c_str());
            ImGui::TableSetColumnIndex(3); ImGui::Text("%s", c.getNgayBatDau().c_str());
            ImGui::TableSetColumnIndex(4); ImGui::Text("%d thang", c.getThoiHan());
            ImGui::TableSetColumnIndex(5); ImGui::Text("%s", formatMoney(c.getTienCoc()).c_str());
            ImGui::TableSetColumnIndex(6);
            if (c.isConHieuLuc()) {
                ImGui::TextColored(ImVec4(0.3f, 0.9f, 0.4f, 1.0f), "Con hieu luc");
            } else {
                ImGui::TextDisabled("Da ket thuc");
            }

            ImGui::TableSetColumnIndex(7);
            ImGui::PushID(c.getMaHopDong().c_str());
            if (c.isConHieuLuc()) {
                if (ImGui::SmallButton("Gia han")) {
                    strcpy(giaHanMaHD, c.getMaHopDong().c_str());
                    giaHanSoThang = 6;
                    showModalGiaHan = true;
                }
                ImGui::SameLine();
                if (ImGui::SmallButton("Sua coc")) {
                    strcpy(suaCocMaHD, c.getMaHopDong().c_str());
                    suaCocTien = (float)c.getTienCoc();
                    showModalSuaCoc = true;
                }
            } else {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.6f, 0.2f, 0.2f, 1.0f));
                if (ImGui::SmallButton("Xoa")) {
                    confirmDeleteType = "HOPDONG";
                    confirmDeleteId = c.getMaHopDong();
                    confirmDeletePrompt = "Xac nhan xoa hop dong " + c.getMaHopDong() + "?";
                    showModalConfirmDelete = true;
                }
                ImGui::PopStyleColor();
            }
            ImGui::PopID();
        });

        ImGui::EndTable();
    }
}

void ImGuiApp::renderInvoicesTab() {
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.5f, 0.7f, 1.0f));
    if (ImGui::Button("+ Lap Hoa Don Mới", ImVec2(160, 28))) {
        hdMaPhong[0] = '\0';
        showModalLapHoaDon = true;
    }
    ImGui::PopStyleColor();

    ImGui::SameLine();
    ImGui::SetNextItemWidth(160);
    ImGui::InputTextWithHint("##filterHDN", "Tim ma HD, thang...", filterHoaDon, sizeof(filterHoaDon));

    ImGui::SameLine();
    ImGui::SetNextItemWidth(120);
    ImGui::InputTextWithHint("##filterPhongHD", "Loc theo phong...", filterHoaDonTheoPhong, sizeof(filterHoaDonTheoPhong));

    ImGui::SameLine();
    ImGui::Checkbox("Chi hoa don chua thu", &filterChiHoaDonChuaThu);

    double tongChuaThu = 0;
    invoiceService.layDanhSachHoaDon(true, tongChuaThu);
    ImGui::SameLine(ImGui::GetWindowWidth() - 250);
    ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "No chua thu: %s", formatMoney(tongChuaThu).c_str());

    ImGui::Spacing();

    if (ImGui::BeginTable("TableInvoices", 9, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY, ImVec2(0, ImGui::GetContentRegionAvail().y - 10))) {
        ImGui::TableSetupColumn("Ma HD", ImGuiTableColumnFlags_WidthFixed, 80.0f);
        ImGui::TableSetupColumn("Phong", ImGuiTableColumnFlags_WidthFixed, 60.0f);
        ImGui::TableSetupColumn("Thang", ImGuiTableColumnFlags_WidthFixed, 70.0f);
        ImGui::TableSetupColumn("Dien (Cu -> Moi)", ImGuiTableColumnFlags_WidthFixed, 110.0f);
        ImGui::TableSetupColumn("Nuoc (Cu -> Moi)", ImGuiTableColumnFlags_WidthFixed, 110.0f);
        ImGui::TableSetupColumn("Tien Dien+Nuoc", ImGuiTableColumnFlags_WidthFixed, 120.0f);
        ImGui::TableSetupColumn("Tong Cong", ImGuiTableColumnFlags_WidthFixed, 130.0f);
        ImGui::TableSetupColumn("Trang Thai", ImGuiTableColumnFlags_WidthFixed, 110.0f);
        ImGui::TableSetupColumn("Thao Tac", ImGuiTableColumnFlags_WidthFixed, 180.0f);
        ImGui::TableHeadersRow();

        double dummyTong = 0;
        DoublyLinkedList<Invoice> dsHD = invoiceService.layDanhSachHoaDon(filterChiHoaDonChuaThu, dummyTong);
        dsHD.traverseForward([&](const Invoice& h) {
            std::string searchBuf = h.getMaHoaDon() + " " + h.getMaPhong() + " " + h.getThangNam();
            if (!containsIgnoreCase(searchBuf, filterHoaDon)) return;
            if (filterHoaDonTheoPhong[0] != '\0' && !containsIgnoreCase(h.getMaPhong(), filterHoaDonTheoPhong)) return;

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0); ImGui::TextColored(ImVec4(0.3f, 0.8f, 1.0f, 1.0f), "%s", h.getMaHoaDon().c_str());
            ImGui::TableSetColumnIndex(1); ImGui::Text("%s", h.getMaPhong().c_str());
            ImGui::TableSetColumnIndex(2); ImGui::Text("%s", h.getThangNam().c_str());
            ImGui::TableSetColumnIndex(3); ImGui::Text("%.0f -> %.0f", h.getChiSoDienCu(), h.getChiSoDienMoi());
            ImGui::TableSetColumnIndex(4); ImGui::Text("%.0f -> %.0f", h.getChiSoNuocCu(), h.getChiSoNuocMoi());
            ImGui::TableSetColumnIndex(5); ImGui::Text("%s", formatMoney(h.tinhTienDien() + h.tinhTienNuoc()).c_str());
            ImGui::TableSetColumnIndex(6); ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.3f, 1.0f), "%s", formatMoney(h.tinhTongTien()).c_str());
            ImGui::TableSetColumnIndex(7);
            if (h.isDaThanhToan()) {
                ImGui::TextColored(ImVec4(0.3f, 0.9f, 0.4f, 1.0f), "[DA THU]");
            } else {
                ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "[CHUA THU]");
            }

            ImGui::TableSetColumnIndex(8);
            ImGui::PushID(h.getMaHoaDon().c_str());
            if (!h.isDaThanhToan()) {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.6f, 0.3f, 1.0f));
                if (ImGui::SmallButton("Thu tien")) {
                    Invoice hdDone;
                    std::string err;
                    if (invoiceService.thanhToanHoaDon(h.getMaHoaDon(), hdDone, err)) {
                        showToast("Da thu tien hoa don " + h.getMaHoaDon());
                    } else {
                        showToast(err, true);
                    }
                }
                ImGui::PopStyleColor();
                ImGui::SameLine();
                if (ImGui::SmallButton("Sua chi so")) {
                    strcpy(suaChiSoMaHD, h.getMaHoaDon().c_str());
                    suaChiSoDienCu = (float)h.getChiSoDienCu();
                    suaChiSoDienMoi = (float)h.getChiSoDienMoi();
                    suaChiSoNuocCu = (float)h.getChiSoNuocCu();
                    suaChiSoNuocMoi = (float)h.getChiSoNuocMoi();
                    showModalSuaChiSoHD = true;
                }
                ImGui::SameLine();
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.6f, 0.2f, 0.2f, 1.0f));
                if (ImGui::SmallButton("Xoa")) {
                    confirmDeleteType = "HOADON";
                    confirmDeleteId = h.getMaHoaDon();
                    confirmDeletePrompt = "Xac nhan xoa hoa don " + h.getMaHoaDon() + "?";
                    showModalConfirmDelete = true;
                }
                ImGui::PopStyleColor();
            } else {
                ImGui::TextDisabled("Da hoan tat");
            }
            ImGui::PopID();
        });

        ImGui::EndTable();
    }
}

void ImGuiApp::renderServicesTab() {
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.5f, 0.4f, 1.0f));
    if (ImGui::Button("+ Them Dich Vu Mới", ImVec2(160, 28))) {
        dvTen[0] = '\0';
        dvDonGia = 50000;
        showModalThemDichVu = true;
    }
    ImGui::PopStyleColor();

    ImGui::Spacing();

    if (ImGui::BeginTable("TableServices", 4, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY, ImVec2(0, ImGui::GetContentRegionAvail().y - 10))) {
        ImGui::TableSetupColumn("Ma Dich Vu", ImGuiTableColumnFlags_WidthFixed, 100.0f);
        ImGui::TableSetupColumn("Ten Dich Vu", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Don Gia", ImGuiTableColumnFlags_WidthFixed, 150.0f);
        ImGui::TableSetupColumn("Thao Tac", ImGuiTableColumnFlags_WidthFixed, 140.0f);
        ImGui::TableHeadersRow();

        DoublyLinkedList<Service> dsDV = dichVuService.layDanhSachDichVu();
        dsDV.traverseForward([&](const Service& s) {
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0); ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "%s", s.getMaDichVu().c_str());
            ImGui::TableSetColumnIndex(1); ImGui::Text("%s", s.getTenDichVu().c_str());
            ImGui::TableSetColumnIndex(2); ImGui::Text("%s", formatMoney(s.getDonGia()).c_str());
            ImGui::TableSetColumnIndex(3);
            ImGui::PushID(s.getMaDichVu().c_str());
            if (ImGui::SmallButton("Sua")) {
                strcpy(dvSuaMa, s.getMaDichVu().c_str());
                strcpy(dvSuaTen, s.getTenDichVu().c_str());
                dvSuaDonGia = (float)s.getDonGia();
                showModalSuaDichVu = true;
            }
            ImGui::SameLine();
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.6f, 0.2f, 0.2f, 1.0f));
            if (ImGui::SmallButton("Xoa")) {
                confirmDeleteType = "DICHVU";
                confirmDeleteId = s.getMaDichVu();
                confirmDeletePrompt = "Xac nhan xoa dich vu " + s.getTenDichVu() + "?";
                showModalConfirmDelete = true;
            }
            ImGui::PopStyleColor();
            ImGui::PopID();
        });

        ImGui::EndTable();
    }
}

void ImGuiApp::renderModals() {
    // 1. Modal Them Phong
    if (showModalThemPhong) ImGui::OpenPopup("Them Phong Mới");
    if (ImGui::BeginPopupModal("Them Phong Mới", &showModalThemPhong, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Nhap thong tin phong can them:");
        ImGui::Spacing();
        ImGui::InputText("Ma Phong (vi du: P101)", bufMaPhong, sizeof(bufMaPhong));
        ImGui::InputFloat("Dien tich (m2)", &inputDienTich, 1.0f, 5.0f, "%.1f");
        ImGui::InputFloat("Gia co ban (VND)", &inputGiaPhong, 100000.0f, 500000.0f, "%.0f");

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (ImGui::Button("Luu Phong", ImVec2(120, 0))) {
            std::string ma = bufMaPhong;
            if (ma.empty()) {
                showToast("Ma phong khong duoc de trong!", true);
            } else {
                Room pMoi;
                std::string err;
                if (roomService.themPhong(ma, inputDienTich, inputGiaPhong, pMoi, err)) {
                    showToast("Them phong " + ma + " thanh cong!");
                    showModalThemPhong = false;
                    ImGui::CloseCurrentPopup();
                } else {
                    showToast(err, true);
                }
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Huy", ImVec2(120, 0))) {
            showModalThemPhong = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // 2. Modal Sua Phong
    if (showModalSuaPhong) ImGui::OpenPopup("Sua Thong Tin Phong");
    if (ImGui::BeginPopupModal("Sua Thong Tin Phong", &showModalSuaPhong, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Chinh sua phong: %s", editMaPhong);
        ImGui::Spacing();
        ImGui::InputFloat("Dien tich (m2)", &editDienTich, 1.0f, 5.0f, "%.1f");
        ImGui::InputFloat("Gia co ban (VND)", &editGiaPhong, 100000.0f, 500000.0f, "%.0f");

        const char* trangThaiList[] = { "Trong", "Dang thue", "Dang sua chua" };
        ImGui::Combo("Trang thai", &editTrangThaiIdx, trangThaiList, IM_ARRAYSIZE(trangThaiList));

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (ImGui::Button("Cap Nhat", ImVec2(120, 0))) {
            Room pMoi;
            std::string err;
            if (roomService.suaPhong(editMaPhong, editDienTich, editGiaPhong, trangThaiList[editTrangThaiIdx], pMoi, err)) {
                showToast("Cap nhat phong " + std::string(editMaPhong) + " thanh cong!");
                showModalSuaPhong = false;
                ImGui::CloseCurrentPopup();
            } else {
                showToast(err, true);
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Huy", ImVec2(120, 0))) {
            showModalSuaPhong = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // 3. Modal Chi Tiet Phong
    if (showModalChiTietPhong) ImGui::OpenPopup("Chi Tiet Phong Tro");
    if (ImGui::BeginPopupModal("Chi Tiet Phong Tro", &showModalChiTietPhong, ImGuiWindowFlags_AlwaysAutoResize)) {
        Room r;
        if (roomService.timPhong(chiTietMaPhong, r)) {
            ImGui::TextColored(ImVec4(0.3f, 0.8f, 1.0f, 1.0f), "THONG TIN PHONG: %s", r.getMaPhong().c_str());
            ImGui::Text("Dien tich: %.1f m2  |  Gia co ban: %s", r.getDienTich(), formatMoney(r.getGiaCoBan()).c_str());
            ImGui::Text("Trang thai: %s", r.getTrangThai().c_str());
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            Tenant t;
            if (tenantService.timKhachDangOTheoPhong(r.getMaPhong(), t)) {
                ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.6f, 1.0f), "KHACH DANG THUE:");
                ImGui::Text("Ho ten: %s (%s)", t.getHoTen().c_str(), t.getMaNguoiThue().c_str());
                ImGui::Text("CCCD: %s  |  SDT: %s", t.getCccd().c_str(), t.getSoDienThoai().c_str());
                ImGui::Text("Tien coc giu: %s", formatMoney(t.getTienCoc()).c_str());
            } else {
                ImGui::TextDisabled("Hien tai khong co nguoi thue phong nay.");
            }

            int nChuaThu = invoiceService.demHoaDonChuaThuCuaPhong(r.getMaPhong());
            ImGui::Spacing();
            if (nChuaThu > 0) {
                ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "Hoa don chua thanh toan: %d hoa don", nChuaThu);
            } else {
                ImGui::TextColored(ImVec4(0.3f, 0.9f, 0.4f, 1.0f), "Tat ca hoa don cua phong da duoc thanh toan day du.");
            }
        }
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();
        if (ImGui::Button("Dong", ImVec2(120, 0))) {
            showModalChiTietPhong = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // 4. Modal Dang Ky Checkin
    if (showModalDangKyCheckin) ImGui::OpenPopup("Dang Ky Xep Hang Check-in");
    if (ImGui::BeginPopupModal("Dang Ky Xep Hang Check-in", &showModalDangKyCheckin, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Nhap thong tin khach xep hang cho phong:");
        ImGui::Spacing();
        ImGui::InputText("Ho va Ten", regHoTen, sizeof(regHoTen));
        ImGui::InputText("So CCCD", regCccd, sizeof(regCccd));
        ImGui::InputText("So Dien Thoai", regSdt, sizeof(regSdt));

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (ImGui::Button("Dang Ky", ImVec2(120, 0))) {
            std::string ten = regHoTen, cccd = regCccd, sdt = regSdt;
            if (ten.empty() || cccd.empty() || sdt.empty()) {
                showToast("Vui long dien day du thong tin khach!", true);
            } else {
                std::string maKhach;
                int viTri = 0;
                std::string err;
                if (checkinService.dangKyCheckin(ten, cccd, sdt, maKhach, viTri, err)) {
                    showToast("Khach " + ten + " da vao hang doi (Vi tri: " + std::to_string(viTri) + ")");
                    showModalDangKyCheckin = false;
                    ImGui::CloseCurrentPopup();
                } else {
                    showToast(err, true);
                }
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Huy", ImVec2(120, 0))) {
            showModalDangKyCheckin = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // 5. Modal Xu Ly Checkin
    if (showModalXuLyCheckin) ImGui::OpenPopup("Duyet Check-in Nhan Phong");
    if (ImGui::BeginPopupModal("Duyet Check-in Nhan Phong", &showModalXuLyCheckin, ImGuiWindowFlags_AlwaysAutoResize)) {
        Tenant dauHang;
        checkinService.layKhachDauHang(dauHang);
        ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.4f, 1.0f), "Khach nhan phong: %s (%s)", dauHang.getHoTen().c_str(), dauHang.getMaNguoiThue().c_str());
        ImGui::Spacing();

        ImGui::InputText("Ma Phong Nhan", checkinMaPhong, sizeof(checkinMaPhong));
        ImGui::InputText("Ngay Bat Dau (YYYY-MM-DD)", checkinNgay, sizeof(checkinNgay));
        ImGui::InputInt("Thoi Han (Thang)", &checkinThoiHan);
        ImGui::InputFloat("Tien Coc (VND)", &checkinCoc, 100000.0f, 500000.0f, "%.0f");

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (ImGui::Button("Xac Nhan Nhan Phong", ImVec2(160, 0))) {
            Tenant tTao;
            Contract cTao;
            std::string err;
            if (checkinService.xuLyCheckin(checkinMaPhong, checkinNgay, checkinThoiHan, checkinCoc, tTao, cTao, err)) {
                showToast("Check-in thanh cong! Phong " + std::string(checkinMaPhong) + " da co nguoi o.");
                showModalXuLyCheckin = false;
                ImGui::CloseCurrentPopup();
            } else {
                showToast(err, true);
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Huy", ImVec2(120, 0))) {
            showModalXuLyCheckin = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // 6. Modal Sua Khach
    if (showModalSuaKhach) ImGui::OpenPopup("Sua Thong Tin Khach Thue");
    if (ImGui::BeginPopupModal("Sua Thong Tin Khach Thue", &showModalSuaKhach, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Chinh sua khach: %s", editMaKhach);
        ImGui::Spacing();
        ImGui::InputText("Ho Ten", editTenKhach, sizeof(editTenKhach));
        ImGui::InputText("CCCD", editCccdKhach, sizeof(editCccdKhach));
        ImGui::InputText("So Dien Thoai", editSdtKhach, sizeof(editSdtKhach));

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (ImGui::Button("Luu Thay Doi", ImVec2(120, 0))) {
            std::string err;
            if (tenantService.suaKhach(editMaKhach, editTenKhach, editCccdKhach, editSdtKhach, err)) {
                showToast("Cap nhat thong tin khach thanh cong!");
                showModalSuaKhach = false;
                ImGui::CloseCurrentPopup();
            } else {
                showToast(err, true);
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Huy", ImVec2(120, 0))) {
            showModalSuaKhach = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // 7. Modal Tra Phong
    if (showModalTraPhong) ImGui::OpenPopup("Xac Nhan Tra Phong");
    if (ImGui::BeginPopupModal("Xac Nhan Tra Phong", &showModalTraPhong, ImGuiWindowFlags_AlwaysAutoResize)) {
        Tenant t;
        tenantService.timKhachTheoMa(checkoutMaKhach, t);
        int chuaThu = invoiceService.demHoaDonChuaThuCuaPhong(t.getMaPhong());

        ImGui::Text("Xac nhan lam thu tuc tra phong cho khach: %s", t.getHoTen().c_str());
        ImGui::Text("Phong: %s | Tien coc: %s", t.getMaPhong().c_str(), formatMoney(t.getTienCoc()).c_str());

        if (chuaThu > 0) {
            ImGui::Spacing();
            ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "CANH BAO: Phong nay con %d hoa don chua thanh toan!", chuaThu);
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (ImGui::Button("Xac Nhan Tra Phong", ImVec2(160, 0))) {
            std::string phongTra;
            double cocHoan = 0;
            int soHD = 0;
            std::string err;
            if (checkinService.traPhong(checkoutMaKhach, phongTra, cocHoan, soHD, err)) {
                showToast("Tra phong thanh cong! Phong " + phongTra + " tro ve trang thai Trong. Hoan coc: " + formatMoney(cocHoan));
                showModalTraPhong = false;
                ImGui::CloseCurrentPopup();
            } else {
                showToast(err, true);
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Huy", ImVec2(120, 0))) {
            showModalTraPhong = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // 8. Modal Gia Han Hop Dong
    if (showModalGiaHan) ImGui::OpenPopup("Gia Han Hop Dong");
    if (ImGui::BeginPopupModal("Gia Han Hop Dong", &showModalGiaHan, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Gia han hop dong: %s", giaHanMaHD);
        ImGui::Spacing();
        ImGui::InputInt("So thang gia han them", &giaHanSoThang);

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (ImGui::Button("Xac Nhan", ImVec2(120, 0))) {
            int thoiHanMoi = 0;
            std::string err;
            if (contractService.giaHanHopDong(giaHanMaHD, giaHanSoThang, thoiHanMoi, err)) {
                showToast("Gia han thanh cong! Thoi han moi: " + std::to_string(thoiHanMoi) + " thang.");
                showModalGiaHan = false;
                ImGui::CloseCurrentPopup();
            } else {
                showToast(err, true);
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Huy", ImVec2(120, 0))) {
            showModalGiaHan = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // 9. Modal Sua Tien Coc Hop Dong
    if (showModalSuaCoc) ImGui::OpenPopup("Sua Tien Coc Hop Dong");
    if (ImGui::BeginPopupModal("Sua Tien Coc Hop Dong", &showModalSuaCoc, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Chinh sua tien coc cho hop dong: %s", suaCocMaHD);
        ImGui::Spacing();
        ImGui::InputFloat("Tien coc moi (VND)", &suaCocTien, 100000.0f, 500000.0f, "%.0f");

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (ImGui::Button("Cap Nhat", ImVec2(120, 0))) {
            std::string err;
            if (contractService.suaTienCoc(suaCocMaHD, suaCocTien, err)) {
                showToast("Cap nhat tien coc thanh cong: " + formatMoney(suaCocTien));
                showModalSuaCoc = false;
                ImGui::CloseCurrentPopup();
            } else {
                showToast(err, true);
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Huy", ImVec2(120, 0))) {
            showModalSuaCoc = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // 10. Modal Lap Hoa Don
    if (showModalLapHoaDon) ImGui::OpenPopup("Lap Hoa Don Thang Mới");
    if (ImGui::BeginPopupModal("Lap Hoa Don Thang Mới", &showModalLapHoaDon, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Nhap thong tin lap hoa don:");
        ImGui::Spacing();
        if (ImGui::InputText("Ma Phong", hdMaPhong, sizeof(hdMaPhong))) {
            Room r;
            if (roomService.timPhong(hdMaPhong, r)) {
                hdGiaPhong = (float)r.getGiaCoBan();
            }
            bool coCu = false;
            std::string thangCu;
            double dCu = 0, nCu = 0;
            invoiceService.timChiSoCuMoiNhat(hdMaPhong, coCu, thangCu, dCu, nCu);
            if (coCu) {
                hdDienCu = (float)dCu;
                hdNuocCu = (float)nCu;
            }
        }
        ImGui::InputText("Thang/Nam (YYYY-MM)", hdThangNam, sizeof(hdThangNam));
        ImGui::InputFloat("Chi so Dien cu", &hdDienCu, 1.0f, 10.0f, "%.0f");
        ImGui::InputFloat("Chi so Dien moi", &hdDienMoi, 1.0f, 10.0f, "%.0f");
        ImGui::InputFloat("Chi so Nuoc cu", &hdNuocCu, 1.0f, 10.0f, "%.0f");
        ImGui::InputFloat("Chi so Nuoc moi", &hdNuocMoi, 1.0f, 10.0f, "%.0f");
        ImGui::InputFloat("Don gia Dien (VND/kWh)", &hdDonGiaDien, 100.0f, 500.0f, "%.0f");
        ImGui::InputFloat("Don gia Nuoc (VND/m3)", &hdDonGiaNuoc, 1000.0f, 5000.0f, "%.0f");
        ImGui::InputFloat("Tien phong (VND)", &hdGiaPhong, 100000.0f, 500000.0f, "%.0f");

        double tienDien = (hdDienMoi > hdDienCu) ? (hdDienMoi - hdDienCu) * hdDonGiaDien : 0;
        double tienNuoc = (hdNuocMoi > hdNuocCu) ? (hdNuocMoi - hdNuocCu) * hdDonGiaNuoc : 0;
        double tongTamTinh = tienDien + tienNuoc + hdGiaPhong;
        ImGui::Spacing();
        ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.3f, 1.0f), "Tam tinh: %s", formatMoney(tongTamTinh).c_str());

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (ImGui::Button("Lap Hoa Don", ImVec2(140, 0))) {
            Invoice hdMoi;
            std::string err;
            if (invoiceService.lapHoaDon(hdMaPhong, hdThangNam, hdDienCu, hdDienMoi, hdNuocCu, hdNuocMoi, hdDonGiaDien, hdDonGiaNuoc, hdGiaPhong, hdMoi, err)) {
                showToast("Lap hoa don " + hdMoi.getMaHoaDon() + " thanh cong!");
                showModalLapHoaDon = false;
                ImGui::CloseCurrentPopup();
            } else {
                showToast(err, true);
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Huy", ImVec2(120, 0))) {
            showModalLapHoaDon = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // 11. Modal Sua Chi So Hoa Don
    if (showModalSuaChiSoHD) ImGui::OpenPopup("Sua Chi So Hoa Don");
    if (ImGui::BeginPopupModal("Sua Chi So Hoa Don", &showModalSuaChiSoHD, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Chinh sua chi so cho hoa don: %s", suaChiSoMaHD);
        ImGui::Text("Dien cu: %.0f  |  Nuoc cu: %.0f", suaChiSoDienCu, suaChiSoNuocCu);
        ImGui::Spacing();

        ImGui::InputFloat("Chi so Dien moi", &suaChiSoDienMoi, 1.0f, 10.0f, "%.0f");
        ImGui::InputFloat("Chi so Nuoc moi", &suaChiSoNuocMoi, 1.0f, 10.0f, "%.0f");

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (ImGui::Button("Cap Nhat", ImVec2(120, 0))) {
            Invoice hdCapNhat;
            std::string err;
            if (invoiceService.suaChiSoHoaDon(suaChiSoMaHD, suaChiSoDienMoi, suaChiSoNuocMoi, hdCapNhat, err)) {
                showToast("Cap nhat chi so hoa don thanh cong! Tong tien moi: " + formatMoney(hdCapNhat.tinhTongTien()));
                showModalSuaChiSoHD = false;
                ImGui::CloseCurrentPopup();
            } else {
                showToast(err, true);
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Huy", ImVec2(120, 0))) {
            showModalSuaChiSoHD = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // 12. Modal Them Dich Vu
    if (showModalThemDichVu) ImGui::OpenPopup("Them Dich Vu");
    if (ImGui::BeginPopupModal("Them Dich Vu", &showModalThemDichVu, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::InputText("Ten Dich Vu", dvTen, sizeof(dvTen));
        ImGui::InputFloat("Don Gia (VND)", &dvDonGia, 5000.0f, 20000.0f, "%.0f");

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (ImGui::Button("Them", ImVec2(120, 0))) {
            Service s;
            if (dichVuService.themDichVu(dvTen, dvDonGia, s)) {
                showToast("Them dich vu " + std::string(dvTen) + " thanh cong!");
                showModalThemDichVu = false;
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Huy", ImVec2(120, 0))) {
            showModalThemDichVu = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // 13. Modal Sua Dich Vu
    if (showModalSuaDichVu) ImGui::OpenPopup("Sua Dich Vu");
    if (ImGui::BeginPopupModal("Sua Dich Vu", &showModalSuaDichVu, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::InputText("Ten Dich Vu", dvSuaTen, sizeof(dvSuaTen));
        ImGui::InputFloat("Don Gia (VND)", &dvSuaDonGia, 5000.0f, 20000.0f, "%.0f");

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (ImGui::Button("Cap Nhat", ImVec2(120, 0))) {
            std::string err;
            if (dichVuService.suaDichVu(dvSuaMa, dvSuaTen, dvSuaDonGia, err)) {
                showToast("Cap nhat dich vu thanh cong!");
                showModalSuaDichVu = false;
                ImGui::CloseCurrentPopup();
            } else {
                showToast(err, true);
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Huy", ImVec2(120, 0))) {
            showModalSuaDichVu = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // 14. Modal Xac Nhan Xoa (Confirm Delete)
    if (showModalConfirmDelete) ImGui::OpenPopup("Xac Nhan Xoa");
    if (ImGui::BeginPopupModal("Xac Nhan Xoa", &showModalConfirmDelete, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "[CANH BAO]");
        ImGui::SameLine();
        ImGui::Text("%s", confirmDeletePrompt.c_str());
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.7f, 0.2f, 0.2f, 1.0f));
        if (ImGui::Button("Xoa Luon", ImVec2(120, 0))) {
            std::string err;
            bool ok = false;
            if (confirmDeleteType == "PHONG") {
                Room p; ok = roomService.xoaPhong(confirmDeleteId, p, err);
            } else if (confirmDeleteType == "KHACH") {
                Contract hd; bool coHD = contractService.timHopDongCuaKhach(confirmDeleteId, hd);
                Tenant k; ok = tenantService.xoaKhach(confirmDeleteId, coHD, k, err);
            } else if (confirmDeleteType == "HOPDONG") {
                Contract hd; ok = contractService.xoaHopDong(confirmDeleteId, hd, err);
            } else if (confirmDeleteType == "HOADON") {
                Invoice h; ok = invoiceService.xoaHoaDon(confirmDeleteId, h, err);
            } else if (confirmDeleteType == "DICHVU") {
                ok = dichVuService.xoaDichVu(confirmDeleteId, err);
            }

            if (ok) {
                showToast("Xoa thanh cong: " + confirmDeleteId);
            } else {
                showToast(err, true);
            }
            showModalConfirmDelete = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::PopStyleColor();

        ImGui::SameLine();
        if (ImGui::Button("Huy Bo", ImVec2(120, 0))) {
            showModalConfirmDelete = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

bool ImGuiApp::run() {
    WNDCLASSEXA wc = {
        sizeof(WNDCLASSEXA), CS_CLASSDC, WndProc, 0L, 0L,
        GetModuleHandleA(nullptr), nullptr, nullptr, nullptr, nullptr,
        "PBL2_QuanLyNhaTro_WindowClass", nullptr
    };
    ::RegisterClassExA(&wc);

    // Kich thuoc cua so 1280x760 chuan HD
    HWND hwnd = ::CreateWindowA(
        wc.lpszClassName,
        "HE THONG QUAN LY NHA TRO - PBL2 (C++ / Dear ImGui)",
        WS_OVERLAPPEDWINDOW,
        80, 50, 1280, 760,
        nullptr, nullptr, wc.hInstance, nullptr
    );

    if (!CreateDeviceD3D(hwnd)) {
        CleanupDeviceD3D();
        ::UnregisterClassA(wc.lpszClassName, wc.hInstance);
        return false;
    }

    ::ShowWindow(hwnd, SW_SHOWDEFAULT);
    ::UpdateWindow(hwnd);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    // Load Font Segoe UI he thong de chu min va ro net hon
    if (GetFileAttributesA("C:\\Windows\\Fonts\\segoeui.ttf") != INVALID_FILE_ATTRIBUTES) {
        io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 16.5f);
    } else if (GetFileAttributesA("C:\\Windows\\Fonts\\arial.ttf") != INVALID_FILE_ATTRIBUTES) {
        io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\arial.ttf", 16.5f);
    }

    setupTheme();

    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX9_Init(g_pd3dDevice);

    MSG msg;
    ZeroMemory(&msg, sizeof(msg));
    while (running && msg.message != WM_QUIT) {
        if (::PeekMessageA(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
            ::TranslateMessage(&msg);
            ::DispatchMessageA(&msg);
            continue;
        }

        if (toastTimer > 0.0f) {
            toastTimer -= io.DeltaTime;
        }

        ImGui_ImplDX9_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                                      ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                                      ImGuiWindowFlags_NoBringToFrontOnFocus;

        ImGui::Begin("RootAppWindow", nullptr, windowFlags);

        if (!isLoggedIn) {
            renderLoginScreen();
        } else {
            renderHeader();

            if (ImGui::BeginTabBar("MainTabBar", ImGuiTabBarFlags_None)) {
                if (ImGui::BeginTabItem("TONG QUAN & THONG KE")) {
                    currentTab = 0;
                    renderDashboardTab();
                    ImGui::EndTabItem();
                }
                if (ImGui::BeginTabItem("QUAN LY PHONG")) {
                    currentTab = 1;
                    renderRoomsTab();
                    ImGui::EndTabItem();
                }
                if (ImGui::BeginTabItem("KHACH & CHECK-IN")) {
                    currentTab = 2;
                    renderTenantsTab();
                    ImGui::EndTabItem();
                }
                if (ImGui::BeginTabItem("HOP DONG THUE")) {
                    currentTab = 3;
                    renderContractsTab();
                    ImGui::EndTabItem();
                }
                if (ImGui::BeginTabItem("HOA DON & THU TIEN")) {
                    currentTab = 4;
                    renderInvoicesTab();
                    ImGui::EndTabItem();
                }
                if (ImGui::BeginTabItem("DICH VU NHA TRO")) {
                    currentTab = 5;
                    renderServicesTab();
                    ImGui::EndTabItem();
                }
                ImGui::EndTabBar();
            }

            renderModals();
        }

        ImGui::End();

        ImGui::EndFrame();
        g_pd3dDevice->SetRenderState(D3DRS_ZENABLE, FALSE);
        g_pd3dDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
        g_pd3dDevice->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
        D3DCOLOR clearColor = D3DCOLOR_RGBA(24, 26, 32, 255);
        g_pd3dDevice->Clear(0, nullptr, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, clearColor, 1.0f, 0);

        if (g_pd3dDevice->BeginScene() >= 0) {
            ImGui::Render();
            ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
            g_pd3dDevice->EndScene();
        }

        HRESULT result = g_pd3dDevice->Present(nullptr, nullptr, nullptr, nullptr);
        if (result == D3DERR_DEVICELOST && g_pd3dDevice->TestCooperativeLevel() == D3DERR_DEVICENOTRESET)
            ResetDevice();
    }

    ImGui_ImplDX9_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    CleanupDeviceD3D();
    ::DestroyWindow(hwnd);
    ::UnregisterClassA(wc.lpszClassName, wc.hInstance);

    return canLuu;
}
