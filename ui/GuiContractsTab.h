#ifndef GUICONTRACTSTAB_H
#define GUICONTRACTSTAB_H

#include <string>
#include <cstdio>
#include "../service/DuLieu.h"
#include "GuiTheme.h"

using namespace std;

class GuiContractsTab {
private:
    char searchBuf[64] = "";
    int statusFilter = 0; // 0: Tất cả, 1: Còn hiệu lực, 2: Đã kết thúc

    bool triggerCreate = false;
    char addMaHD[32] = "";
    int selRoomIdx = 0;
    int selTenantIdx = 0;
    char addNgayBD[16] = "2026-12-01";
    int addThoiHan = 12;
    double addTienCoc = 2000000.0;
    string addErr;

    bool triggerEnd = false;
    Contract endTarget;

    void drawToolbar() {
        if (gui::beginCard("##ContractToolbar", ImVec2(0, 64), 12.0f)) {
            ImGui::SetNextItemWidth(250);
            ImGui::InputTextWithHint("##SearchContract", "Tìm mã HĐ, mã phòng, mã khách...",
                                     searchBuf, sizeof(searchBuf));
            ImGui::SameLine();

            const char* filters[] = { "Tất cả", "Còn hiệu lực", "Đã kết thúc" };
            ImGui::SetNextItemWidth(155);
            gui::drawCombo("##FilterContract", &statusFilter, filters, 3);
            ImGui::SameLine();

            if (ImGui::Button("+ Lập hợp đồng mới", ImVec2(175, 0))) {
                addMaHD[0] = '\0';
                selRoomIdx = 0;
                selTenantIdx = 0;
                addThoiHan = 12;
                addTienCoc = 2000000.0;
                addErr.clear();
                triggerCreate = true;
            }
        }
        gui::endCard();
    }

public:
    void render(DuLieu& db, gui::ToastState& toast, ImFont* titleFont) {
        gui::drawSectionHeading("Hợp đồng thuê",
                                "Lập hợp đồng tự động cập nhật trạng thái phòng và gán phòng cho khách",
                                titleFont);

        drawToolbar();
        ImGui::Spacing();

        if (gui::beginCard("##ContractTableCard", ImVec2(0, 0), 14.0f)) {
            ImGui::TextColored(gui::colors::textMuted(), "Đang hiệu lực");
            ImGui::SameLine(0, 6);
            ImGui::TextColored(gui::colors::success(), "%d hợp đồng",
                               db.hopDong.demHopDongConHieuLuc());

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            string query = ui::trim(string(searchBuf));

            int shown = 0;
            db.hopDong.duyet([&](const Contract& c) {
                if (statusFilter == 1 && !c.isConHieuLuc()) return;
                if (statusFilter == 2 && c.isConHieuLuc()) return;
                if (!query.empty()) {
                    bool match = gui::containsIgnoreCase(c.getMaHopDong(), query) ||
                                 gui::containsIgnoreCase(c.getMaPhong(), query) ||
                                 gui::containsIgnoreCase(c.getMaNguoiThue(), query);
                    if (!match) return;
                }
                shown++;
            });

            if (shown == 0) {
                gui::drawEmptyState("Không có hợp đồng nào khớp bộ lọc",
                                    "Lập hợp đồng mới từ phòng trống và khách chưa gán phòng");
            } else {
                ImGuiTableFlags flags = gui::tableFlags();
                if (ImGui::BeginTable("ContractsTable", 8, flags)) {
                    ImGui::TableSetupScrollFreeze(0, 1);
                    ImGui::TableSetupColumn("Mã HĐ", ImGuiTableColumnFlags_WidthFixed, 82.0f);
                    ImGui::TableSetupColumn("Phòng", ImGuiTableColumnFlags_WidthFixed, 70.0f);
                    ImGui::TableSetupColumn("Mã khách", ImGuiTableColumnFlags_WidthFixed, 84.0f);
                    ImGui::TableSetupColumn("Ngày bắt đầu", ImGuiTableColumnFlags_WidthFixed, 110.0f);
                    ImGui::TableSetupColumn("Thời hạn", ImGuiTableColumnFlags_WidthFixed, 88.0f);
                    ImGui::TableSetupColumn("Tiền cọc", ImGuiTableColumnFlags_WidthFixed, 128.0f);
                    ImGui::TableSetupColumn("Trạng thái", ImGuiTableColumnFlags_WidthFixed, 135.0f);
                    ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 160.0f);
                    ImGui::TableHeadersRow();

                    db.hopDong.duyet([&](const Contract& c) {
                        if (statusFilter == 1 && !c.isConHieuLuc()) return;
                        if (statusFilter == 2 && c.isConHieuLuc()) return;
                        if (!query.empty()) {
                            bool match = gui::containsIgnoreCase(c.getMaHopDong(), query) ||
                                         gui::containsIgnoreCase(c.getMaPhong(), query) ||
                                         gui::containsIgnoreCase(c.getMaNguoiThue(), query);
                            if (!match) return;
                        }

                        ImGui::TableNextRow(0, 34.0f);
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

                        ImGui::TableSetColumnIndex(5);
                        ImGui::TextUnformatted(gui::formatMoney(c.getTienCoc()).c_str());

                        ImGui::TableSetColumnIndex(6);
                        gui::drawStatusBadge(c.getTrangThai());

                        ImGui::TableSetColumnIndex(7);
                        if (c.isConHieuLuc()) {
                            if (gui::drawWarningButton("Trả phòng", ImVec2(110, 0))) {
                                endTarget = c;
                                triggerEnd = true;
                            }
                        } else {
                            ImGui::TextColored(gui::colors::textFaint(), "—");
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
        if (triggerCreate) { ImGui::OpenPopup("Lập hợp đồng thuê mới"); triggerCreate = false; }
        if (triggerEnd)    { ImGui::OpenPopup("Xác nhận kết thúc hợp đồng"); triggerEnd = false; }

        ImVec2 center = ImGui::GetMainViewport()->GetCenter();

        // --- Lập hợp đồng ---
        ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(ImVec2(490, 0), ImGuiCond_Always);
        if (ImGui::BeginPopupModal("Lập hợp đồng thuê mới", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            DoublyLinkedList<Room> dsPhongTrong;
            db.phong.duyetTheoMa([&](const Room& r) {
                if (r.isTrong()) dsPhongTrong.insertBack(r);
            });

            DoublyLinkedList<Tenant> dsKhachSanSang;
            db.khach.duyet([&](const Tenant& t) {
                if (t.getTrangThai() == "Dang o" && t.getMaPhong().empty()) {
                    dsKhachSanSang.insertBack(t);
                }
            });

            ImGui::TextColored(gui::colors::textMuted(), "Mã hợp đồng (VD: HD006)");
            ImGui::SetNextItemWidth(-1);
            ImGui::InputText("##AddMaHD", addMaHD, sizeof(addMaHD));

            string chosenMaPhong;
            double suggestedPrice = 0;
            ImGui::Spacing();
            ImGui::TextColored(gui::colors::textMuted(), "Phòng trống");
            if (dsPhongTrong.isEmpty()) {
                ImGui::TextColored(gui::colors::danger(), "Không còn phòng nào ở trạng thái Trống.");
            } else {
                if (selRoomIdx >= dsPhongTrong.size()) selRoomIdx = 0;
                string previewPhong;
                int idx = 0;
                dsPhongTrong.traverseForward([&](const Room& r) {
                    if (idx == selRoomIdx) {
                        chosenMaPhong = r.getMaPhong();
                        suggestedPrice = r.getGiaCoBan();
                        previewPhong = r.getMaPhong() + "  ·  " + gui::formatMoney(r.getGiaCoBan());
                    }
                    idx++;
                });
                ImGui::SetNextItemWidth(-1);
                if (ImGui::BeginCombo("##SelectRoom", previewPhong.c_str())) {
                    int i = 0;
                    dsPhongTrong.traverseForward([&](const Room& r) {
                        string label = r.getMaPhong() + "  ·  " + gui::formatDouble2(r.getDienTich()) +
                                       " m²  ·  " + gui::formatMoney(r.getGiaCoBan());
                        bool selected = (i == selRoomIdx);
                        if (ImGui::Selectable(label.c_str(), selected)) {
                            selRoomIdx = i;
                            addTienCoc = r.getGiaCoBan();
                        }
                        if (selected) ImGui::SetItemDefaultFocus();
                        i++;
                    });
                    ImGui::EndCombo();
                }
            }

            // Chọn khách
            string chosenMaNT;
            ImGui::Spacing();
            ImGui::TextColored(gui::colors::textMuted(), "Khách thuê (chưa gán phòng)");
            if (dsKhachSanSang.isEmpty()) {
                ImGui::TextColored(gui::colors::danger(),
                                   "Không có khách sẵn sàng. Hãy thêm khách ở tab Khách thuê trước.");
            } else {
                if (selTenantIdx >= dsKhachSanSang.size()) selTenantIdx = 0;
                string previewKhach;
                int idx = 0;
                dsKhachSanSang.traverseForward([&](const Tenant& t) {
                    if (idx == selTenantIdx) {
                        chosenMaNT = t.getMaNguoiThue();
                        previewKhach = t.getMaNguoiThue() + "  ·  " + t.getHoTen();
                    }
                    idx++;
                });
                ImGui::SetNextItemWidth(-1);
                if (ImGui::BeginCombo("##SelectTenant", previewKhach.c_str())) {
                    int i = 0;
                    dsKhachSanSang.traverseForward([&](const Tenant& t) {
                        string label = t.getMaNguoiThue() + "  ·  " + t.getHoTen() + "  (" + t.getCccd() + ")";
                        bool selected = (i == selTenantIdx);
                        if (ImGui::Selectable(label.c_str(), selected)) {
                            selTenantIdx = i;
                        }
                        if (selected) ImGui::SetItemDefaultFocus();
                        i++;
                    });
                    ImGui::EndCombo();
                }
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            ImGui::TextColored(gui::colors::textMuted(), "Ngày bắt đầu (YYYY-MM-DD)");
            ImGui::SetNextItemWidth(-1);
            ImGui::InputText("##AddNgayBD", addNgayBD, sizeof(addNgayBD));

            ImGui::Spacing();
            ImGui::TextColored(gui::colors::textMuted(), "Thời hạn (tháng)");
            ImGui::SetNextItemWidth(-1);
            ImGui::InputInt("##AddThoiHan", &addThoiHan);

            ImGui::Spacing();
            ImGui::TextColored(gui::colors::textMuted(), "Tiền cọc (đồng)");
            if (suggestedPrice > 0) {
                float btnW = 140.0f;
                float textW = ImGui::CalcTextSize("Theo giá phòng").x + ImGui::GetStyle().FramePadding.x * 2.0f + 8.0f;
                if (textW > btnW) btnW = textW;
                ImGui::SetNextItemWidth(-(btnW + ImGui::GetStyle().ItemSpacing.x));
                ImGui::InputDouble("##AddCoc", &addTienCoc, 100000.0, 500000.0, "%.0f");
                ImGui::SameLine();
                if (gui::drawSecondaryButton("Theo giá phòng", ImVec2(btnW, 0))) addTienCoc = suggestedPrice;
            } else {
                ImGui::SetNextItemWidth(-1);
                ImGui::InputDouble("##AddCoc", &addTienCoc, 100000.0, 500000.0, "%.0f");
            }

            if (!addErr.empty()) {
                ImGui::Spacing();
                ImGui::TextColored(gui::colors::danger(), "%s", addErr.c_str());
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            bool canSubmit = !dsPhongTrong.isEmpty() && !dsKhachSanSang.isEmpty();
            if (!canSubmit) ImGui::BeginDisabled();
            if (ImGui::Button("Tạo hợp đồng", ImVec2(150, 34))) {
                string maHD = ui::toUpper(ui::trim(string(addMaHD)));
                string ngay = ui::trim(string(addNgayBD));
                if (gui::hasPipe(maHD)) {
                    addErr = "Mã hợp đồng không được chứa ký tự '|'";
                } else if (maHD.empty()) {
                    addErr = "Mã hợp đồng không được để trống";
                } else if (!ui::isValidDate(ngay)) {
                    addErr = "Ngày bắt đầu không hợp lệ (YYYY-MM-DD)";
                } else if (addThoiHan <= 0) {
                    addErr = "Thời hạn phải lớn hơn 0 tháng";
                } else {
                    string loi;
                    if (db.hopDong.taoHopDong(maHD, chosenMaPhong, chosenMaNT, ngay, addThoiHan, addTienCoc, loi)) {
                        db.luuTatCa();
                        toast.showSuccess("Đã tạo hợp đồng " + maHD + " cho phòng " + chosenMaPhong);
                        ImGui::CloseCurrentPopup();
                    } else {
                        addErr = loi;
                    }
                }
            }
            if (!canSubmit) ImGui::EndDisabled();

            ImGui::SameLine();
            if (gui::drawSecondaryButton("Hủy", ImVec2(100, 34))) ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }

        ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        if (ImGui::BeginPopupModal("Xác nhận kết thúc hợp đồng", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::Text("Kết thúc hợp đồng %s?", endTarget.getMaHopDong().c_str());
            ImGui::Spacing();
            ImGui::TextColored(gui::colors::textMuted(), "Phòng");
            ImGui::SameLine(110);
            ImGui::TextUnformatted(endTarget.getMaPhong().c_str());
            ImGui::TextColored(gui::colors::textMuted(), "Khách");
            ImGui::SameLine(110);
            ImGui::TextUnformatted(endTarget.getMaNguoiThue().c_str());
            ImGui::Spacing();
            ImGui::TextColored(gui::colors::textFaint(),
                               "Phòng sẽ chuyển về Trống và khách sẽ check-out.");
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            if (gui::drawWarningButton("Xác nhận trả phòng", ImVec2(175, 34))) {
                string loi;
                if (db.hopDong.ketThucHopDong(endTarget.getMaHopDong(), loi)) {
                    db.luuTatCa();
                    toast.showSuccess("Đã kết thúc hợp đồng " + endTarget.getMaHopDong());
                } else {
                    toast.showError(loi);
                }
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (gui::drawSecondaryButton("Hủy", ImVec2(100, 34))) ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }
    }
};

#endif
