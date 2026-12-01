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
                    ImGui::TableSetupColumn("Mã HĐN", ImGuiTableColumnFlags_WidthFixed, 80.0f);
                    ImGui::TableSetupColumn("Phòng", ImGuiTableColumnFlags_WidthFixed, 60.0f);
                    ImGui::TableSetupColumn("Tháng", ImGuiTableColumnFlags_WidthFixed, 72.0f);
                    ImGui::TableSetupColumn("Điện", ImGuiTableColumnFlags_WidthFixed, 98.0f);
                    ImGui::TableSetupColumn("Nước", ImGuiTableColumnFlags_WidthFixed, 88.0f);
                    ImGui::TableSetupColumn("Tổng tiền", ImGuiTableColumnFlags_WidthFixed, 110.0f);
                    ImGui::TableSetupColumn("Trạng thái", ImGuiTableColumnFlags_WidthFixed, 122.0f);
                    ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 196.0f);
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

        // --- Lập hóa đơn ---
        ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(ImVec2(520, 0), ImGuiCond_Appearing);
        if (ImGui::BeginPopupModal("Lập hóa đơn điện nước", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            DoublyLinkedList<Room> dsPhongDangThue;
            db.phong.duyetTheoMa([&](const Room& r) {
                if (r.getTrangThai() == "Dang thue") dsPhongDangThue.insertBack(r);
            });

            ImGui::TextColored(gui::colors::textMuted(), "Mã hóa đơn (VD: HDN006)");
            ImGui::SetNextItemWidth(-1);
            ImGui::InputText("##AddMaHDN", addMaHD, sizeof(addMaHD));

            string chosenMaPhong;
            double giaPhong = 0.0;
            ImGui::Spacing();
            ImGui::TextColored(gui::colors::textMuted(), "Phòng đang thuê");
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

            ImGui::Spacing();
            ImGui::TextColored(gui::colors::textMuted(), "Tháng / Năm (YYYY-MM)");
            ImGui::SetNextItemWidth(-1);
            ImGui::InputText("##AddThang", addThang, sizeof(addThang));

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            ImGui::Columns(2, "##MeterCols", false);

            ImGui::TextColored(gui::colors::primary(), "Điện");
            ImGui::TextColored(gui::colors::textMuted(), "Chỉ số cũ");
            ImGui::SetNextItemWidth(-1);
            ImGui::InputDouble("##DienCu", &addDienCu, 1.0, 10.0, "%.0f");
            ImGui::TextColored(gui::colors::textMuted(), "Chỉ số mới");
            ImGui::SetNextItemWidth(-1);
            ImGui::InputDouble("##DienMoi", &addDienMoi, 1.0, 10.0, "%.0f");
            ImGui::TextColored(gui::colors::textMuted(), "Đơn giá (đ/kWh)");
            ImGui::SetNextItemWidth(-1);
            ImGui::InputDouble("##GiaDien", &addGiaDien, 500.0, 1000.0, "%.0f");

            ImGui::NextColumn();

            ImGui::TextColored(gui::colors::info(), "Nước");
            ImGui::TextColored(gui::colors::textMuted(), "Chỉ số cũ");
            ImGui::SetNextItemWidth(-1);
            ImGui::InputDouble("##NuocCu", &addNuocCu, 1.0, 5.0, "%.0f");
            ImGui::TextColored(gui::colors::textMuted(), "Chỉ số mới");
            ImGui::SetNextItemWidth(-1);
            ImGui::InputDouble("##NuocMoi", &addNuocMoi, 1.0, 5.0, "%.0f");
            ImGui::TextColored(gui::colors::textMuted(), "Đơn giá (đ/m³)");
            ImGui::SetNextItemWidth(-1);
            ImGui::InputDouble("##GiaNuoc", &addGiaNuoc, 1000.0, 5000.0, "%.0f");

            ImGui::Columns(1);

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            double tienDien = (addDienMoi >= addDienCu) ? (addDienMoi - addDienCu) * addGiaDien : 0.0;
            double tienNuoc = (addNuocMoi >= addNuocCu) ? (addNuocMoi - addNuocCu) * addGiaNuoc : 0.0;
            double tong = giaPhong + tienDien + tienNuoc;

            ImGui::TextColored(gui::colors::textMuted(), "Phòng");
            ImGui::SameLine(110);
            ImGui::TextUnformatted(gui::formatMoney(giaPhong).c_str());
            ImGui::TextColored(gui::colors::textMuted(), "Điện");
            ImGui::SameLine(110);
            ImGui::TextUnformatted(gui::formatMoney(tienDien).c_str());
            ImGui::TextColored(gui::colors::textMuted(), "Nước");
            ImGui::SameLine(110);
            ImGui::TextUnformatted(gui::formatMoney(tienNuoc).c_str());

            ImGui::Spacing();
            ImGui::TextColored(gui::colors::textMuted(), "Tổng hóa đơn");
            ImGui::SameLine(110);
            if (gui::fonts().title) ImGui::PushFont(gui::fonts().title);
            ImGui::TextColored(gui::colors::primary(), "%s", gui::formatMoney(tong).c_str());
            if (gui::fonts().title) ImGui::PopFont();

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

        // --- Chi tiết hóa đơn ---
        ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(ImVec2(450, 0), ImGuiCond_Appearing);
        if (ImGui::BeginPopupModal("Chi tiết hóa đơn", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            if (gui::fonts().title) ImGui::PushFont(gui::fonts().title);
            ImGui::TextUnformatted(detailTarget.getMaHoaDon().c_str());
            if (gui::fonts().title) ImGui::PopFont();
            ImGui::SameLine(0, 12);
            gui::drawStatusBadge(detailTarget.isDaThanhToan() ? "Da thanh toan" : "Chua thanh toan");

            ImGui::Spacing();
            ImGui::TextColored(gui::colors::textMuted(), "Phòng %s  ·  Tháng %s",
                               detailTarget.getMaPhong().c_str(), detailTarget.getThangNam().c_str());
            ImGui::Separator();
            ImGui::Spacing();

            ImGui::TextColored(gui::colors::textMuted(), "Tiền phòng");
            ImGui::SameLine(150);
            ImGui::TextUnformatted(gui::formatMoney(detailTarget.getGiaPhong()).c_str());

            ImGui::Spacing();
            ImGui::TextColored(gui::colors::primary(), "Điện");
            ImGui::TextColored(gui::colors::textMuted(), "%.0f → %.0f  (%.0f kWh × %.0f đ)",
                               detailTarget.getChiSoDienCu(), detailTarget.getChiSoDienMoi(),
                               detailTarget.getChiSoDienMoi() - detailTarget.getChiSoDienCu(),
                               detailTarget.getDonGiaDien());
            ImGui::SameLine(150);
            ImGui::TextUnformatted(gui::formatMoney(detailTarget.tinhTienDien()).c_str());

            ImGui::Spacing();
            ImGui::TextColored(gui::colors::info(), "Nước");
            ImGui::TextColored(gui::colors::textMuted(), "%.0f → %.0f  (%.0f m³ × %.0f đ)",
                               detailTarget.getChiSoNuocCu(), detailTarget.getChiSoNuocMoi(),
                               detailTarget.getChiSoNuocMoi() - detailTarget.getChiSoNuocCu(),
                               detailTarget.getDonGiaNuoc());
            ImGui::SameLine(150);
            ImGui::TextUnformatted(gui::formatMoney(detailTarget.tinhTienNuoc()).c_str());

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            ImGui::TextColored(gui::colors::textMuted(), "Tổng cộng");
            ImGui::SameLine(150);
            if (gui::fonts().title) ImGui::PushFont(gui::fonts().title);
            ImGui::TextColored(gui::colors::primary(), "%s",
                               gui::formatMoney(detailTarget.tinhTongTien()).c_str());
            if (gui::fonts().title) ImGui::PopFont();

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            if (ImGui::Button("Đóng", ImVec2(110, 34))) ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }
    }
};

#endif
