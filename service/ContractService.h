#ifndef CONTRACTSERVICE_H
#define CONTRACTSERVICE_H

#include <string>
#include "../models/Contract.h"
#include "../data_structures/DoublyLinkedList.h"
#include "RoomService.h"
#include "TenantService.h"

using namespace std;

class ContractService {
private:
    DoublyLinkedList<Contract>& ds;
    RoomService& phongSv;
    TenantService& khachSv;

public:
    ContractService(DoublyLinkedList<Contract>& d, RoomService& p, TenantService& k);

    bool taoHopDong(const string& maHD, const string& maPhong, const string& maNT,
                    const string& ngayBD, int thoiHan, double tienCoc, string& loi);
    bool ketThucHopDong(const string& maHD, string& loi); 

    bool timHopDong(const string& maHD, Contract& kq) const;
    bool timHopDongHienTaiCuaPhong(const string& maPhong, Contract& kq) const;
    int demHopDongConHieuLuc() const;

    template <class Func>
    void duyet(Func f) const { ds.traverseForward(f); }
};

inline ContractService::ContractService(DoublyLinkedList<Contract>& d, RoomService& p, TenantService& k)
    : ds(d), phongSv(p), khachSv(k) {}

inline bool ContractService::timHopDong(const string& maHD, Contract& kq) const {
    return ds.findIf([&maHD](const Contract& c) { return c.getMaHopDong() == maHD; }, kq);
}

inline bool ContractService::timHopDongHienTaiCuaPhong(const string& maPhong, Contract& kq) const {
    return ds.findIf([&maPhong](const Contract& c) {
        return c.getMaPhong() == maPhong && c.isConHieuLuc();
    }, kq);
}

inline bool ContractService::taoHopDong(const string& maHD, const string& maPhong, const string& maNT,
                                        const string& ngayBD, int thoiHan, double tienCoc, string& loi) {
    if (maHD.empty())   { loi = "Ma hop dong khong duoc de trong"; return false; }
    if (thoiHan <= 0)   { loi = "Thoi han phai > 0"; return false; }
    if (tienCoc < 0)    { loi = "Tien coc khong duoc am"; return false; }

    Contract c;
    if (timHopDong(maHD, c)) { loi = "Ma hop dong da ton tai"; return false; }

    Room p;
    if (!phongSv.timPhong(maPhong, p)) { loi = "Khong tim thay phong"; return false; }
    if (!p.isTrong()) { loi = "Phong khong trong (" + p.getTrangThai() + ")"; return false; }

    Tenant t;
    if (!khachSv.tim(maNT, t)) { loi = "Khong tim thay nguoi thue"; return false; }
    if (t.getTrangThai() != "Dang o") { loi = "Nguoi thue da tra phong"; return false; }
    if (!t.getMaPhong().empty()) { loi = "Nguoi thue dang o phong " + t.getMaPhong(); return false; }

    // Moi dieu kien da hop le -> thuc hien 3 thay doi cung luc
    ds.insertBack(Contract(maHD, maPhong, maNT, ngayBD, thoiHan, tienCoc));
    phongSv.doiTrangThai(maPhong, "Dang thue", loi);
    khachSv.ganPhong(maNT, maPhong, tienCoc);
    return true;
}

inline bool ContractService::ketThucHopDong(const string& maHD, string& loi) {
    Contract c;
    if (!timHopDong(maHD, c)) { loi = "Khong tim thay hop dong"; return false; }
    if (!c.isConHieuLuc())    { loi = "Hop dong da ket thuc truoc do"; return false; }

    ds.updateIf([&maHD](const Contract& x) { return x.getMaHopDong() == maHD; },
                [](Contract& x) { x.ketThuc(); });
    phongSv.doiTrangThai(c.getMaPhong(), "Trong", loi);
    khachSv.traPhong(c.getMaNguoiThue());
    return true;
}

inline int ContractService::demHopDongConHieuLuc() const {
    int dem = 0;
    ds.traverseForward([&dem](const Contract& c) { if (c.isConHieuLuc()) dem++; });
    return dem;
}

#endif