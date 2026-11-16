#ifndef THONGKESERVICE_H
#define THONGKESERVICE_H

#include <string>
#include "../models/Room.h"
#include "../models/Invoice.h"
#include "../data_structures/DoublyLinkedList.h"

using namespace std;

class ThongKeService {
private:
    const DoublyLinkedList<Room>& dsPhong;
    const DoublyLinkedList<Invoice>& dsHoaDon;
public:
    ThongKeService(const DoublyLinkedList<Room>& p, const DoublyLinkedList<Invoice>& h);
    double doanhThuThang(const string& thangNam) const;
    double doanhThuNam(const string& nam) const;
    double tongCongNo() const;
    DoublyLinkedList<Invoice> layHoaDonChuaThanhToan() const;
    int demPhongTheoTrangThai(const string& trangThai) const;
    int tongSoPhong() const;
    double tiLeLapDay() const;
    bool phongTieuThuCaoNhat(const string& thangNam, string& maPhong, double& soTien) const;
};

inline ThongKeService::ThongKeService(const DoublyLinkedList<Room>& p, const DoublyLinkedList<Invoice>& h)
    : dsPhong(p), dsHoaDon(h) {}

inline double ThongKeService::doanhThuThang(const string& thangNam) const {
    double tong = 0;
    dsHoaDon.traverseForward([&](const Invoice& i) {
        if (i.getThangNam() == thangNam && i.isDaThanhToan()) tong += i.tinhTongTien();
    });
    return tong;
}

inline double ThongKeService::doanhThuNam(const string& nam) const {
    double tong = 0;
    dsHoaDon.traverseForward([&](const Invoice& i) {
        const string& t = i.getThangNam();
        bool khop = t.size() >= nam.size() && t.compare(0, nam.size(), nam) == 0;
        if (khop && i.isDaThanhToan()) tong += i.tinhTongTien();
    });
    return tong;
}

inline double ThongKeService::tongCongNo() const {
    double tong = 0;
    dsHoaDon.traverseForward([&](const Invoice& i) {
        if (!i.isDaThanhToan()) tong += i.tinhTongTien();
    });
    return tong;
}

inline DoublyLinkedList<Invoice> ThongKeService::layHoaDonChuaThanhToan() const {
    DoublyLinkedList<Invoice> kq;
    dsHoaDon.traverseForward([&kq](const Invoice& i) {
        if (!i.isDaThanhToan()) kq.insertBack(i);
    });
    return kq;
}

inline int ThongKeService::demPhongTheoTrangThai(const string& trangThai) const {
    int dem = 0;
    dsPhong.traverseForward([&](const Room& r) {
        if (r.getTrangThai() == trangThai) dem++;
    });
    return dem;
}

inline int ThongKeService::tongSoPhong() const { return dsPhong.size(); }

inline double ThongKeService::tiLeLapDay() const {
    int tong = tongSoPhong();
    if (tong == 0) return 0;
    return 100.0 * demPhongTheoTrangThai("Dang thue") / tong;
}

inline bool ThongKeService::phongTieuThuCaoNhat(const string& thangNam, string& maPhong, double& soTien) const {
    bool co = false;
    double max = 0;
    string ma;
    dsHoaDon.traverseForward([&](const Invoice& i) {
        if (i.getThangNam() != thangNam) return;
        double tien = i.tinhTienDien() + i.tinhTienNuoc();
        if (!co || tien > max) { co = true; max = tien; ma = i.getMaPhong(); }
    });
    if (co) { maPhong = ma; soTien = max; }
    return co;
}

#endif