#ifndef GUITENANTSTAB_H
#define GUITENANTSTAB_H

#include <string>
#include <cstdio>
#include "../service/DuLieu.h"
#include "GuiTheme.h"

using namespace std;

class GuiTenantsTab {
private:
    char searchBuf[64] = "";
    int statusFilter = 0; // 0: Tất cả, 1: Đang ở, 2: Đã trả phòng

    bool triggerAdd = false;
    char addMa[32] = "";
    char addTen[64] = "";
    char addCccd[32] = "";
    char addSdt[32] = "";
    char addNgay[16] = "2026-12-01";
    string addErr;

    bool triggerQueue = false;
    char qMa[32] = "";
    char qTen[64] = "";
    char qCccd[32] = "";
    char qSdt[32] = "";
    string qErr;

    bool triggerDelete = false;
    Tenant deleteTarget;

    void drawToolbar(DuLieu& db, gui::ToastState& toast) {
        if (gui::beginCard("##TenantToolbar", ImVec2(0, 64), 12.0f)) {
            ImGui::SetNextItemWidth(240);
            ImGui::InputTextWithHint("##SearchTenant", "Tìm mã, tên, CCCD, phòng...",
                                     searchBuf, sizeof(searchBuf));
            ImGui::SameLine();

            const char* filters[] = { "Tất cả", "Đang ở", "Đã trả phòng" };
            ImGui::SetNextItemWidth(150);
            gui::drawCombo("##FilterTenant", &statusFilter, filters, 3);
            ImGui::SameLine();

            if (ImGui::Button("+ Thêm khách", ImVec2(130, 0))) {
                addMa[0] = addTen[0] = addCccd[0] = addSdt[0] = '\0';
                addErr.clear();
                triggerAdd = true;
            }
            ImGui::SameLine();
            if (gui::drawSecondaryButton("+ Xếp hàng chờ", ImVec2(140, 0))) {
                qMa[0] = qTen[0] = qCccd[0] = qSdt[0] = '\0';
                qErr.clear();
                triggerQueue = true;
            }
            ImGui::SameLine();

            int cho = db.khach.soNguoiCho();
            char qBtn[64];
            snprintf(qBtn, sizeof(qBtn), "Nhận từ hàng chờ (%d)", cho);
            if (cho == 0) ImGui::BeginDisabled();
            if (gui::drawSuccessButton(qBtn, ImVec2(180, 0))) {
                Tenant kq;
                string loi;
                if (db.khach.chuyenTuHangCho(kq, loi)) {
                    db.luuTatCa();
                    toast.showSuccess("Đã chuyển " + kq.getMaNguoiThue() + " (" + kq.getHoTen() + ") từ hàng chờ");
                } else {
                    toast.showError(loi);
                }
            }
            if (cho == 0) ImGui::EndDisabled();
        }
        gui::endCard();
    }

