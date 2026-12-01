#ifndef ROOMSERVICE_H
#define ROOMSERVICE_H

#include <string>
#include "../models/Room.h"
#include "../data_structures/DoublyLinkedList.h"
#include "../data_structures/BST.h"

using namespace std;

class ContractService;
class UndoService;

class RoomService {
    friend class ContractService;
    friend class UndoService;
private:
    DoublyLinkedList<Room>& ds;
    BST& cay;
    void dongBoMot(const string& ma);
    static bool trangThaiHopLe(const string& tt);
    bool doiTrangThai(const string& ma, const string& tt, string& loi);

public:
    RoomService(DoublyLinkedList<Room>& d, BST& b);
    void dongBoCay();
    bool themPhong(const Room& r, string& loi);
    bool xoaPhong(const string& ma, string& loi);
    bool timPhong(const string& ma, Room& kq) const;
    bool capNhatGia(const string& ma, double gia, string& loi);
    bool capNhatThongTin(const string& ma, double dienTich, double gia, string& loi);
    bool baoTri(const string& ma, string& loi);
    bool hoanTatSuaChua(const string& ma, string& loi);
    int demPhongTrong() const;
    template <class Func>
    void duyet(Func f) const { ds.traverseForward(f); }
    template <class Func>
    void duyetTheoMa(Func f) const { cay.inorderTraverse(f); }
};

inline RoomService::RoomService(DoublyLinkedList<Room>& d, BST& b) : ds(d), cay(b) {}

inline bool RoomService::trangThaiHopLe(const string& tt) {
    return tt == "Trong" || tt == "Dang thue" || tt == "Dang sua chua";
}

inline void RoomService::dongBoMot(const string& ma) {
    Room r;
    if (ds.findIf([&ma](const Room& x) { return x.getMaPhong() == ma; }, r)) {
        cay.insert(ma, r);
    }
}

inline void RoomService::dongBoCay() {
    BST& c = cay;
    ds.traverseForward([&c](const Room& r) { c.insert(r.getMaPhong(), r); });
}

inline bool RoomService::timPhong(const string& ma, Room& kq) const {
    return cay.search(ma, kq);
}

inline bool RoomService::themPhong(const Room& r, string& loi) {
    if (r.getMaPhong().empty()) { loi = "Ma phong khong duoc de trong"; return false; }
    if (r.getDienTich() <= 0)   { loi = "Dien tich phai > 0"; return false; }
    if (r.getGiaCoBan() <= 0)   { loi = "Gia co ban phai > 0"; return false; }
    if (!trangThaiHopLe(r.getTrangThai())) { loi = "Trang thai khong hop le"; return false; }

    Room tmp;
    if (cay.search(r.getMaPhong(), tmp)) { loi = "Ma phong da ton tai"; return false; }

    ds.insertBack(r);
    cay.insert(r.getMaPhong(), r);
    return true;
}

inline bool RoomService::xoaPhong(const string& ma, string& loi) {
    Room r;
    if (!cay.search(ma, r)) { loi = "Khong tim thay phong"; return false; }
    if (!r.isTrong())       { loi = "Chi xoa duoc phong dang trong"; return false; }

    ds.removeIf([&ma](const Room& x) { return x.getMaPhong() == ma; });
    cay.remove(ma);
    return true;
}

inline bool RoomService::capNhatGia(const string& ma, double gia, string& loi) {
    if (gia <= 0) { loi = "Gia phai > 0"; return false; }
    bool ok = ds.updateIf([&ma](const Room& x) { return x.getMaPhong() == ma; },
                          [gia](Room& x) { x.setGiaCoBan(gia); });
    if (!ok) { loi = "Khong tim thay phong"; return false; }
    dongBoMot(ma);
    return true;
}

inline bool RoomService::capNhatThongTin(const string& ma, double dienTich, double gia, string& loi) {
    if (dienTich <= 0) { loi = "Dien tich phai > 0"; return false; }
    if (gia <= 0) { loi = "Gia phai > 0"; return false; }
    bool ok = ds.updateIf([&ma](const Room& x) { return x.getMaPhong() == ma; },
                          [dienTich, gia](Room& x) { x.setDienTich(dienTich); x.setGiaCoBan(gia); });
    if (!ok) { loi = "Khong tim thay phong"; return false; }
    dongBoMot(ma);
    return true;
}

inline bool RoomService::doiTrangThai(const string& ma, const string& tt, string& loi) {
    if (!trangThaiHopLe(tt)) { loi = "Trang thai khong hop le"; return false; }
    bool ok = ds.updateIf([&ma](const Room& x) { return x.getMaPhong() == ma; },
                          [&tt](Room& x) { x.setTrangThai(tt); });
    if (!ok) { loi = "Khong tim thay phong"; return false; }
    dongBoMot(ma);
    return true;
}

inline bool RoomService::baoTri(const string& ma, string& loi) {
    Room r;
    if (!cay.search(ma, r)) { loi = "Khong tim thay phong"; return false; }
    if (!r.isTrong()) { loi = "Chi dua vao sua chua duoc phong dang trong"; return false; }
    return doiTrangThai(ma, "Dang sua chua", loi);
}

inline bool RoomService::hoanTatSuaChua(const string& ma, string& loi) {
    Room r;
    if (!cay.search(ma, r)) { loi = "Khong tim thay phong"; return false; }
    if (r.getTrangThai() != "Dang sua chua") { loi = "Phong khong o trang thai dang sua chua"; return false; }
    return doiTrangThai(ma, "Trong", loi);
}

inline int RoomService::demPhongTrong() const {
    int dem = 0;
    ds.traverseForward([&dem](const Room& r) { if (r.isTrong()) dem++; });
    return dem;
}

#endif