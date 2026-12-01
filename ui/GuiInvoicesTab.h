#ifndef GUIINVOICESTAB_H
#define GUIINVOICESTAB_H

#include <string>
#include <cstdio>
#include "../service/DuLieu.h"
#include "GuiTheme.h"

using namespace std;

class GuiInvoicesTab {
private:
    char searchBuf[64] = "";
    int statusFilter = 0; // 0: Tất cả, 1: Chưa thanh toán, 2: Đã thanh toán

    bool triggerCreate = false;
    char addMaHD[32] = "";
    int selRoomIdx = 0;
    string lastLoadedRoom;
    char addThang[16] = "2026-11";
    double addDienCu = 0.0;
    double addDienMoi = 0.0;
    double addNuocCu = 0.0;
    double addNuocMoi = 0.0;
    double addGiaDien = 3500.0;
    double addGiaNuoc = 15000.0;
    string addErr;

    bool triggerDetail = false;
    Invoice detailTarget;

    void loadOldMetersForRoom(DuLieu& db, const string& maPhong) {
        double d = 0, n = 0;
        if (db.hoaDon.layChiSoCu(maPhong, d, n)) {
            addDienCu = d;
            addNuocCu = n;
            if (addDienMoi < d) addDienMoi = d;
            if (addNuocMoi < n) addNuocMoi = n;
        } else {
            addDienCu = 0;
            addNuocCu = 0;
        }
        lastLoadedRoom = maPhong;
    }

