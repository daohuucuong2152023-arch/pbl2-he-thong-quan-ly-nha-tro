#ifndef INVOICESERVICE_H
#define INVOICESERVICE_H

#include <string>
#include "../models/Invoice.h"
#include "../data_structures/DoublyLinkedList.h"
#include "RoomService.h"

using namespace std;

class InvoiceService {
private:
    DoublyLinkedList<Invoice>& ds;
    RoomService& phongSv;

public:
    InvoiceService(DoublyLinkedList<Invoice>& d, RoomService& p);
    bool taoHoaDon(const string& maHD, const string& maPhong, const string& thangNam,
                   double dienCu, double dienMoi, double nuocCu, double nuocMoi,
                   double donGiaDien, double donGiaNuoc, string& loi);
    bool thanhToan(const string& maHD, string& loi);
    bool timHoaDon(const string& maHD, Invoice& kq) const;
    bool layChiSoCu(const string& maPhong, double& dien, double& nuoc) const;
    //double doanhThuThang(const string& thangNam) const;  
    //double tongCongNo() const;                            
    int demChuaThanhToan() const;
    template <class Func>
    void duyet(Func f) const { ds.traverseForward(f); }
};

inline InvoiceService::InvoiceService(DoublyLinkedList<Invoice>& d, RoomService& p)
    : ds(d), phongSv(p) {}

inline bool InvoiceService::timHoaDon(const string& maHD, Invoice& kq) const {
    return ds.findIf([&maHD](const Invoice& i) { return i.getMaHoaDon() == maHD; }, kq);
}

inline bool InvoiceService::layChiSoCu(const string& maPhong, double& dien, double& nuoc) const {
    bool co = false;
    ds.traverseForward([&](const Invoice& i) {
        if (i.getMaPhong() == maPhong) {
            dien = i.getChiSoDienMoi();
            nuoc = i.getChiSoNuocMoi();
            co = true; 
        }
    });
    return co;
}

inline bool InvoiceService::taoHoaDon(const string& maHD, const string& maPhong, const string& thangNam,
                                      double dienCu, double dienMoi, double nuocCu, double nuocMoi,
                                      double donGiaDien, double donGiaNuoc, string& loi) {
    if (maHD.empty() || thangNam.empty()) { loi = "Thieu ma hoa don hoac thang/nam"; return false; }
    if (dienCu < 0 || nuocCu < 0)         { loi = "Chi so cu khong duoc am"; return false; }
    if (dienMoi < dienCu)                 { loi = "Chi so dien moi phai >= chi so cu"; return false; }
    if (nuocMoi < nuocCu)                 { loi = "Chi so nuoc moi phai >= chi so cu"; return false; }
    if (donGiaDien < 0 || donGiaNuoc < 0) { loi = "Don gia khong duoc am"; return false; }

    Room p;
    if (!phongSv.timPhong(maPhong, p)) { loi = "Khong tim thay phong"; return false; }
    if (p.getTrangThai() != "Dang thue") { loi = "Phong khong co nguoi thue, khong lap hoa don"; return false; }

    Invoice tmp;
    if (timHoaDon(maHD, tmp)) { loi = "Ma hoa don da ton tai"; return false; }

    bool trung = false;
    ds.traverseForward([&](const Invoice& i) {
        if (i.getMaPhong() == maPhong && i.getThangNam() == thangNam) trung = true;
    });
    if (trung) { loi = "Phong nay da co hoa don thang " + thangNam; return false; }

    ds.insertBack(Invoice(maHD, maPhong, thangNam, dienCu, dienMoi, nuocCu, nuocMoi,
                          donGiaDien, donGiaNuoc, p.getGiaCoBan()));
    return true;
}

inline bool InvoiceService::thanhToan(const string& maHD, string& loi) {
    Invoice i;
    if (!timHoaDon(maHD, i)) { loi = "Khong tim thay hoa don"; return false; }
    if (i.isDaThanhToan())   { loi = "Hoa don da thanh toan roi"; return false; }
    ds.updateIf([&maHD](const Invoice& x) { return x.getMaHoaDon() == maHD; },
                [](Invoice& x) { x.danhDauDaThanhToan(); });
    return true;
}

// inline double InvoiceService::doanhThuThang(const string& thangNam) const {
//     double tong = 0;
//     ds.traverseForward([&](const Invoice& i) {
//         if (i.getThangNam() == thangNam && i.isDaThanhToan()) tong += i.tinhTongTien();
//     });
//     return tong;
// }

// inline double InvoiceService::tongCongNo() const {
//     double tong = 0;
//     ds.traverseForward([&](const Invoice& i) { if (!i.isDaThanhToan()) tong += i.tinhTongTien(); });
//     return tong;
// }

inline int InvoiceService::demChuaThanhToan() const {
    int dem = 0;
    ds.traverseForward([&dem](const Invoice& i) { if (!i.isDaThanhToan()) dem++; });
    return dem;
}

#endif