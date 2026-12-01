#ifndef ROOMMENU_H
#define ROOMMENU_H

#include <iostream>
#include "../service/DuLieu.h"
#include "InputHelper.h"

using namespace std;

class RoomMenu {
private:
    DuLieu& db;

    void them() {
        string ma = ui::toUpper(ui::readText("Ma phong (VD: P301): ", false));
        Room tonTai;
        if (db.phong.timPhong(ma, tonTai)) {
            cout << "Ma phong " << ma << " da ton tai!" << endl;
            ui::pause();
            return;
        }
        double dienTich = ui::readPositiveDouble("Dien tich (m2): ");
        double giaCoBan = ui::readPositiveDouble("Gia co ban (VND/thang): ");

        Room moi(ma, dienTich, giaCoBan, "Trong");
        string loi;
        if (db.phong.themPhong(moi, loi)) {
            db.undo.ghiNhanThem(moi);
            db.luuTatCa();
            cout << "Da them phong:" << endl;
            moi.display();
        } else {
            cout << "Loi: " << loi << endl;
        }
        ui::pause();
    }

    void sua() {
        string ma = ui::toUpper(ui::readText("Nhap ma phong can sua: ", false));
        Room r;
        if (!db.phong.timPhong(ma, r)) {
            cout << "Khong tim thay phong " << ma << endl;
            ui::pause();
            return;
        }
        r.display();
        cout << "(Nhan Enter de giu nguyen gia tri cu)" << endl;

        double dienTich = ui::readOptionalPositiveDouble("Dien tich moi: ", r.getDienTich());
        double giaCoBan = ui::readOptionalPositiveDouble("Gia co ban moi: ", r.getGiaCoBan());

        string loi;
        if (!db.phong.capNhatThongTin(ma, dienTich, giaCoBan, loi)) {
            cout << "Loi: " << loi << endl;
            ui::pause();
            return;
        }

        if (r.getTrangThai() == "Dang thue") {
            cout << "Phong dang co nguoi thue nen khong doi duoc trang thai." << endl;
        } else {
            cout << "Trang thai moi: 1. Trong  2. Dang sua chua" << endl;
            string tt = ui::readText("Chon (Enter de giu nguyen): ", true);
            bool ok = true;
            if (tt == "1" && r.getTrangThai() == "Dang sua chua") {
                ok = db.phong.hoanTatSuaChua(ma, loi);
            } else if (tt == "2" && r.getTrangThai() == "Trong") {
                ok = db.phong.baoTri(ma, loi);
            } else if (!tt.empty() && tt != "1" && tt != "2") {
                cout << "Lua chon khong hop le, giu nguyen trang thai." << endl;
            }
            if (!ok) cout << "Loi: " << loi << endl;
        }

        db.undo.ghiNhanSua(r);
        db.luuTatCa();
        Room moi;
        db.phong.timPhong(ma, moi);
        cout << "Da cap nhat phong:" << endl;
        moi.display();
        ui::pause();
    }

    void xoa() {
        string ma = ui::toUpper(ui::readText("Nhap ma phong can xoa: ", false));
        Room r;
        if (!db.phong.timPhong(ma, r)) {
            cout << "Khong tim thay phong " << ma << endl;
            ui::pause();
            return;
        }
        r.display();
        if (!r.isTrong()) {
            cout << "Chi xoa duoc phong dang trong. Neu phong dang thue, hay lam thu tuc tra phong truoc." << endl;
            ui::pause();
            return;
        }
        if (ui::confirm("Ban co chac muon xoa phong " + ma + "?")) {
            string loi;
            if (db.phong.xoaPhong(ma, loi)) {
                db.undo.ghiNhanXoa(r);
                db.luuTatCa();
                cout << "Da xoa phong " << ma << endl;
            } else {
                cout << "Loi: " << loi << endl;
            }
        } else {
            cout << "Da huy." << endl;
        }
        ui::pause();
    }

    void tim() {
        string ma = ui::toUpper(ui::readText("Nhap ma phong can tim: ", false));
        Room r;
        if (!db.phong.timPhong(ma, r)) {
            cout << "Khong tim thay phong " << ma << endl;
            ui::pause();
            return;
        }
        r.display();
        if (r.getTrangThai() == "Dang thue") {
            Contract c;
            Tenant t;
            if (db.hopDong.timHopDongHienTaiCuaPhong(ma, c) && db.khach.tim(c.getMaNguoiThue(), t)) {
                cout << "Nguoi dang thue:" << endl;
                t.display();
            }
        }
        ui::pause();
    }

    void xemTatCa() const {
        cout << "------ DANH SACH PHONG ------" << endl;
        if (db.thongKe.tongSoPhong() == 0) {
            cout << "(Chua co phong nao)" << endl;
        } else {
            db.phong.duyetTheoMa([](const Room& r) { r.display(); });
        }
        ui::pause();
    }

    void xemTrong() const {
        int dem = 0;
        cout << "------ PHONG TRONG ------" << endl;
        db.phong.duyetTheoMa([&dem](const Room& r) {
            if (r.isTrong()) {
                r.display();
                dem++;
            }
        });
        if (dem == 0) cout << "(Khong con phong trong)" << endl;
        ui::pause();
    }

    void hoanTac() {
        RoomHistory ganNhat;
        if (!db.undo.xemGanNhat(ganNhat)) {
            cout << "Chua co thao tac nao de hoan tac." << endl;
            ui::pause();
            return;
        }
        cout << "Thao tac gan nhat: " << ganNhat.loai << " phong " << ganNhat.duLieu.getMaPhong() << endl;
        if (ui::confirm("Ban co muon hoan tac thao tac nay?")) {
            string moTa, loi;
            if (db.undo.hoanTac(moTa, loi)) {
                db.luuTatCa();
                cout << moTa << endl;
            } else {
                cout << "Loi: " << loi << endl;
            }
        } else {
            cout << "Da huy." << endl;
        }
        ui::pause();
    }

public:
    explicit RoomMenu(DuLieu& d) : db(d) {}

    void run() {
        int chon;
        do {
            ui::clearScreen();
            cout << "======== QUAN LY PHONG ========" << endl;
            cout << "1. Them phong" << endl;
            cout << "2. Sua phong" << endl;
            cout << "3. Xoa phong" << endl;
            cout << "4. Tim phong theo ma" << endl;
            cout << "5. Xem danh sach (theo ma tang dan)" << endl;
            cout << "6. Xem phong trong" << endl;
            cout << "7. Hoan tac thao tac gan nhat (" << db.undo.soThaoTac() << ")" << endl;
            cout << "0. Quay lai" << endl;
            chon = ui::readInt("Chon: ");

            switch (chon) {
                case 1: them(); break;
                case 2: sua(); break;
                case 3: xoa(); break;
                case 4: tim(); break;
                case 5: xemTatCa(); break;
                case 6: xemTrong(); break;
                case 7: hoanTac(); break;
                case 0: break;
                default:
                    cout << "Lua chon khong hop le!" << endl;
                    ui::pause();
            }
        } while (chon != 0);
    }
};

#endif  