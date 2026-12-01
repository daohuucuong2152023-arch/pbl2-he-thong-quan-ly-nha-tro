#ifndef GUIROOMSTAB_H
#define GUIROOMSTAB_H

#include <string>
#include <cstring>
#include <cstdio>
#include "../service/DuLieu.h"
#include "GuiTheme.h"

using namespace std;

class GuiRoomsTab {
private:
    char searchBuf[64] = "";
    int statusFilter = 0; // 0: Tất cả, 1: Trống, 2: Đang thuê, 3: Đang sửa chữa

    // Modal: Thêm
    bool triggerAdd = false;
    char addMa[32] = "";
    double addDienTich = 20.0;
    double addGia = 2000000.0;
    string addErr;

    // Modal: Sửa
    bool triggerEdit = false;
    Room editTarget;
    double editDienTich = 0;
    double editGia = 0;
    int editStatusIdx = 0;
    string editErr;

    // Modal: Chi tiết
    bool triggerDetail = false;
    Room detailTarget;

    // Modal: Xóa
    bool triggerDelete = false;
    Room deleteTarget;

    void drawToolbar(DuLieu& db) {
        if (gui::beginCard("##RoomToolbar", ImVec2(0, 64), 12.0f)) {
            ImGui::SetNextItemWidth(230);
            ImGui::InputTextWithHint("##SearchRoom", "Tìm theo mã phòng (VD: P101)...",
                                     searchBuf, sizeof(searchBuf));
            ImGui::SameLine();

            const char* filters[] = { "Tất cả trạng thái", "Trống", "Đang thuê", "Đang sửa chữa" };
            ImGui::SetNextItemWidth(170);
            gui::drawCombo("##FilterRoom", &statusFilter, filters, 4);
            ImGui::SameLine();

            if (ImGui::Button("+ Thêm phòng", ImVec2(130, 0))) {
                addMa[0] = '\0';
                addDienTich = 20.0;
                addGia = 2000000.0;
                addErr.clear();
                triggerAdd = true;
            }
            ImGui::SameLine();

            int undoCount = db.undo.soThaoTac();
            char undoLabel[64];
            snprintf(undoLabel, sizeof(undoLabel), "Hoàn tác (%d)", undoCount);
            if (undoCount == 0) ImGui::BeginDisabled();
            if (gui::drawWarningButton(undoLabel, ImVec2(135, 0))) {
                string moTa, loi;
                if (db.undo.hoanTac(moTa, loi)) {
                    db.luuTatCa();
                    toastOut->showSuccess(moTa);
                } else {
                    toastOut->showError(loi);
                }
            }
            if (undoCount == 0) ImGui::EndDisabled();
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
                RoomHistory ganNhat;
                if (db.undo.xemGanNhat(ganNhat)) {
                    ImGui::SetTooltip("Thao tác gần nhất: %s phòng %s",
                                      ganNhat.loai.c_str(), ganNhat.duLieu.getMaPhong().c_str());
                } else {
                    ImGui::SetTooltip("Ngăn xếp lịch sử đang trống");
                }
            }
        }
        gui::endCard();
    }

