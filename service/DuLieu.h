#ifndef DULIEU_H
#define DULIEU_H

#include <string>
#include "../data_structures/BST.h"
#include "../data_structures/DoublyLinkedList.h"
#include "../data_structures/Queue.h"
#include "../models/Room.h"
#include "../models/Tenant.h"
#include "../models/Contract.h"
#include "../models/Invoice.h"
#include "../io/RoomIO.h"
#include "../io/TenantIO.h"
#include "../io/ContractIO.h"
#include "../io/InvoiceIO.h"
#include "../io/QueueIO.h"
#include "RoomService.h"
#include "TenantService.h"
#include "ContractService.h"
#include "InvoiceService.h"
#include "ThongKeService.h"

using namespace std;

class DuLieu {
public:
    DoublyLinkedList<Room> dsPhong;
    BST cay;
    DoublyLinkedList<Tenant> dsKhach;
    Queue<Tenant> hangCho;
    DoublyLinkedList<Contract> dsHopDong;
    DoublyLinkedList<Invoice> dsHoaDon;
    
    RoomService phong;
    TenantService khach;
    ContractService hopDong;
    InvoiceService hoaDon;
    ThongKeService thongKe;

    DuLieu();
    DuLieu(const DuLieu&) = delete;
    DuLieu& operator=(const DuLieu&) = delete;

    void docTatCa();
    void luuTatCa();
};

inline DuLieu::DuLieu()
    : phong(dsPhong, cay),
      khach(dsKhach, hangCho),
      hopDong(dsHopDong, phong, khach),
      hoaDon(dsHoaDon, phong),
      thongKe(dsPhong, dsHoaDon) {}

inline void DuLieu::docTatCa() {
    dsPhong = docRoomFile("data/room.txt");
    dsKhach = docTenantFile("data/tenant.txt");
    dsHopDong = docContractFile("data/contract.txt");
    dsHoaDon = docInvoiceFile("data/invoice.txt");
    docQueueFile(hangCho, "data/queue.txt");
    phong.dongBoCay();
}

inline void DuLieu::luuTatCa() {
    luuRoomFile(dsPhong, "data/room.txt");
    luuTenantFile(dsKhach, "data/tenant.txt");
    luuContractFile(dsHopDong, "data/contract.txt");
    luuInvoiceFile(dsHoaDon, "data/invoice.txt");
    luuQueueFile(hangCho, "data/queue.txt");
}

#endif