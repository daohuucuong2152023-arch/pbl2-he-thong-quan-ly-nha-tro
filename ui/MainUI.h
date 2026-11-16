#ifndef MAINMENU_H
#define MAINMENU_H

#include <iostream>
#include "../service/DuLieu.h"
#include "InputHelper.h"
#include "RoomUI.h"
#include "ReportUI.h"

using namespace std;

class MainMenu {
private:
    DuLieu& db;
    RoomMenu roomMenu;
    ReportMenu reportMenu;

    bool login() const {
        const string ADMIN_USER = "admin";
        const string ADMIN_PASS = "123456";
        const int MAX_ATTEMPTS = 3;

        for (int attempt = 1; attempt <= MAX_ATTEMPTS; attempt++) {
            ui::clearScreen();
            cout << "==============================" << endl;
            cout << "   QUAN LY NHA TRO - ADMIN" << endl;
            cout << "==============================" << endl;
            string user = ui::trim(ui::readLine("Tai khoan: "));
            string pass = ui::readPassword("Mat khau : ");
            if (user == ADMIN_USER && pass == ADMIN_PASS) return true;
            cout << "Sai tai khoan hoac mat khau (" << attempt << "/" << MAX_ATTEMPTS << ")" << endl;
            ui::pause();
        }
        return false;
    }

    void hienMenu() const {
        int khachDangO = 0;
        db.khach.duyet([&khachDangO](const Tenant& t) {
            if (t.getTrangThai() == "Dang o") khachDangO++;
        });

        ui::clearScreen();
        cout << "========== QUAN LY NHA TRO ==========" << endl;
        cout << "Phong: " << db.thongKe.tongSoPhong() << " (trong: " << db.phong.demPhongTrong() << ")"
             << " | Khach dang o: " << khachDangO << endl;
        cout << "Cho check-in: " << db.khach.soNguoiCho()
             << " | Hoa don chua thu: " << db.hoaDon.demChuaThanhToan() << endl;
        cout << "-------------------------------------" << endl;
        cout << "1. Quan ly phong" << endl;
        cout << "2. Thong ke" << endl;
        cout << "0. Luu va thoat" << endl;
        cout << "-------------------------------------" << endl;
    }

public:
    explicit MainMenu(DuLieu& d) : db(d), roomMenu(d), reportMenu(d) {}

    bool run() {
        if (!login()) {
            cout << "Dang nhap that bai. Thoat chuong trinh." << endl;
            return false;
        }

        int chon;
        do {
            hienMenu();
            chon = ui::readInt("Chon: ");

            switch (chon) {
                case 1: roomMenu.run(); break;
                case 2: reportMenu.run(); break;
                case 0: break;
                default:
                    cout << "Lua chon khong hop le!" << endl;
                    ui::pause();
            }
        } while (chon != 0);

        return true;
    }
};

#endif