    void drawQueuePanel(DuLieu& db) {
        // Hien thi hang cho FIFO de nguoi dung thay thu tu
        if (gui::beginCard("##QueuePanel", ImVec2(0, 0), 14.0f)) {
            ImGui::TextColored(gui::colors::textMain(), "Hàng chờ check-in (FIFO)");
            ImGui::SameLine(0, 10);
            ImGui::TextColored(gui::colors::textFaint(), "%d khách", db.khach.soNguoiCho());
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            // Queue khong ho tro duyet: rut het ra DLL de hien thi roi nap lai dung thu tu FIFO
            DoublyLinkedList<Tenant> tmp;
            while (!db.hangCho.isEmpty()) {
                Tenant t;
                if (!db.hangCho.dequeue(t)) break;
                tmp.insertBack(t);
            }
            tmp.traverseForward([&](const Tenant& t) { db.hangCho.enqueue(t); });

            if (tmp.isEmpty()) {
                gui::drawEmptyState("Hàng chờ đang trống",
                                    "Dùng nút \"+ Xếp hàng chờ\" để thêm khách vào cuối hàng");
            } else {
                int i = 0;
                tmp.traverseForward([&](const Tenant& t) {
                    i++;
                    ImGui::PushID(i);
                    ImGui::TextColored(gui::colors::textFaint(), "%d.", i);
                    ImGui::SameLine(36);
                    ImGui::TextUnformatted(t.getMaNguoiThue().c_str());
                    ImGui::SameLine(120);
                    ImGui::TextUnformatted(t.getHoTen().c_str());
                    ImGui::SameLine(300);
                    ImGui::TextColored(gui::colors::textMuted(), "%s", t.getCccd().c_str());
                    ImGui::SameLine(440);
                    ImGui::TextColored(gui::colors::textMuted(), "%s", t.getSoDienThoai().c_str());
                    ImGui::PopID();
                });
            }
        }
        gui::endCard();
    }

public:
    void render(DuLieu& db, gui::ToastState& toast, ImFont* titleFont) {
        gui::drawSectionHeading("Khách thuê & Hàng chờ",
                                "Danh sách khách lưu bằng danh sách liên kết đôi · Hàng chờ FIFO bằng Queue",
                                titleFont);

        drawToolbar(db, toast);
        ImGui::Spacing();

        if (gui::beginCard("##TenantTableCard", ImVec2(0, 330), 14.0f)) {
            int dangO = 0, tong = 0;
            db.khach.duyet([&](const Tenant& t) {
                tong++;
                if (t.getTrangThai() == "Dang o") dangO++;
            });

            ImGui::TextColored(gui::colors::textMuted(), "Tổng");
            ImGui::SameLine(0, 6);
            ImGui::TextColored(gui::colors::textMain(), "%d khách", tong);
            ImGui::SameLine(0, 18);
            ImGui::TextColored(gui::colors::success(), "%d đang ở", dangO);
            ImGui::SameLine(0, 18);
            ImGui::TextColored(gui::colors::warning(), "%d trong hàng chờ", db.khach.soNguoiCho());

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            string query = ui::trim(string(searchBuf));
            const char* filterStates[] = { "", "Dang o", "Da tra phong" };
            string wantState = filterStates[statusFilter];

            int shown = 0;
            db.khach.duyet([&](const Tenant& t) {
                if (!wantState.empty() && t.getTrangThai() != wantState) return;
                if (!query.empty()) {
                    bool match = gui::containsIgnoreCase(t.getMaNguoiThue(), query) ||
                                 gui::containsIgnoreCase(t.getHoTen(), query) ||
                                 gui::containsIgnoreCase(t.getCccd(), query) ||
                                 gui::containsIgnoreCase(t.getMaPhong(), query) ||
                                 gui::containsIgnoreCase(t.getSoDienThoai(), query);
                    if (!match) return;
                }
                shown++;
            });

            if (shown == 0) {
                gui::drawEmptyState("Không có khách thuê nào khớp bộ lọc",
                                    "Thử xóa từ khóa hoặc đổi trạng thái");
            } else {
                ImGuiTableFlags flags = gui::tableFlags();
                if (ImGui::BeginTable("TenantsTable", 8, flags)) {
                    ImGui::TableSetupScrollFreeze(0, 1);
                    ImGui::TableSetupColumn("Mã KH", ImGuiTableColumnFlags_WidthFixed, 80.0f);
                    ImGui::TableSetupColumn("Họ tên", ImGuiTableColumnFlags_WidthStretch, 1.3f);
                    ImGui::TableSetupColumn("CCCD", ImGuiTableColumnFlags_WidthFixed, 120.0f);
                    ImGui::TableSetupColumn("Số ĐT", ImGuiTableColumnFlags_WidthFixed, 108.0f);
                    ImGui::TableSetupColumn("Phòng", ImGuiTableColumnFlags_WidthFixed, 72.0f);
                    ImGui::TableSetupColumn("Tiền cọc", ImGuiTableColumnFlags_WidthStretch, 1.0f);
                    ImGui::TableSetupColumn("Trạng thái", ImGuiTableColumnFlags_WidthFixed, 130.0f);
                    ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 60.0f);
                    ImGui::TableHeadersRow();

                    db.khach.duyet([&](const Tenant& t) {
                        if (!wantState.empty() && t.getTrangThai() != wantState) return;
                        if (!query.empty()) {
                            bool match = gui::containsIgnoreCase(t.getMaNguoiThue(), query) ||
                                         gui::containsIgnoreCase(t.getHoTen(), query) ||
                                         gui::containsIgnoreCase(t.getCccd(), query) ||
                                         gui::containsIgnoreCase(t.getMaPhong(), query) ||
                                         gui::containsIgnoreCase(t.getSoDienThoai(), query);
                            if (!match) return;
                        }

                        ImGui::TableNextRow(0, 34.0f);
                        ImGui::PushID(t.getMaNguoiThue().c_str());

                        ImGui::TableSetColumnIndex(0);
                        ImGui::TextUnformatted(t.getMaNguoiThue().c_str());

                        ImGui::TableSetColumnIndex(1);
                        ImGui::TextUnformatted(t.getHoTen().c_str());

                        ImGui::TableSetColumnIndex(2);
                        ImGui::TextUnformatted(t.getCccd().c_str());

                        ImGui::TableSetColumnIndex(3);
                        ImGui::TextUnformatted(t.getSoDienThoai().c_str());

                        ImGui::TableSetColumnIndex(4);
                        ImGui::TextUnformatted(t.getMaPhong().empty() ? "—" : t.getMaPhong().c_str());

                        ImGui::TableSetColumnIndex(5);
                        ImGui::TextUnformatted(gui::formatMoney(t.getTienCoc()).c_str());

                        ImGui::TableSetColumnIndex(6);
                        gui::drawStatusBadge(t.getTrangThai());

                        ImGui::TableSetColumnIndex(7);
                        bool dangThuePhong = (t.getTrangThai() == "Dang o" && !t.getMaPhong().empty());
                        if (dangThuePhong) ImGui::BeginDisabled();
                        if (gui::drawDangerButton("Xóa", ImVec2(52, 0))) {
                            deleteTarget = t;
                            triggerDelete = true;
                        }
                        if (dangThuePhong) ImGui::EndDisabled();
                        if (dangThuePhong && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
                            ImGui::SetTooltip("Khách đang thuê phòng — kết thúc hợp đồng trước");
                        }

                        ImGui::PopID();
                    });

                    ImGui::EndTable();
                }
            }
        }
        gui::endCard();