public:
    gui::ToastState* toastOut = nullptr;

    void render(DuLieu& db, gui::ToastState& toast, ImFont* titleFont) {
        toastOut = &toast;

        gui::drawSectionHeading("Quản lý phòng trọ",
                                "Tra cứu nhanh bằng cây nhị phân tìm kiếm (BST) · Hoàn tác bằng Stack",
                                titleFont);

        drawToolbar(db);
        ImGui::Spacing();

        if (gui::beginCard("##RoomTableCard", ImVec2(0, 0), 14.0f)) {
            // Dòng tổng quan
            ImGui::TextColored(gui::colors::textMuted(), "Tổng");
            ImGui::SameLine(0, 6);
            ImGui::TextColored(gui::colors::textMain(), "%d phòng", db.thongKe.tongSoPhong());
            ImGui::SameLine(0, 18);
            ImGui::TextColored(gui::colors::success(), "%d trống", db.phong.demPhongTrong());
            ImGui::SameLine(0, 18);
            ImGui::TextColored(gui::colors::primary(), "%d đang thuê",
                               db.thongKe.demPhongTheoTrangThai("Dang thue"));
            ImGui::SameLine(0, 18);
            ImGui::TextColored(gui::colors::warning(), "%d đang sửa",
                               db.thongKe.demPhongTheoTrangThai("Dang sua chua"));

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            string query = ui::trim(string(searchBuf));
            const char* filterStates[] = { "", "Trong", "Dang thue", "Dang sua chua" };
            string wantState = filterStates[statusFilter];

            // Đếm trước để biết có rỗng không
            int shown = 0;
            auto countRow = [&](const Room& r) {
                if (!query.empty() && !gui::containsIgnoreCase(r.getMaPhong(), query)) return;
                if (!wantState.empty() && r.getTrangThai() != wantState) return;
                shown++;
            };
            Room exactProbe;
            bool hasExact = !query.empty() && db.phong.timPhong(ui::toUpper(query), exactProbe);
            if (hasExact) countRow(exactProbe);
            else db.phong.duyetTheoMa(countRow);

            if (shown == 0) {
                gui::drawEmptyState("Không có phòng nào khớp bộ lọc",
                                    "Thử xóa từ khóa tìm kiếm hoặc đổi trạng thái");
            } else {
                ImGuiTableFlags flags = gui::tableFlags();
                if (ImGui::BeginTable("RoomsTable", 5, flags)) {
                    ImGui::TableSetupScrollFreeze(0, 1);
                    ImGui::TableSetupColumn("Mã phòng", ImGuiTableColumnFlags_WidthFixed, 110.0f);
                    ImGui::TableSetupColumn("Diện tích", ImGuiTableColumnFlags_WidthFixed, 110.0f);
                    ImGui::TableSetupColumn("Giá cơ bản", ImGuiTableColumnFlags_WidthStretch, 1.0f);
                    ImGui::TableSetupColumn("Trạng thái", ImGuiTableColumnFlags_WidthFixed, 145.0f);
                    ImGui::TableSetupColumn("Thao tác", ImGuiTableColumnFlags_WidthFixed, 300.0f);
                    ImGui::TableHeadersRow();

                    auto renderRow = [&](const Room& r) {
                        if (!query.empty() && !gui::containsIgnoreCase(r.getMaPhong(), query)) return;
                        if (!wantState.empty() && r.getTrangThai() != wantState) return;

                        ImGui::TableNextRow(0, 34.0f);
                        ImGui::PushID(r.getMaPhong().c_str());

                        ImGui::TableSetColumnIndex(0);
                        ImGui::TextUnformatted(r.getMaPhong().c_str());

                        ImGui::TableSetColumnIndex(1);
                        ImGui::Text("%.2f m²", r.getDienTich());

                        ImGui::TableSetColumnIndex(2);
                        ImGui::TextUnformatted(gui::formatMoney(r.getGiaCoBan()).c_str());

                        ImGui::TableSetColumnIndex(3);
                        gui::drawStatusBadge(r.getTrangThai());

                        ImGui::TableSetColumnIndex(4);
                        if (gui::drawSecondaryButton("Chi tiết", ImVec2(78, 0))) {
                            detailTarget = r;
                            triggerDetail = true;
                        }
                        ImGui::SameLine(0, 6);
                        if (gui::drawSecondaryButton("Sửa", ImVec2(56, 0))) {
                            editTarget = r;
                            editDienTich = r.getDienTich();
                            editGia = r.getGiaCoBan();
                            editStatusIdx = (r.getTrangThai() == "Dang sua chua") ? 1 : 0;
                            editErr.clear();
                            triggerEdit = true;
                        }
                        ImGui::SameLine(0, 6);

                        if (r.isTrong()) {
                            if (gui::drawWarningButton("Bảo trì", ImVec2(74, 0))) {
                                Room oldR = r;
                                string loi;
                                if (db.phong.baoTri(r.getMaPhong(), loi)) {
                                    db.undo.ghiNhanSua(oldR);
                                    db.luuTatCa();
                                    toast.showSuccess("Đã chuyển phòng " + r.getMaPhong() + " sang Đang sửa chữa");
                                } else {
                                    toast.showError(loi);
                                }
                            }
                        } else if (r.getTrangThai() == "Dang sua chua") {
                            if (gui::drawSuccessButton("Xong sửa", ImVec2(84, 0))) {
                                Room oldR = r;
                                string loi;
                                if (db.phong.hoanTatSuaChua(r.getMaPhong(), loi)) {
                                    db.undo.ghiNhanSua(oldR);
                                    db.luuTatCa();
                                    toast.showSuccess("Phòng " + r.getMaPhong() + " đã sẵn sàng cho thuê");
                                } else {
                                    toast.showError(loi);
                                }
                            }
                        } else {
                            ImGui::BeginDisabled();
                            gui::drawSecondaryButton("Đang thuê", ImVec2(84, 0));
                            ImGui::EndDisabled();
                        }

                        ImGui::SameLine(0, 6);
                        if (!r.isTrong()) ImGui::BeginDisabled();
                        if (gui::drawDangerButton("Xóa", ImVec2(52, 0))) {
                            deleteTarget = r;
                            triggerDelete = true;
                        }
                        if (!r.isTrong()) ImGui::EndDisabled();

                        ImGui::PopID();
                    };

                    if (hasExact) renderRow(exactProbe);
                    else db.phong.duyetTheoMa(renderRow);

                    ImGui::EndTable();
                }
            }
        }
        gui::endCard();

        renderModals(db, toast);
    }

