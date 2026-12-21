#ifndef GUIDASHBOARDTAB_H
#define GUIDASHBOARDTAB_H

#include <string>
#include <cstdio>
#include "../service/DuLieu.h"
#include "GuiTheme.h"

using namespace std;

class GuiDashboardTab {
private:
    void drawQuickAction(const char* label, const char* hint, int targetTab, int* activeTab) {
        if (gui::beginCard((string("##QA") + label).c_str(), ImVec2(0, 78), 14.0f)) {
            ImGui::TextColored(gui::colors::textMain(), "%s", label);
            ImGui::Spacing();
            ImGui::TextColored(gui::colors::textFaint(), "%s", hint);
            ImGui::Spacing();
            if (gui::drawSecondaryButton("Mở", ImVec2(74, 0))) {
                *activeTab = targetTab;
            }
        }
        gui::endCard();
    }

public:
    void render(DuLieu& db, gui::ToastState& toast, ImFont* titleFont, int* activeTab) {
        (void)toast;

        gui::drawSectionHeading("Tổng quan",
                                "Tình hình hoạt động của nhà trọ trong một màn hình",
                                titleFont);

        int tongPhong = db.thongKe.tongSoPhong();
        int dangThue = db.thongKe.demPhongTheoTrangThai("Dang thue");
        int phongTrong = db.thongKe.demPhongTheoTrangThai("Trong");
        int dangSua = db.thongKe.demPhongTheoTrangThai("Dang sua chua");
        double tiLe = db.thongKe.tiLeLapDay();
        double congNo = db.thongKe.tongCongNo();

        int khachDangO = 0;
        db.khach.duyet([&](const Tenant& t) {
            if (t.getTrangThai() == "Dang o") khachDangO++;
        });

        // --- 4 the KPI ---
        if (ImGui::BeginTable("##DashKpi", 4, ImGuiTableFlags_SizingStretchSame)) {
            ImGui::TableNextRow();

            ImGui::TableSetColumnIndex(0);
            char s1[96];
            snprintf(s1, sizeof(s1), "%d trống · %d sửa chữa", phongTrong, dangSua);
            char v1[32];
            snprintf(v1, sizeof(v1), "%d", tongPhong);
            gui::drawKpiCard("##DKpi1", "TỔNG SỐ PHÒNG", v1, s1, gui::colors::primary());

            ImGui::TableSetColumnIndex(1);
            char v2[32], s2[96];
            snprintf(v2, sizeof(v2), "%.0f%%", tiLe);
            snprintf(s2, sizeof(s2), "%d/%d phòng đang thuê", dangThue, tongPhong);
            gui::drawKpiCard("##DKpi2", "TỈ LỆ LẤP ĐẦY", v2, s2, gui::colors::success());

            ImGui::TableSetColumnIndex(2);
            char s3[96];
            snprintf(s3, sizeof(s3), "%d hóa đơn chưa thu", db.hoaDon.demChuaThanhToan());
            gui::drawKpiCard("##DKpi3", "CÔNG NỢ",
                             gui::formatMoneyPlain(congNo).c_str(), s3, gui::colors::danger());

            ImGui::TableSetColumnIndex(3);
            char v4[32], s4[96];
            snprintf(v4, sizeof(v4), "%d", khachDangO);
            snprintf(s4, sizeof(s4), "%d chờ check-in", db.khach.soNguoiCho());
            gui::drawKpiCard("##DKpi4", "KHÁCH ĐANG Ở", v4, s4, gui::colors::warning());

            ImGui::EndTable();
        }

        ImGui::Spacing();

        //Tinh trang phong + hanh dong nhanh 
        if (ImGui::BeginTable("##DashMid", 2, ImGuiTableFlags_SizingStretchProp)) {
            ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 1.25f);
            ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 1.0f);
            ImGui::TableNextRow();