        ImGui::Spacing();
        drawQueuePanel(db);

        renderModals(db, toast);
    }

private:
    void renderModals(DuLieu& db, gui::ToastState& toast) {
        if (triggerAdd)    { ImGui::OpenPopup("Thêm khách thuê mới"); triggerAdd = false; }
        if (triggerQueue)  { ImGui::OpenPopup("Xếp khách vào hàng chờ"); triggerQueue = false; }
        if (triggerDelete) { ImGui::OpenPopup("Xác nhận xóa khách thuê"); triggerDelete = false; }

        ImVec2 center = ImGui::GetMainViewport()->GetCenter();

        // --- Thêm khách ---
        ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(ImVec2(440, 0), ImGuiCond_Appearing);
        if (ImGui::BeginPopupModal("Thêm khách thuê mới", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::TextColored(gui::colors::textMuted(), "Mã người thuê (VD: TN006)");
            ImGui::SetNextItemWidth(-1);
            ImGui::InputText("##AddMaNT", addMa, sizeof(addMa));

            ImGui::Spacing();
            ImGui::TextColored(gui::colors::textMuted(), "Họ và tên");
            ImGui::SetNextItemWidth(-1);
            ImGui::InputText("##AddTenNT", addTen, sizeof(addTen));

            ImGui::Spacing();
            ImGui::TextColored(gui::colors::textMuted(), "CCCD");
            ImGui::SetNextItemWidth(-1);
            ImGui::InputText("##AddCccd", addCccd, sizeof(addCccd));

            ImGui::Spacing();
            ImGui::TextColored(gui::colors::textMuted(), "Số điện thoại");
            ImGui::SetNextItemWidth(-1);
            ImGui::InputText("##AddSdt", addSdt, sizeof(addSdt));

            ImGui::Spacing();
            ImGui::TextColored(gui::colors::textMuted(), "Ngày check-in (YYYY-MM-DD)");
            ImGui::SetNextItemWidth(-1);
            ImGui::InputText("##AddNgay", addNgay, sizeof(addNgay));

            if (!addErr.empty()) {
                ImGui::Spacing();
                ImGui::TextColored(gui::colors::danger(), "%s", addErr.c_str());
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            if (ImGui::Button("Lưu khách thuê", ImVec2(150, 34))) {
                string ma = ui::toUpper(ui::trim(string(addMa)));
                string ten = ui::trim(string(addTen));
                string cc = ui::trim(string(addCccd));
                string sdt = ui::trim(string(addSdt));
                string ngay = ui::trim(string(addNgay));

                if (gui::hasPipe(ma) || gui::hasPipe(ten) || gui::hasPipe(cc) || gui::hasPipe(sdt)) {
                    addErr = "Không được nhập ký tự '|'";
                } else if (!ngay.empty() && !ui::isValidDate(ngay)) {
                    addErr = "Ngày check-in không hợp lệ (YYYY-MM-DD)";
                } else {
                    Tenant moi(ma, ten, cc, sdt, "", 0.0, ngay);
                    string loi;
                    if (db.khach.them(moi, loi)) {
                        db.luuTatCa();
                        toast.showSuccess("Đã thêm khách thuê " + ma);
                        ImGui::CloseCurrentPopup();
                    } else {
                        addErr = loi;
                    }
                }
            }
            ImGui::SameLine();
            if (gui::drawSecondaryButton("Hủy", ImVec2(100, 34))) ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }

        // --- Xếp hàng chờ ---
        ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(ImVec2(440, 0), ImGuiCond_Appearing);
        if (ImGui::BeginPopupModal("Xếp khách vào hàng chờ", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::TextColored(gui::colors::textFaint(), "Khách sẽ được đưa vào cuối hàng đợi FIFO.");
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            ImGui::TextColored(gui::colors::textMuted(), "Mã người thuê (VD: TN010)");
            ImGui::SetNextItemWidth(-1);
            ImGui::InputText("##QMa", qMa, sizeof(qMa));

            ImGui::Spacing();
            ImGui::TextColored(gui::colors::textMuted(), "Họ và tên");
            ImGui::SetNextItemWidth(-1);
            ImGui::InputText("##QTen", qTen, sizeof(qTen));

            ImGui::Spacing();
            ImGui::TextColored(gui::colors::textMuted(), "CCCD (bắt buộc)");
            ImGui::SetNextItemWidth(-1);
            ImGui::InputText("##QCccd", qCccd, sizeof(qCccd));

            ImGui::Spacing();
            ImGui::TextColored(gui::colors::textMuted(), "Số điện thoại");
            ImGui::SetNextItemWidth(-1);
            ImGui::InputText("##QSdt", qSdt, sizeof(qSdt));

            if (!qErr.empty()) {
                ImGui::Spacing();
                ImGui::TextColored(gui::colors::danger(), "%s", qErr.c_str());
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            if (ImGui::Button("Đưa vào hàng chờ", ImVec2(165, 34))) {
                string ma = ui::toUpper(ui::trim(string(qMa)));
                string ten = ui::trim(string(qTen));
                string cc = ui::trim(string(qCccd));
                string sdt = ui::trim(string(qSdt));

                if (gui::hasPipe(ma) || gui::hasPipe(ten) || gui::hasPipe(cc) || gui::hasPipe(sdt)) {
                    qErr = "Không được nhập ký tự '|'";
                } else if (cc.empty()) {
                    qErr = "CCCD không được để trống";
                } else {
                    Tenant moi(ma, ten, cc, sdt, "", 0.0, "");
                    string loi;
                    if (db.khach.xepHangCho(moi, loi)) {
                        db.luuTatCa();
                        toast.showSuccess("Đã xếp " + ma + " vào hàng chờ");
                        ImGui::CloseCurrentPopup();
                    } else {
                        qErr = loi;
                    }
                }
            }
            ImGui::SameLine();
            if (gui::drawSecondaryButton("Hủy", ImVec2(100, 34))) ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }

        // --- Xóa khách ---
        ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        if (ImGui::BeginPopupModal("Xác nhận xóa khách thuê", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::Text("Xóa khách thuê %s?", deleteTarget.getMaNguoiThue().c_str());
            ImGui::TextColored(gui::colors::textMuted(), "%s", deleteTarget.getHoTen().c_str());
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            if (gui::drawDangerButton("Xác nhận xóa", ImVec2(140, 34))) {
                string loi;
                if (db.khach.xoa(deleteTarget.getMaNguoiThue(), loi)) {
                    db.luuTatCa();
                    toast.showSuccess("Đã xóa khách thuê " + deleteTarget.getMaNguoiThue());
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