    void drawToolbar(DuLieu& db) {
        if (gui::beginCard("##InvoiceToolbar", ImVec2(0, 64), 12.0f)) {
            ImGui::SetNextItemWidth(250);
            ImGui::InputTextWithHint("##SearchInvoice", "Tìm mã HĐN, mã phòng, tháng...",
                                     searchBuf, sizeof(searchBuf));
            ImGui::SameLine();

            const char* filters[] = { "Tất cả", "Chưa thanh toán", "Đã thanh toán" };
            ImGui::SetNextItemWidth(165);
            gui::drawCombo("##FilterInvoice", &statusFilter, filters, 3);
            ImGui::SameLine();

            if (ImGui::Button("+ Lập hóa đơn tháng", ImVec2(180, 0))) {
                addMaHD[0] = '\0';
                selRoomIdx = 0;
                lastLoadedRoom.clear();
                addDienCu = addDienMoi = addNuocCu = addNuocMoi = 0.0;
                addGiaDien = 3500.0;
                addGiaNuoc = 15000.0;
                addErr.clear();
                triggerCreate = true;
            }
        }
        gui::endCard();
    }

public:
    void render(DuLieu& db, gui::ToastState& toast, ImFont* titleFont) {
        gui::drawSectionHeading("Hóa đơn điện nước",
                                "Tự động gợi ý chỉ số cũ từ hóa đơn gần nhất và tính tổng tiền",
                                titleFont);

        drawToolbar(db);
        ImGui::Spacing();

        if (gui::beginCard("##InvoiceTableCard", ImVec2(0, 0), 14.0f)) {
            ImGui::TextColored(gui::colors::textMuted(), "Chưa thu");
            ImGui::SameLine(0, 6);
            ImGui::TextColored(gui::colors::danger(), "%d hóa đơn", db.hoaDon.demChuaThanhToan());
            ImGui::SameLine(0, 18);
            ImGui::TextColored(gui::colors::textMuted(), "Tổng công nợ");
            ImGui::SameLine(0, 6);
            ImGui::TextColored(gui::colors::danger(), "%s",
                               gui::formatMoney(db.thongKe.tongCongNo()).c_str());

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            string query = ui::trim(string(searchBuf));

            int shown = 0;
            db.hoaDon.duyet([&](const Invoice& inv) {
                if (statusFilter == 1 && inv.isDaThanhToan()) return;
                if (statusFilter == 2 && !inv.isDaThanhToan()) return;
                if (!query.empty()) {
                    bool match = gui::containsIgnoreCase(inv.getMaHoaDon(), query) ||
                                 gui::containsIgnoreCase(inv.getMaPhong(), query) ||
                                 gui::containsIgnoreCase(inv.getThangNam(), query);
                    if (!match) return;
                }
                shown++;
            });

            if (shown == 0) {
                gui::drawEmptyState("Không có hóa đơn nào khớp bộ lọc",
                                    "Lập hóa đơn tháng cho phòng đang thuê");
            } else {
                ImGuiTableFlags flags = gui::tableFlags();
                if (ImGui::BeginTable("InvoicesTable", 8, flags)) {
                    ImGui::TableSetupScrollFreeze(0, 1);
                    ImGui::TableSetupColumn("Mã HĐN", ImGuiTableColumnFlags_WidthFixed, 74.0f);
                    ImGui::TableSetupColumn("Phòng", ImGuiTableColumnFlags_WidthFixed, 52.0f);
                    ImGui::TableSetupColumn("Tháng", ImGuiTableColumnFlags_WidthFixed, 66.0f);
                    ImGui::TableSetupColumn("Điện", ImGuiTableColumnFlags_WidthFixed, 86.0f);
                    ImGui::TableSetupColumn("Nước", ImGuiTableColumnFlags_WidthFixed, 76.0f);
                    ImGui::TableSetupColumn("Tổng tiền", ImGuiTableColumnFlags_WidthFixed, 100.0f);
                    ImGui::TableSetupColumn("Trạng thái", ImGuiTableColumnFlags_WidthFixed, 112.0f);
                    ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 1.0f);
                    ImGui::TableHeadersRow();

                    db.hoaDon.duyet([&](const Invoice& inv) {
                        if (statusFilter == 1 && inv.isDaThanhToan()) return;
                        if (statusFilter == 2 && !inv.isDaThanhToan()) return;
                        if (!query.empty()) {
                            bool match = gui::containsIgnoreCase(inv.getMaHoaDon(), query) ||
                                         gui::containsIgnoreCase(inv.getMaPhong(), query) ||
                                         gui::containsIgnoreCase(inv.getThangNam(), query);
                            if (!match) return;
                        }

                        ImGui::TableNextRow(0, 34.0f);
                        ImGui::PushID(inv.getMaHoaDon().c_str());

                        ImGui::TableSetColumnIndex(0);
                        ImGui::TextUnformatted(inv.getMaHoaDon().c_str());

                        ImGui::TableSetColumnIndex(1);
                        ImGui::TextUnformatted(inv.getMaPhong().c_str());

                        ImGui::TableSetColumnIndex(2);
                        ImGui::TextUnformatted(inv.getThangNam().c_str());

                        ImGui::TableSetColumnIndex(3);
                        ImGui::Text("%.0f → %.0f", inv.getChiSoDienCu(), inv.getChiSoDienMoi());

                        ImGui::TableSetColumnIndex(4);
                        ImGui::Text("%.0f → %.0f", inv.getChiSoNuocCu(), inv.getChiSoNuocMoi());

                        ImGui::TableSetColumnIndex(5);
                        ImGui::TextColored(gui::colors::primary(), "%s",
                                           gui::formatMoney(inv.tinhTongTien()).c_str());

                        ImGui::TableSetColumnIndex(6);
                        gui::drawStatusBadge(inv.isDaThanhToan() ? "Da thanh toan" : "Chua thanh toan");

                        ImGui::TableSetColumnIndex(7);
                        if (gui::drawSecondaryButton("Chi tiết", ImVec2(74, 0))) {
                            detailTarget = inv;
                            triggerDetail = true;
                        }
                        if (!inv.isDaThanhToan()) {
                            ImGui::SameLine(0, 6);
                            if (gui::drawSuccessButton("Thu tiền", ImVec2(88, 0))) {
                                string loi;
                                if (db.hoaDon.thanhToan(inv.getMaHoaDon(), loi)) {
                                    db.luuTatCa();
                                    toast.showSuccess("Đã thanh toán hóa đơn " + inv.getMaHoaDon());
                                } else {
                                    toast.showError(loi);
                                }
                            }
                        }

                        ImGui::PopID();
                    });

                    ImGui::EndTable();
                }
            }
        }
        gui::endCard();

