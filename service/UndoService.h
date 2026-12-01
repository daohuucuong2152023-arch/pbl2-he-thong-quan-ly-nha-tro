#ifndef UNDOSERVICE_H
#define UNDOSERVICE_H

#include <string>
#include "../models/Room.h"
#include "../data_structures/Stack.h"
#include "RoomService.h"

using namespace std;

struct RoomHistory {
    string loai;   // "THEM", "SUA", "XOA"
    Room duLieu;   // Ban sao phong (THEM: phong vua them; SUA/XOA: phong truoc khi thay doi)
};

class UndoService {
private:
    Stack<RoomHistory>& stack;
    RoomService& phongSv;

public:
    UndoService(Stack<RoomHistory>& s, RoomService& p);

    void ghiNhanThem(const Room& r);
    void ghiNhanSua(const Room& rCu);
    void ghiNhanXoa(const Room& rCu);

    bool coTheHoanTac() const;
    int soThaoTac() const;
    bool xemGanNhat(RoomHistory& kq) const;
    bool hoanTac(string& moTa, string& loi);
};

inline UndoService::UndoService(Stack<RoomHistory>& s, RoomService& p)
    : stack(s), phongSv(p) {}

inline void UndoService::ghiNhanThem(const Room& r) {
    stack.push({"THEM", r});
}

inline void UndoService::ghiNhanSua(const Room& rCu) {
    stack.push({"SUA", rCu});
}

inline void UndoService::ghiNhanXoa(const Room& rCu) {
    stack.push({"XOA", rCu});
}

inline bool UndoService::coTheHoanTac() const {
    return !stack.isEmpty();
}

inline int UndoService::soThaoTac() const {
    return stack.size();
}

inline bool UndoService::xemGanNhat(RoomHistory& kq) const {
    return stack.top(kq);
}

inline bool UndoService::hoanTac(string& moTa, string& loi) {
    if (stack.isEmpty()) {
        loi = "Khong co thao tac nao de hoan tac";
        return false;
    }

    RoomHistory h;
    stack.top(h);
    string ma = h.duLieu.getMaPhong();

    if (h.loai == "THEM") {
        if (!phongSv.xoaPhong(ma, loi)) return false;
        stack.pop();
        moTa = "Da hoan tac THEM phong " + ma + " (da xoa phong)";
        return true;
    }

    if (h.loai == "XOA") {
        if (!phongSv.themPhong(h.duLieu, loi)) return false;
        stack.pop();
        moTa = "Da hoan tac XOA phong " + ma + " (da khoi phuc phong)";
        return true;
    }

    if (h.loai == "SUA") {
        Room hienTai;
        if (!phongSv.timPhong(ma, hienTai)) {
            loi = "Phong " + ma + " khong con ton tai de hoan tac";
            return false;
        }
        if (hienTai.getTrangThai() == "Dang thue" && h.duLieu.getTrangThai() != "Dang thue") {
            loi = "Phong " + ma + " dang co nguoi thue, khong the hoan tac trang thai";
            return false;
        }
        if (!phongSv.capNhatThongTin(ma, h.duLieu.getDienTich(), h.duLieu.getGiaCoBan(), loi)) {
            return false;
        }
        if (hienTai.getTrangThai() != h.duLieu.getTrangThai()) {
            if (!phongSv.doiTrangThai(ma, h.duLieu.getTrangThai(), loi)) {
                return false;
            }
        }
        stack.pop();
        moTa = "Da hoan tac SUA phong " + ma + " (da khoi phuc thong tin cu)";
        return true;
    }

    loi = "Loai thao tac khong hop le";
    return false;
}

#endif
