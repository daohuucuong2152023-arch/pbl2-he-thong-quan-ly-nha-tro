#ifndef GUIAPP_H
#define GUIAPP_H

#include <string>
#include <cstdio>
#include "../service/DuLieu.h"
#include "GuiTheme.h"
#include "GuiDashboardTab.h"
#include "GuiRoomsTab.h"
#include "GuiTenantsTab.h"
#include "GuiContractsTab.h"
#include "GuiInvoicesTab.h"
#include "GuiReportsTab.h"

using namespace std;

class GuiApp {
private:
    DuLieu& db;
    ImFont* titleFont = nullptr;

    // Đăng nhập: admin/123456, tối đa 3 lần như bản console
    bool loggedIn = false;
    int attempts = 0;
    static const int MAX_ATTEMPTS = 3;
    char userBuf[64] = "";
    char passBuf[64] = "";
    string loginErr;
    bool exitRequested = false;

    int activeTab = 0; // 0: Tổng quan, 1: Phòng, 2: Khách, 3: Hợp đồng, 4: Hóa đơn, 5: Thống kê
    gui::ToastState toast;

    GuiDashboardTab dashboardTab;
    GuiRoomsTab roomsTab;
    GuiTenantsTab tenantsTab;
    GuiContractsTab contractsTab;
    GuiInvoicesTab invoicesTab;
    GuiReportsTab reportsTab;

    void tryLogin() {
        const string ADMIN_USER = "admin";
        const string ADMIN_PASS = "123456";

        string u = ui::trim(string(userBuf));
        string p = string(passBuf);
        if (u == ADMIN_USER && p == ADMIN_PASS) {
            loggedIn = true;
            loginErr.clear();
            toast.showSuccess("Đăng nhập thành công");
            return;
        }

        attempts++;
        if (attempts >= MAX_ATTEMPTS) {
            exitRequested = true;
        } else {
            char msg[128];
            snprintf(msg, sizeof(msg), "Sai tài khoản hoặc mật khẩu (%d/%d)", attempts, MAX_ATTEMPTS);
            loginErr = msg;
        }
    }

