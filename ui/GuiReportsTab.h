#ifndef GUIREPORTSTAB_H
#define GUIREPORTSTAB_H

#include <string>
#include <cstdio>
#include <vector>
#include "../service/DuLieu.h"
#include "GuiTheme.h"

using namespace std;

class GuiReportsTab {
private:
    char thangBuf[16] = "2026-09";
    char namBuf[16] = "2026";

    // Ve bieu do cot doanh thu 6 thang gan nhat trong nam dang xem
    void drawRevenueBars(DuLieu& db, const string& nam) {
        if (nam.size() != 4) {
            ImGui::TextColored(gui::colors::danger(), "Nhập đúng 4 chữ số năm (YYYY)");
            return;
        }

        double vals[12];
        double maxV = 0;
        for (int m = 1; m <= 12; m++) {
            char key[16];
            snprintf(key, sizeof(key), "%s-%02d", nam.c_str(), m);
            vals[m - 1] = db.thongKe.doanhThuThang(string(key));
            if (vals[m - 1] > maxV) maxV = vals[m - 1];
        }

        if (maxV <= 0) {
            gui::drawEmptyState("Chưa có doanh thu nào trong năm này",
                                "Doanh thu được tính từ hóa đơn đã thanh toán");
            return;
        }

        ImDrawList* dl = ImGui::GetWindowDrawList();
        float availW = ImGui::GetContentRegionAvail().x;
        float availH = 132.0f;
        ImVec2 origin = ImGui::GetCursorScreenPos();
        float barW = (availW - 11 * 6.0f) / 12.0f;
        if (barW > 46.0f) barW = 46.0f;
        float gap = 6.0f;
        float totalW = 12 * barW + 11 * gap;
        float startX = origin.x + (availW - totalW) * 0.5f;
        float baseY = origin.y + availH;

        // Duong day
        dl->AddLine(ImVec2(origin.x, baseY), ImVec2(origin.x + availW, baseY),
                    ImGui::GetColorU32(gui::colors::border()), 1.0f);

        ImU32 col = ImGui::GetColorU32(gui::colors::primary());
        ImU32 colHot = ImGui::GetColorU32(gui::colors::success());

        for (int m = 0; m < 12; m++) {
            float h = (float)(vals[m] / maxV) * (availH - 26.0f);
            float x0 = startX + m * (barW + gap);
            float x1 = x0 + barW;

            if (vals[m] > 0) {
                if (h < 3.0f) h = 3.0f;
                float y0 = baseY - h;
                bool isHot = (vals[m] >= maxV * 0.999);
                dl->AddRectFilled(ImVec2(x0, y0), ImVec2(x1, baseY - 1.0f),
                                  isHot ? colHot : col, 4.0f, ImDrawFlags_RoundCornersTop);
            }

            char lbl[8];
            snprintf(lbl, sizeof(lbl), "T%d", m + 1);
            float tw = ImGui::CalcTextSize(lbl).x;
            dl->AddText(ImVec2(x0 + (barW - tw) * 0.5f, baseY + 5.0f),
                        ImGui::GetColorU32(gui::colors::textFaint()), lbl);
        }

        ImGui::Dummy(ImVec2(availW, availH + 26.0f));

        // Chu thich
        ImGui::TextColored(gui::colors::textFaint(), "Cao nhất: %s",
                           gui::formatMoney(maxV).c_str());
    }