        renderModals(db, toast);
    }

private:
    void renderModals(DuLieu& db, gui::ToastState& toast) {
        if (triggerCreate) { ImGui::OpenPopup("Lập hóa đơn điện nước"); triggerCreate = false; }
        if (triggerDetail) { ImGui::OpenPopup("Chi tiết hóa đơn"); triggerDetail = false; }

        ImVec2 center = ImGui::GetMainViewport()->GetCenter();

        // ------------------------------------------------------------------
        // Modal LẬP HÓA ĐƠN
        // ------------------------------------------------------------------
        ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(ImVec2(560, 0), ImGuiCond_Appearing);
        if (gui::beginModal("Lập hóa đơn điện nước")) {
            DoublyLinkedList<Room> dsPhongDangThue;
            db.phong.duyetTheoMa([&](const Room& r) {
                if (r.getTrangThai() == "Dang thue") dsPhongDangThue.insertBack(r);
            });

            // --- Thông tin chung: mã + tháng cạnh nhau, phòng riêng ---
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10, 7));

            if (ImGui::BeginTable("##InfoGrid", 2, ImGuiTableFlags_SizingStretchSame)) {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::TextColored(gui::colors::textMain(), "Mã hóa đơn");
                ImGui::SetNextItemWidth(-1);
                ImGui::InputTextWithHint("##AddMaHDN", "VD: HDN006", addMaHD, sizeof(addMaHD));

                ImGui::TableSetColumnIndex(1);
                ImGui::TextColored(gui::colors::textMain(), "Tháng / Năm");
                ImGui::SetNextItemWidth(-1);
                ImGui::InputTextWithHint("##AddThang", "YYYY-MM", addThang, sizeof(addThang));
                ImGui::EndTable();
            }

            string chosenMaPhong;
            double giaPhong = 0.0;
            ImGui::Spacing();
            ImGui::TextColored(gui::colors::textMain(), "Phòng đang thuê");
            if (dsPhongDangThue.isEmpty()) {
                ImGui::TextColored(gui::colors::danger(), "Chưa có phòng nào đang được thuê.");
            } else {
                if (selRoomIdx >= dsPhongDangThue.size()) selRoomIdx = 0;
                string preview;
                int idx = 0;
                dsPhongDangThue.traverseForward([&](const Room& r) {
                    if (idx == selRoomIdx) {
                        chosenMaPhong = r.getMaPhong();
                        giaPhong = r.getGiaCoBan();
                        preview = r.getMaPhong() + "  ·  " + gui::formatMoney(r.getGiaCoBan());
                    }
                    idx++;
                });

                if (lastLoadedRoom != chosenMaPhong) {
                    loadOldMetersForRoom(db, chosenMaPhong);
                }

                ImGui::SetNextItemWidth(-1);
                if (ImGui::BeginCombo("##SelectInvoiceRoom", preview.c_str())) {
                    int i = 0;
                    dsPhongDangThue.traverseForward([&](const Room& r) {
                        string label = r.getMaPhong() + "  ·  " + gui::formatMoney(r.getGiaCoBan());
                        bool selected = (i == selRoomIdx);
                        if (ImGui::Selectable(label.c_str(), selected)) {
                            selRoomIdx = i;
                            loadOldMetersForRoom(db, r.getMaPhong());
                        }
                        if (selected) ImGui::SetItemDefaultFocus();
                        i++;
                    });
                    ImGui::EndCombo();
                }
            }
            ImGui::PopStyleVar();

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            // --- Chỉ số điện nước: bang 3 cot de thang hang, khong bi lech ---
            ImGuiTableFlags mf = ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_NoBordersInBody;
            if (ImGui::BeginTable("##MeterGrid", 3, mf)) {
                ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 108.0f);
                ImGui::TableSetupColumn("Điện", ImGuiTableColumnFlags_WidthStretch, 1.0f);
                ImGui::TableSetupColumn("Nước", ImGuiTableColumnFlags_WidthStretch, 1.0f);

                // Header
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(1);
                ImGui::TextColored(gui::colors::primary(), "Điện");
                ImGui::TableSetColumnIndex(2);
                ImGui::TextColored(gui::colors::info(), "Nước");

                const char* rowLabels[3] = { "Chỉ số cũ", "Chỉ số mới", "Đơn giá" };
                for (int row = 0; row < 3; row++) {
                    ImGui::TableNextRow(0, 36.0f);

                    ImGui::TableSetColumnIndex(0);
                    ImGui::AlignTextToFramePadding();
                    ImGui::TextColored(gui::colors::textMuted(), "%s", rowLabels[row]);

                    ImGui::TableSetColumnIndex(1);
                    ImGui::SetNextItemWidth(-1);
                    if (row == 0)      gui::inputNumber("##DienCu", &addDienCu);
                    else if (row == 1) gui::inputNumber("##DienMoi", &addDienMoi);
                    else               gui::inputNumber("##GiaDien", &addGiaDien);

                    ImGui::TableSetColumnIndex(2);
                    ImGui::SetNextItemWidth(-1);
                    if (row == 0)      gui::inputNumber("##NuocCu", &addNuocCu);
                    else if (row == 1) gui::inputNumber("##NuocMoi", &addNuocMoi);
                    else               gui::inputNumber("##GiaNuoc", &addGiaNuoc);
                }

                ImGui::EndTable();
            }

            // --- Tạm tính ---
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            double tienDien = (addDienMoi >= addDienCu) ? (addDienMoi - addDienCu) * addGiaDien : 0.0;
            double tienNuoc = (addNuocMoi >= addNuocCu) ? (addNuocMoi - addNuocCu) * addGiaNuoc : 0.0;
            double tong = giaPhong + tienDien + tienNuoc;

            char bufGiaPhong[64], bufDien[64], bufNuoc[64], bufTong[64];
            snprintf(bufGiaPhong, sizeof(bufGiaPhong), "%s", gui::formatMoney(giaPhong).c_str());
            snprintf(bufDien, sizeof(bufDien), "%s", gui::formatMoney(tienDien).c_str());
            snprintf(bufNuoc, sizeof(bufNuoc), "%s", gui::formatMoney(tienNuoc).c_str());
            snprintf(bufTong, sizeof(bufTong), "%s", gui::formatMoney(tong).c_str());

            gui::kvRow("Tiền phòng", bufGiaPhong, 130.0f);
            gui::kvRow("Tiền điện", bufDien, 130.0f);
            gui::kvRow("Tiền nước", bufNuoc, 130.0f);

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            gui::kvRow("Tổng hóa đơn", bufTong, gui::colors::primary(), 130.0f, true);

            if (!addErr.empty()) {
                ImGui::Spacing();
                ImGui::TextColored(gui::colors::danger(), "%s", addErr.c_str());
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            if (dsPhongDangThue.isEmpty()) ImGui::BeginDisabled();
            if (ImGui::Button("Tạo hóa đơn", ImVec2(150, 34))) {
                string ma = ui::toUpper(ui::trim(string(addMaHD)));
                string thang = ui::trim(string(addThang));
                if (gui::hasPipe(ma)) {
                    addErr = "Mã hóa đơn không được chứa ký tự '|'";
                } else if (ma.empty()) {
                    addErr = "Mã hóa đơn không được để trống";
                } else if (!ui::isValidMonth(thang)) {
                    addErr = "Tháng/Năm không hợp lệ (định dạng YYYY-MM)";
                } else {
                    string loi;
                    if (db.hoaDon.taoHoaDon(ma, chosenMaPhong, thang,
                                            addDienCu, addDienMoi,
                                            addNuocCu, addNuocMoi,
                                            addGiaDien, addGiaNuoc, loi)) {
                        db.luuTatCa();
                        toast.showSuccess("Đã tạo hóa đơn " + ma + " cho phòng " + chosenMaPhong);
                        ImGui::CloseCurrentPopup();
                    } else {
                        addErr = loi;
                    }
                }
            }
            if (dsPhongDangThue.isEmpty()) ImGui::EndDisabled();

            ImGui::SameLine();
            if (gui::drawSecondaryButton("Hủy", ImVec2(100, 34))) ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }

        // ------------------------------------------------------------------
        // Modal CHI TIẾT HÓA ĐƠN
        // ------------------------------------------------------------------
        ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(ImVec2(470, 0), ImGuiCond_Appearing);
        if (gui::beginModal("Chi tiết hóa đơn")) {
            // Tiêu đề: mã + trạng thái
            if (gui::fonts().title) ImGui::PushFont(gui::fonts().title);
            ImGui::TextUnformatted(detailTarget.getMaHoaDon().c_str());
            if (gui::fonts().title) ImGui::PopFont();
            ImGui::SameLine(0, 12);
            gui::drawStatusBadge(detailTarget.isDaThanhToan() ? "Da thanh toan" : "Chua thanh toan");

            ImGui::Spacing();
            ImGui::TextColored(gui::colors::textMuted(), "Phòng %s  ·  Tháng %s",
                               detailTarget.getMaPhong().c_str(), detailTarget.getThangNam().c_str());
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            const float LW = 160.0f;

            // Tiền phòng
            char b1[64];
            snprintf(b1, sizeof(b1), "%s", gui::formatMoney(detailTarget.getGiaPhong()).c_str());
            gui::kvRow("Tiền phòng", b1, LW);

            ImGui::Spacing();

            // Điện: số tiền ở dòng 1, cách tính ở dòng 2 (không bao giờ đè nhau)
            char b2[64], sub2[128];
            snprintf(b2, sizeof(b2), "%s", gui::formatMoney(detailTarget.tinhTienDien()).c_str());
            snprintf(sub2, sizeof(sub2), "%.0f → %.0f  ·  %.0f kWh × %s đ",
                     detailTarget.getChiSoDienCu(), detailTarget.getChiSoDienMoi(),
                     detailTarget.getChiSoDienMoi() - detailTarget.getChiSoDienCu(),
                     gui::formatMoneyPlain(detailTarget.getDonGiaDien()).c_str());
            gui::kvRow("Điện", b2, gui::colors::primary(), LW);
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + LW);
            if (gui::fonts().tiny) ImGui::PushFont(gui::fonts().tiny);
            ImGui::TextColored(gui::colors::textFaint(), "%s", sub2);
            if (gui::fonts().tiny) ImGui::PopFont();

            ImGui::Spacing();

            // Nước
            char b3[64], sub3[128];
            snprintf(b3, sizeof(b3), "%s", gui::formatMoney(detailTarget.tinhTienNuoc()).c_str());
            snprintf(sub3, sizeof(sub3), "%.0f → %.0f  ·  %.0f m³ × %s đ",
                     detailTarget.getChiSoNuocCu(), detailTarget.getChiSoNuocMoi(),
                     detailTarget.getChiSoNuocMoi() - detailTarget.getChiSoNuocCu(),
                     gui::formatMoneyPlain(detailTarget.getDonGiaNuoc()).c_str());
            gui::kvRow("Nước", b3, gui::colors::info(), LW);
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + LW);
            if (gui::fonts().tiny) ImGui::PushFont(gui::fonts().tiny);
            ImGui::TextColored(gui::colors::textFaint(), "%s", sub3);
            if (gui::fonts().tiny) ImGui::PopFont();

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            char b4[64];
            snprintf(b4, sizeof(b4), "%s", gui::formatMoney(detailTarget.tinhTongTien()).c_str());
            gui::kvRow("Tổng cộng", b4, gui::colors::primary(), LW, true);

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            if (ImGui::Button("Đóng", ImVec2(110, 34))) ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }
    }
};

#endif
