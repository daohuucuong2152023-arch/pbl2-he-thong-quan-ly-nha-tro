#ifndef TENANTSERVICE_H
#define TENANTSERVICE_H

#include <string>
#include "../models/Tenant.h"
#include "../data_structures/DoublyLinkedList.h"
#include "../data_structures/Queue.h"

using namespace std;


class TenantService {
private:
    DoublyLinkedList<Tenant>& ds;
    Queue<Tenant>& hangCho;

public:
    TenantService(DoublyLinkedList<Tenant>& d, Queue<Tenant>& q);
    bool them(const Tenant& t, string& loi);
    bool xoa(const string& ma, string& loi);
    bool tim(const string& ma, Tenant& kq) const;
    bool ganPhong(const string& ma, const string& maPhong, double coc);
    bool traPhong(const string& ma);
    bool xepHangCho(const Tenant& t, string& loi);
    bool chuyenTuHangCho(Tenant& kq, string& loi); 
    int soNguoiCho() const;
    template <class Func>
    void duyet(Func f) const { ds.traverseForward(f); }
};

inline TenantService::TenantService(DoublyLinkedList<Tenant>& d, Queue<Tenant>& q)
    : ds(d), hangCho(q) {}

inline bool TenantService::tim(const string& ma, Tenant& kq) const {
    return ds.findIf([&ma](const Tenant& t) { return t.getMaNguoiThue() == ma; }, kq);
}

inline bool TenantService::them(const Tenant& t, string& loi) {
    if (t.getMaNguoiThue().empty()) { loi = "Ma nguoi thue khong duoc de trong"; return false; }
    if (t.getHoTen().empty())       { loi = "Ho ten khong duoc de trong"; return false; }
    if (t.getCccd().empty())        { loi = "CCCD khong duoc de trong"; return false; }

    Tenant tmp;
    if (tim(t.getMaNguoiThue(), tmp)) { loi = "Ma nguoi thue da ton tai"; return false; }

    string cc = t.getCccd();
    if (ds.findIf([&cc](const Tenant& x) { return x.getCccd() == cc; }, tmp)) {
        loi = "CCCD da ton tai"; return false;
    }

    ds.insertBack(t);
    return true;
}

inline bool TenantService::xoa(const string& ma, string& loi) {
    Tenant t;
    if (!tim(ma, t)) { loi = "Khong tim thay nguoi thue"; return false; }
    if (t.getTrangThai() == "Dang o" && !t.getMaPhong().empty()) {
        loi = "Nguoi thue dang o phong " + t.getMaPhong() + ", khong the xoa"; return false;
    }
    ds.removeIf([&ma](const Tenant& x) { return x.getMaNguoiThue() == ma; });
    return true;
}

inline bool TenantService::ganPhong(const string& ma, const string& maPhong, double coc) {
    return ds.updateIf([&ma](const Tenant& x) { return x.getMaNguoiThue() == ma; },
                       [&maPhong, coc](Tenant& x) { x.setMaPhong(maPhong); x.setTienCoc(coc); });
}

inline bool TenantService::traPhong(const string& ma) {
    return ds.updateIf([&ma](const Tenant& x) { return x.getMaNguoiThue() == ma; },
                       [](Tenant& x) { x.checkOut(); });
}

inline bool TenantService::xepHangCho(const Tenant& t, string& loi) {
    if (t.getMaNguoiThue().empty() || t.getHoTen().empty()) {
        loi = "Thieu ma hoac ho ten"; return false;
    }
    hangCho.enqueue(t);
    return true;
}

inline bool TenantService::chuyenTuHangCho(Tenant& kq, string& loi) {
    if (hangCho.isEmpty()) { loi = "Hang doi dang trong"; return false; }
    Tenant t;
    hangCho.front(t);
    if (!them(t, loi)) return false; 
    hangCho.dequeue();
    kq = t;
    return true;
}

inline int TenantService::soNguoiCho() const { return hangCho.size(); }

#endif