    void drawMonthlyBreakdown(DuLieu& db, const string& th) {
        if (!ui::isValidMonth(th)) {
            ImGui::TextColored(gui::colors::danger(), "Nhập đúng định dạng YYYY-MM");
            return;
        }

        double daThu = 0, chuaThu = 0;
        int nDaThu = 0, nChua = 0;
        db.hoaDon.duyet([&](const Invoice& i) {
            if (i.getThangNam() != th) return;
            if (i.isDaThanhToan()) { daThu += i.tinhTongTien(); nDaThu++; }
            else { chuaThu += i.tinhTongTien(); nChua++; }
        });

        ImGui::TextColored(gui::colors::textMuted(), "Đã thu");
        ImGui::SameLine(120);
        ImGui::TextColored(gui::colors::success(), "%s", gui::formatMoney(daThu).c_str());
        ImGui::SameLine(0, 8);
        ImGui::TextColored(gui::colors::textFaint(), "(%d hóa đơn)", nDaThu);

        ImGui::TextColored(gui::colors::textMuted(), "Chưa thu");
        ImGui::SameLine(120);
        ImGui::TextColored(gui::colors::danger(), "%s", gui::formatMoney(chuaThu).c_str());
        ImGui::SameLine(0, 8);
        ImGui::TextColored(gui::colors::textFaint(), "(%d hóa đơn)", nChua);

        double tong = daThu + chuaThu;
        if (tong > 0) {
            ImGui::Spacing();
            gui::drawMeter("##ThuRatio", (float)(daThu / tong), gui::colors::success(), ImVec2(-1, 10));
            ImGui::TextColored(gui::colors::textFaint(), "Tỉ lệ thu được: %.0f%%",
                               100.0 * daThu / tong);
        }

        string maxPhong;
        double maxTien = 0;
        if (db.thongKe.phongTieuThuCaoNhat(th, maxPhong, maxTien)) {
            ImGui::Spacing();
            ImGui::TextColored(gui::colors::textMuted(), "Tiêu thụ điện nước cao nhất");
            ImGui::SameLine(0, 8);
            ImGui::TextColored(gui::colors::primary(), "%s", maxPhong.c_str());
            ImGui::SameLine(0, 6);
            ImGui::TextColored(gui::colors::textFaint(), "(%s)", gui::formatMoney(maxTien).c_str());
        }
    }

public:
    void render(DuLieu& db, gui::ToastState& toast, ImFont* titleFont) {
        (void)toast;
        gui::drawSectionHeading("Thống kê & Báo cáo",
                                "Doanh thu, công nợ, tỉ lệ lấp đầy và mức tiêu thụ điện nước",
                                titleFont);

        int tongPhong = db.thongKe.tongSoPhong();
        int dangThue = db.thongKe.demPhongTheoTrangThai("Dang thue");
        int phongTrong = db.thongKe.demPhongTheoTrangThai("Trong");
        int dangSua = db.thongKe.demPhongTheoTrangThai("Dang sua chua");
        double tiLe = db.thongKe.tiLeLapDay();
        double congNo = db.thongKe.tongCongNo();

        // --- 4 the KPI ---
        if (ImGui::BeginTable("##KpiGrid", 4, ImGuiTableFlags_SizingStretchSame)) {
            ImGui::TableNextRow();

            ImGui::TableSetColumnIndex(0);
            char v1[64], s1[96];
            snprintf(v1, sizeof(v1), "%d", tongPhong);
            snprintf(s1, sizeof(s1), "%d trống · %d thuê · %d sửa", phongTrong, dangThue, dangSua);
            gui::drawKpiCard("##Kpi1", "TỔNG SỐ PHÒNG", v1, s1, gui::colors::primary());

            ImGui::TableSetColumnIndex(1);
            char v2[64], s2[96];
            snprintf(v2, sizeof(v2), "%.1f%%", tiLe);
            snprintf(s2, sizeof(s2), "%d/%d phòng đang thuê", dangThue, tongPhong);
            gui::drawKpiCard("##Kpi2", "TỈ LỆ LẤP ĐẦY", v2, s2, gui::colors::success());

            ImGui::TableSetColumnIndex(2);
            char s3[96];
            snprintf(s3, sizeof(s3), "%d hóa đơn chưa thu", db.hoaDon.demChuaThanhToan());
            gui::drawKpiCard("##Kpi3", "TỔNG CÔNG NỢ",
                             gui::formatMoneyPlain(congNo).c_str(), s3, gui::colors::danger());

            ImGui::TableSetColumnIndex(3);
            char v4[64], s4[96];
            snprintf(v4, sizeof(v4), "%d", db.hopDong.demHopDongConHieuLuc());
            snprintf(s4, sizeof(s4), "%d khách trong hàng chờ", db.khach.soNguoiCho());
            gui::drawKpiCard("##Kpi4", "HỢP ĐỒNG HIỆU LỰC", v4, s4, gui::colors::warning());

            ImGui::EndTable();
        }

        ImGui::Spacing();

        // --- Bieu do doanh thu nam ---
        if (gui::beginCard("##RevChartCard", ImVec2(0, 252), 16.0f,
                          ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {
            ImGui::TextColored(gui::colors::textMain(), "Doanh thu theo tháng");
            ImGui::SameLine(0, 10);
            ImGui::TextColored(gui::colors::textFaint(), "hóa đơn đã thanh toán");

            ImGui::SetNextItemWidth(110);
            ImGui::InputTextWithHint("##RevYear", "YYYY", namBuf, sizeof(namBuf));
            ImGui::SameLine();
            ImGui::TextColored(gui::colors::textFaint(), "(VD: 2026)");

            ImGui::Spacing();
            drawRevenueBars(db, ui::trim(string(namBuf)));
        }
        gui::endCard();

        ImGui::Spacing();

        // --- Chi tiet thang ---
        if (gui::beginCard("##RevMonthCard", ImVec2(0, 0), 16.0f)) {
            ImGui::TextColored(gui::colors::textMain(), "Chi tiết theo tháng");
            ImGui::SetNextItemWidth(130);
            ImGui::InputTextWithHint("##RevMonth", "YYYY-MM", thangBuf, sizeof(thangBuf));
            ImGui::SameLine();
            ImGui::TextColored(gui::colors::textFaint(), "(VD: 2026-09)");
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            drawMonthlyBreakdown(db, ui::trim(string(thangBuf)));
        }
        gui::endCard();

        ImGui::Spacing();

        // --- Bang cong no ---
        if (gui::beginCard("##UnpaidCard", ImVec2(0, 0), 16.0f)) {
            ImGui::TextColored(gui::colors::textMain(), "Hóa đơn chưa thanh toán");
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            DoublyLinkedList<Invoice> no = db.thongKe.layHoaDonChuaThanhToan();
            if (no.isEmpty()) {
                gui::drawEmptyState("Không còn hóa đơn nào chưa thu",
                                    "Công nợ đã được thanh toán đầy đủ");
            } else {
                ImGuiTableFlags flags = gui::tableFlags();
                if (ImGui::BeginTable("UnpaidTable", 6, flags)) {
                    ImGui::TableSetupScrollFreeze(0, 1);
                    ImGui::TableSetupColumn("Mã hóa đơn", ImGuiTableColumnFlags_WidthFixed, 105.0f);
                    ImGui::TableSetupColumn("Phòng", ImGuiTableColumnFlags_WidthFixed, 82.0f);
                    ImGui::TableSetupColumn("Tháng", ImGuiTableColumnFlags_WidthFixed, 92.0f);
                    ImGui::TableSetupColumn("Tiền điện", ImGuiTableColumnFlags_WidthStretch, 1.0f);
                    ImGui::TableSetupColumn("Tiền nước", ImGuiTableColumnFlags_WidthStretch, 1.0f);
                    ImGui::TableSetupColumn("Tổng nợ", ImGuiTableColumnFlags_WidthStretch, 1.1f);
                    ImGui::TableHeadersRow();

                    no.traverseForward([](const Invoice& i) {
                        ImGui::TableNextRow(0, 32.0f);
                        ImGui::TableSetColumnIndex(0);
                        ImGui::TextUnformatted(i.getMaHoaDon().c_str());
                        ImGui::TableSetColumnIndex(1);
                        ImGui::TextUnformatted(i.getMaPhong().c_str());
                        ImGui::TableSetColumnIndex(2);
                        ImGui::TextUnformatted(i.getThangNam().c_str());
                        ImGui::TableSetColumnIndex(3);
                        ImGui::TextUnformatted(gui::formatMoney(i.tinhTienDien()).c_str());
                        ImGui::TableSetColumnIndex(4);
                        ImGui::TextUnformatted(gui::formatMoney(i.tinhTienNuoc()).c_str());
                        ImGui::TableSetColumnIndex(5);
                        ImGui::TextColored(gui::colors::danger(), "%s",
                                           gui::formatMoney(i.tinhTongTien()).c_str());
                    });

                    ImGui::EndTable();
                }
            }
        }
        gui::endCard();
    }
};

#endif
