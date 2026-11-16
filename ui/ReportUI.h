#ifndef REPORTMENU_H
#define REPORTMENU_H

#include <iostream>
#include "../service/DuLieu.h"
#include "InputHelper.h"

using namespace std;

class ReportMenu {
private:
    DuLieu& db;

    void doanhThuThang() const {
        string thang = ui::readMonth("Thang (YYYY-MM): ");
        cout << "Doanh thu thang " << thang << ": " << db.thongKe.doanhThuThang(thang) << " VND" << endl;
        ui::pause();
    }

    void doanhThuNam() const {
        string nam = ui::readDigits("Nam (YYYY): ", 4, false);
        cout << "Doanh thu nam " << nam << ": " << db.thongKe.doanhThuNam(nam) << " VND" << endl;
        ui::pause();
    }

    void congNo() const {
        DoublyLinkedList<Invoice> no = db.thongKe.layHoaDonChuaThanhToan();
        cout << "------ HOA DON CHUA THANH TOAN ------" << endl;
        if (no.isEmpty()) {
            cout << "(Khong co hoa don nao con no)" << endl;
        } else {
            no.traverseForward([](const Invoice& i) { i.display(); });
        }
        cout << "Tong cong no: " << db.thongKe.tongCongNo() << " VND" << endl;
        ui::pause();
    }

    void lapDay() const {
        cout << "Tong so phong: " << db.thongKe.tongSoPhong() << endl;
        cout << "Dang thue: " << db.thongKe.demPhongTheoTrangThai("Dang thue") << endl;
        cout << "Trong: " << db.thongKe.demPhongTheoTrangThai("Trong") << endl;
        cout << "Dang sua chua: " << db.thongKe.demPhongTheoTrangThai("Dang sua chua") << endl;
        cout << "Ti le lap day: " << db.thongKe.tiLeLapDay() << "%" << endl;
        ui::pause();
    }

    void tieuThuCaoNhat() const {
        string thang = ui::readMonth("Thang (YYYY-MM): ");
        string ma;
        double tien = 0;
        if (db.thongKe.phongTieuThuCaoNhat(thang, ma, tien)) {
            cout << "Phong tieu thu dien nuoc cao nhat thang " << thang << ": "
                 << ma << " (" << tien << " VND)" << endl;
        } else {
            cout << "Khong co hoa don nao trong thang " << thang << endl;
        }
        ui::pause();
    }

public:
    explicit ReportMenu(DuLieu& d) : db(d) {}

    void run() {
        int chon;
        do {
            ui::clearScreen();
            cout << "========== THONG KE ==========" << endl;
            cout << "1. Doanh thu theo thang" << endl;
            cout << "2. Doanh thu theo nam" << endl;
            cout << "3. Cong no (hoa don chua thanh toan)" << endl;
            cout << "4. Ti le lap day phong" << endl;
            cout << "5. Phong tieu thu dien nuoc cao nhat" << endl;
            cout << "0. Quay lai" << endl;
            chon = ui::readInt("Chon: ");

            switch (chon) {
                case 1: doanhThuThang(); break;
                case 2: doanhThuNam(); break;
                case 3: congNo(); break;
                case 4: lapDay(); break;
                case 5: tieuThuCaoNhat(); break;
                case 0: break;
                default:
                    cout << "Lua chon khong hop le!" << endl;
                    ui::pause();
            }
        } while (chon != 0);
    }
};

#endif