private:
    void renderModals(DuLieu& db, gui::ToastState& toast) {
        if (triggerAdd)    { ImGui::OpenPopup("Thêm phòng mới"); triggerAdd = false; }
        if (triggerEdit)   { ImGui::OpenPopup("Cập nhật thông tin phòng"); triggerEdit = false; }
        if (triggerDetail) { ImGui::OpenPopup("Chi tiết phòng"); triggerDetail = false; }
        if (triggerDelete) { ImGui::OpenPopup("Xác nhận xóa phòng"); triggerDelete = false; }

        ImVec2 center = ImGui::GetMainViewport()->GetCenter();

        // --- Thêm phòng ---
        ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(ImVec2(430, 0), ImGuiCond_Appearing);
        if (ImGui::BeginPopupModal("Thêm phòng mới", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::TextColored(gui::colors::textMuted(), "Mã phòng (VD: P301)");
            ImGui::SetNextItemWidth(-1);
            ImGui::InputText("##AddMaPhong", addMa, sizeof(addMa));

            ImGui::Spacing();
            ImGui::TextColored(gui::colors::textMuted(), "Diện tích (m²)");
            ImGui::SetNextItemWidth(-1);
            ImGui::InputDouble("##AddDT", &addDienTich, 1.0, 5.0, "%.2f");

            ImGui::Spacing();
            ImGui::TextColored(gui::colors::textMuted(), "Giá cơ bản (đồng/tháng)");
            ImGui::SetNextItemWidth(-1);
            ImGui::InputDouble("##AddGia", &addGia, 100000.0, 500000.0, "%.0f");

            if (!addErr.empty()) {
                ImGui::Spacing();
                ImGui::TextColored(gui::colors::danger(), "%s", addErr.c_str());
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            if (ImGui::Button("Lưu phòng", ImVec2(130, 34))) {
                string ma = ui::toUpper(ui::trim(string(addMa)));
                if (gui::hasPipe(ma)) {
                    addErr = "Mã phòng không được chứa ký tự '|'";
                } else if (ma.empty()) {
                    addErr = "Mã phòng không được để trống";
                } else {
                    Room moi(ma, addDienTich, addGia, "Trong");
                    string loi;
                    if (db.phong.themPhong(moi, loi)) {
                        db.undo.ghiNhanThem(moi);
                        db.luuTatCa();
                        toast.showSuccess("Đã thêm phòng " + ma);
                        ImGui::CloseCurrentPopup();
                    } else {
                        addErr = loi;
                    }
                }
            }
            ImGui::SameLine();
            if (gui::drawSecondaryButton("Hủy", ImVec2(100, 34))) {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        // --- Sửa phòng ---
        ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(ImVec2(440, 0), ImGuiCond_Appearing);
        if (ImGui::BeginPopupModal("Cập nhật thông tin phòng", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::TextColored(gui::colors::textMuted(), "Phòng");
            ImGui::SameLine(0, 8);
            ImGui::TextUnformatted(editTarget.getMaPhong().c_str());
            ImGui::SameLine(0, 10);
            gui::drawStatusBadge(editTarget.getTrangThai());
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            ImGui::TextColored(gui::colors::textMuted(), "Diện tích (m²)");
            ImGui::SetNextItemWidth(-1);
            ImGui::InputDouble("##EditDT", &editDienTich, 1.0, 5.0, "%.2f");

            ImGui::Spacing();
            ImGui::TextColored(gui::colors::textMuted(), "Giá cơ bản (đồng/tháng)");
            ImGui::SetNextItemWidth(-1);
            ImGui::InputDouble("##EditGia", &editGia, 100000.0, 500000.0, "%.0f");

            ImGui::Spacing();
            if (editTarget.getTrangThai() != "Dang thue") {
                const char* opts[] = { "Trống", "Đang sửa chữa" };
                ImGui::TextColored(gui::colors::textMuted(), "Trạng thái");
                ImGui::SetNextItemWidth(-1);
                ImGui::Combo("##EditTT", &editStatusIdx, opts, 2);
            } else {
                ImGui::TextColored(gui::colors::textFaint(),
                                   "Phòng đang cho thuê nên không đổi trạng thái tại đây.");
            }

            if (!editErr.empty()) {
                ImGui::Spacing();
                ImGui::TextColored(gui::colors::danger(), "%s", editErr.c_str());
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            if (ImGui::Button("Cập nhật", ImVec2(130, 34))) {
                string ma = editTarget.getMaPhong();
                string loi;
                if (!db.phong.capNhatThongTin(ma, editDienTich, editGia, loi)) {
                    editErr = loi;
                } else {
                    bool ok = true;
                    if (editTarget.getTrangThai() != "Dang thue") {
                        if (editStatusIdx == 1 && editTarget.getTrangThai() == "Trong") {
                            ok = db.phong.baoTri(ma, loi);
                        } else if (editStatusIdx == 0 && editTarget.getTrangThai() == "Dang sua chua") {
                            ok = db.phong.hoanTatSuaChua(ma, loi);
                        }
                    }
                    if (ok) {
                        db.undo.ghiNhanSua(editTarget);
                        db.luuTatCa();
                        toast.showSuccess("Đã cập nhật phòng " + ma);
                        ImGui::CloseCurrentPopup();
                    } else {
                        editErr = loi;
                    }
                }
            }
            ImGui::SameLine();
            if (gui::drawSecondaryButton("Hủy", ImVec2(100, 34))) {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        // --- Chi tiết phòng ---
        ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(ImVec2(470, 0), ImGuiCond_Appearing);
        if (ImGui::BeginPopupModal("Chi tiết phòng", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            if (gui::fonts().title) ImGui::PushFont(gui::fonts().title);
            ImGui::TextUnformatted(detailTarget.getMaPhong().c_str());
            if (gui::fonts().title) ImGui::PopFont();
            ImGui::SameLine(0, 12);
            gui::drawStatusBadge(detailTarget.getTrangThai());
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            ImGui::TextColored(gui::colors::textMuted(), "Diện tích");
            ImGui::SameLine(140);
            ImGui::Text("%.2f m²", detailTarget.getDienTich());
            ImGui::TextColored(gui::colors::textMuted(), "Giá cơ bản");
            ImGui::SameLine(140);
            ImGui::TextUnformatted(gui::formatMoney(detailTarget.getGiaCoBan()).c_str());

            if (detailTarget.getTrangThai() == "Dang thue") {
                Contract c;
                Tenant t;
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();
                ImGui::TextColored(gui::colors::primary(), "Hợp đồng & khách đang thuê");
                ImGui::Spacing();
                if (db.hopDong.timHopDongHienTaiCuaPhong(detailTarget.getMaPhong(), c)) {
                    ImGui::TextColored(gui::colors::textMuted(), "Mã hợp đồng");
                    ImGui::SameLine(140);
                    ImGui::Text("%s  (%s · %d tháng)",
                                c.getMaHopDong().c_str(), c.getNgayBatDau().c_str(), c.getThoiHan());
                    if (db.khach.tim(c.getMaNguoiThue(), t)) {
                        ImGui::TextColored(gui::colors::textMuted(), "Khách thuê");
                        ImGui::SameLine(140);
                        ImGui::Text("%s — %s", t.getMaNguoiThue().c_str(), t.getHoTen().c_str());
                        ImGui::TextColored(gui::colors::textMuted(), "CCCD / SĐT");
                        ImGui::SameLine(140);
                        ImGui::Text("%s / %s", t.getCccd().c_str(), t.getSoDienThoai().c_str());
                        ImGui::TextColored(gui::colors::textMuted(), "Tiền cọc");
                        ImGui::SameLine(140);
                        ImGui::TextUnformatted(gui::formatMoney(t.getTienCoc()).c_str());
                    }
                } else {
                    ImGui::TextColored(gui::colors::textFaint(), "Chưa tìm thấy hợp đồng hiệu lực.");
                }
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            if (ImGui::Button("Đóng", ImVec2(110, 34))) {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        // --- Xóa phòng ---
        ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        if (ImGui::BeginPopupModal("Xác nhận xóa phòng", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::Text("Xóa phòng %s?", deleteTarget.getMaPhong().c_str());
            ImGui::TextColored(gui::colors::textFaint(),
                               "Có thể khôi phục lại bằng nút Hoàn tác.");
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            if (gui::drawDangerButton("Xác nhận xóa", ImVec2(140, 34))) {
                string loi;
                if (db.phong.xoaPhong(deleteTarget.getMaPhong(), loi)) {
                    db.undo.ghiNhanXoa(deleteTarget);
                    db.luuTatCa();
                    toast.showSuccess("Đã xóa phòng " + deleteTarget.getMaPhong());
                } else {
                    toast.showError(loi);
                }
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (gui::drawSecondaryButton("Hủy", ImVec2(100, 34))) {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }
    }
};

#endif
