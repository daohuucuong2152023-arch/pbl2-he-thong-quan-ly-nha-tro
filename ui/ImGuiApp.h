#ifndef IMGUIAPP_H
#define IMGUIAPP_H

#include <string>
#include <vector>
#include "../models/Room.h"
#include "../models/Tenant.h"
#include "../models/Contract.h"
#include "../models/Invoice.h"
#include "../models/Service.h"
#include "../services/RoomService.h"
#include "../services/TenantService.h"
#include "../services/ContractService.h"
#include "../services/InvoiceService.h"
#include "../services/CheckinService.h"
#include "../services/DichVuService.h"
#include "../services/UndoService.h"

class ImGuiApp {
private:
    RoomService& roomService;
    TenantService& tenantService;
    ContractService& contractService;
    InvoiceService& invoiceService;
    CheckinService& checkinService;
    DichVuService& dichVuService;
    UndoService& undoService;

    bool running;
    bool canLuu;
    int currentTab;

    // Authentication State
    bool isLoggedIn;
    char loginUser[64];
    char loginPass[64];
    std::string loginError;

    // Toast/Status message
    std::string toastMessage;
    bool toastIsError;
    float toastTimer;
    void showToast(const std::string& msg, bool isError = false);

    // Modal state buffers
    // 1. Them phong
    bool showModalThemPhong;
    char bufMaPhong[32];
    float inputDienTich;
    float inputGiaPhong;

    // 2. Sua phong
    bool showModalSuaPhong;
    char editMaPhong[32];
    float editDienTich;
    float editGiaPhong;
    int editTrangThaiIdx;

    // 3. Chi tiet phong
    bool showModalChiTietPhong;
    char chiTietMaPhong[32];

    // 4. Dang ky Check-in
    bool showModalDangKyCheckin;
    char regHoTen[64];
    char regCccd[32];
    char regSdt[32];

    // 5. Xu ly Check-in
    bool showModalXuLyCheckin;
    char checkinMaPhong[32];
    char checkinNgay[32];
    int checkinThoiHan;
    float checkinCoc;

    // 6. Sua khach
    bool showModalSuaKhach;
    char editMaKhach[32];
    char editTenKhach[64];
    char editCccdKhach[32];
    char editSdtKhach[32];

    // 7. Tra phong
    bool showModalTraPhong;
    char checkoutMaKhach[32];

    // 8. Gia han hop dong
    bool showModalGiaHan;
    char giaHanMaHD[32];
    int giaHanSoThang;

    // 9. Sua tien coc hop dong
    bool showModalSuaCoc;
    char suaCocMaHD[32];
    float suaCocTien;

    // 10. Lap hoa don
    bool showModalLapHoaDon;
    char hdMaPhong[32];
    char hdThangNam[32];
    float hdDienCu, hdDienMoi;
    float hdNuocCu, hdNuocMoi;
    float hdDonGiaDien, hdDonGiaNuoc;
    float hdGiaPhong;

    // 11. Sua chi so hoa don
    bool showModalSuaChiSoHD;
    char suaChiSoMaHD[32];
    float suaChiSoDienCu, suaChiSoDienMoi;
    float suaChiSoNuocCu, suaChiSoNuocMoi;

    // 12. Dich vu
    bool showModalThemDichVu;
    char dvTen[64];
    float dvDonGia;
    bool showModalSuaDichVu;
    char dvSuaMa[32];
    char dvSuaTen[64];
    float dvSuaDonGia;

    // 13. Confirm Delete Dialog
    bool showModalConfirmDelete;
    std::string confirmDeleteType;
    std::string confirmDeleteId;
    std::string confirmDeletePrompt;

    // Search filters
    char filterPhong[64];
    bool filterChiPhongTrong;
    char filterKhach[64];
    bool filterChiKhachDangO;
    char filterHopDong[64];
    bool filterChiHDConHieuLuc;
    char filterHoaDon[64];
    bool filterChiHoaDonChuaThu;
    char filterHoaDonTheoPhong[32];

    // UI Tab Renderers
    void renderLoginScreen();
    void renderHeader();
    void renderDashboardTab();
    void renderRoomsTab();
    void renderTenantsTab();
    void renderContractsTab();
    void renderInvoicesTab();
    void renderServicesTab();

    // Modals Renderers
    void renderModals();

    void setupTheme();

public:
    ImGuiApp(RoomService& rs,
             TenantService& ts,
             ContractService& cs,
             InvoiceService& is,
             CheckinService& cis,
             DichVuService& dvs,
             UndoService& us);

    bool run(); // Tra ve canLuu de main.cpp ghi file
};

#endif
