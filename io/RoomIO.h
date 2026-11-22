#ifndef ROOMIO_H
#define ROOMIO_H

#include <fstream>
#include <sstream>
#include <iomanip>
#include <string>
#include "../models/Room.h"
#include "../data_structures/DoublyLinkedList.h"

using namespace std;


inline void luuRoomFile(const DoublyLinkedList<Room>& ds, const string& tenFile) {
    ofstream fout(tenFile);
    fout << fixed << setprecision(2); 
    if (!fout.is_open()) {
        cout << "Loi: khong mo duoc file " << tenFile << " de ghi!" << endl;
        return;
    }
    
    ds.traverseForward([&fout](const Room& r) {
        fout << r.getMaPhong() << "|"
             << r.getDienTich() << "|"
             << r.getGiaCoBan() << "|"
             << r.getTrangThai() << "\n";
    });
    fout.close();
}

inline DoublyLinkedList<Room> docRoomFile(const string& tenFile) {
    DoublyLinkedList<Room> ds;
    ifstream fin(tenFile);
    if (!fin.is_open()) {
        return ds;
    }

    string dong;
    while (getline(fin, dong)) {
        if (dong.empty()) continue;
        stringstream ss(dong);
        string maPhong, dienTichStr, giaCoBanStr, trangThai;

        getline(ss, maPhong, '|');
        getline(ss, dienTichStr, '|');
        getline(ss, giaCoBanStr, '|');
        getline(ss, trangThai, '|');

        Room r(maPhong, stod(dienTichStr), stod(giaCoBanStr), trangThai);
        ds.insertBack(r);
    }
    fin.close();
    return ds;
}

#endif