    void renderLogin() {
        ImGuiViewport* vp = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(vp->WorkPos);
        ImGui::SetNextWindowSize(vp->WorkSize);

        ImGuiWindowFlags bgFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                                   ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoBringToFrontOnFocus |
                                   ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
        ImGui::PushStyleColor(ImGuiCol_WindowBg, gui::colors::bgMain());
        ImGui::Begin("##LoginBackdrop", nullptr, bgFlags);
        {
            ImVec2 cardSize(430, 0);
            ImGui::SetCursorPos(ImVec2((vp->WorkSize.x - cardSize.x) * 0.5f,
                                       (vp->WorkSize.y - 398.0f) * 0.5f));

            ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 14.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(32, 30));
            ImGui::PushStyleColor(ImGuiCol_ChildBg, gui::colors::bgCard());
            ImGui::PushStyleColor(ImGuiCol_Border, gui::colors::border());
            ImGui::BeginChild("##LoginCard", ImVec2(cardSize.x, 398), true,
                              ImGuiWindowFlags_NoScrollbar);
            {
                if (gui::fonts().big) ImGui::PushFont(gui::fonts().big);
                ImGui::TextColored(gui::colors::primary(), "Quản lý nhà trọ");
                if (gui::fonts().big) ImGui::PopFont();
                ImGui::TextColored(gui::colors::textMuted(), "Đăng nhập quản trị viên để tiếp tục");

                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();
                ImGui::Spacing();

                ImGui::TextColored(gui::colors::textMuted(), "Tài khoản");
                ImGui::SetNextItemWidth(-1);
                bool enter1 = ImGui::InputText("##LoginUser", userBuf, sizeof(userBuf),
                                               ImGuiInputTextFlags_EnterReturnsTrue);

                ImGui::Spacing();
                ImGui::TextColored(gui::colors::textMuted(), "Mật khẩu");
                ImGui::SetNextItemWidth(-1);
                bool enter2 = ImGui::InputText("##LoginPass", passBuf, sizeof(passBuf),
                                               ImGuiInputTextFlags_Password |
                                               ImGuiInputTextFlags_EnterReturnsTrue);

                if (!loginErr.empty()) {
                    ImGui::Spacing();
                    ImGui::TextColored(gui::colors::danger(), "%s", loginErr.c_str());
                }

                ImGui::Spacing();
                ImGui::Spacing();
                if (ImGui::Button("Đăng nhập", ImVec2(-1, 40)) || enter1 || enter2) {
                    tryLogin();
                }

                ImGui::Spacing();
                if (gui::drawSecondaryButton("Thoát chương trình", ImVec2(-1, 34))) {
                    exitRequested = true;
                }
            }
            ImGui::EndChild();
            ImGui::PopStyleColor(2);
            ImGui::PopStyleVar(2);
        }
        ImGui::End();
        ImGui::PopStyleColor();
    }

    void drawSidebarButton(const char* label, int tabIdx, int badgeCount = -1) {
        bool selected = (activeTab == tabIdx);

        ImGui::PushStyleColor(ImGuiCol_Button,
            selected ? gui::colors::primary() : ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered,
            selected ? gui::colors::primaryHover() : gui::colors::bgSidebarSub());
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, gui::colors::primaryHover());
        ImGui::PushStyleColor(ImGuiCol_Text,
            selected ? gui::colors::white() : gui::colors::sidebarText());
        ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, ImVec2(0.0f, 0.5f));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.0f);

        char fullLabel[128];
        if (badgeCount > 0) {
            snprintf(fullLabel, sizeof(fullLabel), "   %s      %d", label, badgeCount);
        } else {
            snprintf(fullLabel, sizeof(fullLabel), "   %s", label);
        }

        if (ImGui::Button(fullLabel, ImVec2(-1, 42))) {
            activeTab = tabIdx;
        }

        ImGui::PopStyleVar(3);
        ImGui::PopStyleColor(4);
    }

    void drawSidebar() {
        float sidebarW = 246.0f;

        ImGui::PushStyleColor(ImGuiCol_ChildBg, gui::colors::bgSidebar());
        ImGui::PushStyleColor(ImGuiCol_Border, gui::colors::bgSidebar());
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14, 20));
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0.0f);
        ImGui::BeginChild("##Sidebar", ImVec2(sidebarW, 0),
                          ImGuiChildFlags_AlwaysUseWindowPadding,
                          ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
        {
            if (gui::fonts().title) ImGui::PushFont(gui::fonts().title);
            ImGui::TextColored(gui::colors::white(), "  Nhà trọ");
            if (gui::fonts().title) ImGui::PopFont();
            ImGui::TextColored(gui::colors::sidebarMuted(), "  PBL2 · Nhóm 13");
            ImGui::Spacing();
            ImGui::Spacing();

            // Thẻ tóm tắt
            ImGui::PushStyleColor(ImGuiCol_ChildBg, gui::colors::bgSidebarSub());
            ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 10.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14, 12));
            ImGui::BeginChild("##SidebarStats", ImVec2(-1, 96),
                      ImGuiChildFlags_AlwaysUseWindowPadding,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
            {
                int dangO = 0;
                db.khach.duyet([&](const Tenant& t) {
                    if (t.getTrangThai() == "Dang o") dangO++;
                });
                ImGui::TextColored(gui::colors::sidebarText(), "Phòng trống");
                ImGui::SameLine(0, 6);
                ImGui::TextColored(gui::colors::white(), "%d/%d",
                                   db.phong.demPhongTrong(), db.thongKe.tongSoPhong());
                ImGui::TextColored(gui::colors::sidebarText(), "Khách đang ở");
                ImGui::SameLine(0, 6);
                ImGui::TextColored(gui::colors::white(), "%d", dangO);
                ImGui::TextColored(ImVec4(0.98f, 0.75f, 0.35f, 1.0f), "Chưa thu: %d hóa đơn",
                                   db.hoaDon.demChuaThanhToan());
            }
            ImGui::EndChild();
            ImGui::PopStyleVar(2);
            ImGui::PopStyleColor();

            ImGui::Spacing();
            ImGui::Spacing();

            drawSidebarButton("Tổng quan", 0);
            drawSidebarButton("Phòng trọ", 1);
            drawSidebarButton("Khách thuê", 2, db.khach.soNguoiCho());
            drawSidebarButton("Hợp đồng", 3);
            drawSidebarButton("Hóa đơn", 4, db.hoaDon.demChuaThanhToan());
            drawSidebarButton("Thống kê", 5);

            // Nút cuối sidebar
            float availY = ImGui::GetContentRegionAvail().y;
            if (availY > 100.0f) ImGui::Dummy(ImVec2(0, availY - 100.0f));

            if (gui::drawSuccessButton("Lưu dữ liệu", ImVec2(-1, 38))) {
                db.luuTatCa();
                toast.showSuccess("Đã lưu toàn bộ dữ liệu ra file");
            }
            ImGui::Spacing();
            if (gui::drawDangerButton("Lưu và thoát", ImVec2(-1, 38))) {
                db.luuTatCa();
                exitRequested = true;
            }
        }
        ImGui::EndChild();
        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor(2);
    }

    void renderDashboard() {
        ImGuiViewport* vp = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(vp->WorkPos);
        ImGui::SetNextWindowSize(vp->WorkSize);

        ImGuiWindowFlags mainFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                                     ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoBringToFrontOnFocus |
                                   ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        ImGui::Begin("##MainShell", nullptr, mainFlags);
        ImGui::PopStyleVar();
        {
            drawSidebar();
            ImGui::SameLine(0, 0);

            ImGui::PushStyleColor(ImGuiCol_ChildBg, gui::colors::bgMain());
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(24, 20));
            ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0.0f);
            ImGui::BeginChild("##MainContent", ImVec2(0, 0), ImGuiChildFlags_AlwaysUseWindowPadding);
            {
                switch (activeTab) {
                    case 0: dashboardTab.render(db, toast, titleFont, &activeTab); break;
                    case 1: roomsTab.render(db, toast, titleFont); break;
                    case 2: tenantsTab.render(db, toast, titleFont); break;
                    case 3: contractsTab.render(db, toast, titleFont); break;
                    case 4: invoicesTab.render(db, toast, titleFont); break;
                    case 5: reportsTab.render(db, toast, titleFont); break;
                }
            }
            ImGui::EndChild();
            ImGui::PopStyleVar(2);
            ImGui::PopStyleColor();
        }
        ImGui::End();
    }

public:
    explicit GuiApp(DuLieu& d, ImFont* tFont = nullptr)
        : db(d), titleFont(tFont) {}

    void setTitleFont(ImFont* f) { titleFont = f; }

    bool shouldExit() const { return exitRequested; }
    bool isLoggedIn() const { return loggedIn; }

    void render(float dt) {
        if (!loggedIn) {
            renderLogin();
        } else {
            renderDashboard();
        }
        gui::drawToastBanner(toast, dt);
    }
};

#endif