            ImGui::TableSetColumnIndex(0);
            if (gui::beginCard("##RoomStatusCard", ImVec2(0, 258), 16.0f,
                           ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {
                ImGui::TextColored(gui::colors::textMain(), "Tình trạng phòng");
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                struct Row { const char* label; int n; ImVec4 col; };
                Row rows[3] = {
                    { "Đang thuê",    dangThue,  gui::colors::primary() },
                    { "Trống",        phongTrong, gui::colors::success() },
                    { "Đang sửa chữa", dangSua,   gui::colors::warning() }
                };

                for (int i = 0; i < 3; i++) {
                    ImGui::TextColored(gui::colors::textMuted(), "%s", rows[i].label);
                    ImGui::SameLine(150);
                    ImGui::TextColored(rows[i].col, "%d phòng", rows[i].n);
                    ImGui::SameLine(230);
                    char pct[32];
                    snprintf(pct, sizeof(pct), "%.0f%%",
                             tongPhong > 0 ? 100.0 * rows[i].n / tongPhong : 0.0);
                    ImGui::TextColored(gui::colors::textFaint(), "%s", pct);

                    float ratio = tongPhong > 0 ? (float)rows[i].n / tongPhong : 0.0f;
                    char meterId[32];
                    snprintf(meterId, sizeof(meterId), "##Meter%d", i);
                    gui::drawMeter(meterId, ratio, rows[i].col, ImVec2(-1, 8));
                    ImGui::Spacing();
                }
            }
            gui::endCard();

            ImGui::TableSetColumnIndex(1);
            if (gui::beginCard("##QuickCard", ImVec2(0, 258), 16.0f,
                           ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {
                ImGui::TextColored(gui::colors::textMain(), "Thao tác nhanh");
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                if (gui::drawSecondaryButton("Thêm phòng trống", ImVec2(-1, 30))) *activeTab = 1;
                ImGui::Spacing();
                if (gui::drawSecondaryButton("Thêm khách thuê", ImVec2(-1, 30))) *activeTab = 2;
                ImGui::Spacing();
                if (gui::drawSecondaryButton("Lập hợp đồng mới", ImVec2(-1, 30))) *activeTab = 3;
                ImGui::Spacing();
                if (gui::drawSecondaryButton("Lập hóa đơn tháng", ImVec2(-1, 30))) *activeTab = 4;
            }
            gui::endCard();

            ImGui::EndTable();
        }

        ImGui::Spacing();

        //Hop dong sap het han + hang cho
        if (ImGui::BeginTable("##DashBottom", 2, ImGuiTableFlags_SizingStretchProp)) {
            ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 1.25f);
            ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 1.0f);
            ImGui::TableNextRow();

            ImGui::TableSetColumnIndex(0);
            if (gui::beginCard("##ContractCard", ImVec2(0, 196), 16.0f)) {
                ImGui::TextColored(gui::colors::textMain(), "Hợp đồng đang hiệu lực");
                ImGui::SameLine(0, 10);
                ImGui::TextColored(gui::colors::textFaint(), "%d",
                                   db.hopDong.demHopDongConHieuLuc());
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                int shown = 0;
                db.hopDong.duyet([&](const Contract& c) { if (c.isConHieuLuc()) shown++; });

                if (shown == 0) {
                    gui::drawEmptyState("Chưa có hợp đồng nào đang hiệu lực",
                                        "Lập hợp đồng từ phòng trống và khách chưa gán phòng");
                } else {
                    ImGuiTableFlags flags = gui::tableFlags();
                    if (ImGui::BeginTable("DashContracts", 5, flags | ImGuiTableFlags_ScrollY)) {
                        ImGui::TableSetupScrollFreeze(0, 1);
                        ImGui::TableSetupColumn("Mã HĐ", ImGuiTableColumnFlags_WidthFixed, 82.0f);
                        ImGui::TableSetupColumn("Phòng", ImGuiTableColumnFlags_WidthFixed, 66.0f);
                        ImGui::TableSetupColumn("Khách", ImGuiTableColumnFlags_WidthFixed, 80.0f);
                        ImGui::TableSetupColumn("Bắt đầu", ImGuiTableColumnFlags_WidthFixed, 102.0f);
                        ImGui::TableSetupColumn("Hạn", ImGuiTableColumnFlags_WidthStretch, 1.0f);
                        ImGui::TableHeadersRow();

                        db.hopDong.duyet([&](const Contract& c) {
                            if (!c.isConHieuLuc()) return;
                            ImGui::TableNextRow(0, 32.0f);
                            ImGui::PushID(c.getMaHopDong().c_str());
                            ImGui::TableSetColumnIndex(0);
                            ImGui::TextUnformatted(c.getMaHopDong().c_str());
                            ImGui::TableSetColumnIndex(1);
                            ImGui::TextUnformatted(c.getMaPhong().c_str());
                            ImGui::TableSetColumnIndex(2);
                            ImGui::TextUnformatted(c.getMaNguoiThue().c_str());
                            ImGui::TableSetColumnIndex(3);
                            ImGui::TextUnformatted(c.getNgayBatDau().c_str());
                            ImGui::TableSetColumnIndex(4);
                            ImGui::Text("%d tháng", c.getThoiHan());
                            ImGui::PopID();
                        });

                        ImGui::EndTable();
                    }
                }
            }
            gui::endCard();

            ImGui::TableSetColumnIndex(1);
            if (gui::beginCard("##QueueCard", ImVec2(0, 196), 16.0f)) {
                ImGui::TextColored(gui::colors::textMain(), "Hàng chờ check-in");
                ImGui::SameLine(0, 10);
                ImGui::TextColored(gui::colors::textFaint(), "%d", db.khach.soNguoiCho());
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                if (db.khach.soNguoiCho() == 0) {
                    gui::drawEmptyState("Hàng chờ đang trống", nullptr);
                } else {
                    // Rut ra danh sach tam roi nap lai de khong lap vo han trong while(!isEmpty)
                    DoublyLinkedList<Tenant> tmp;
                    while (!db.hangCho.isEmpty()) {
                        Tenant t;
                        if (!db.hangCho.dequeue(t)) break;
                        tmp.insertBack(t);
                    }
                    tmp.traverseForward([&](const Tenant& t) { db.hangCho.enqueue(t); });

                    int i = 0;
                    tmp.traverseForward([&](const Tenant& t) {
                        i++;
                        ImGui::PushID(i);
                        ImGui::TextColored(gui::colors::textFaint(), "%d.", i);
                        ImGui::SameLine(32);
                        ImGui::TextUnformatted(t.getHoTen().c_str());
                        ImGui::SameLine(0, 6);
                        ImGui::TextColored(gui::colors::textFaint(), "(%s)",
                                           t.getMaNguoiThue().c_str());
                        ImGui::PopID();
                    });
                }
            }
            gui::endCard();

            ImGui::EndTable();
        }
    }
};

#endif
