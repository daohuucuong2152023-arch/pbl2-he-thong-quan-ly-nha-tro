#include <iostream>
#include <iomanip>
#include "service/DuLieu.h"
//#include "ui/MainUI.h"

using namespace std;

int main() {
    cout << fixed << setprecision(2);

    DuLieu db;
    db.docTatCa();

    MainMenu menu(db);
    bool dangNhapThanhCong = menu.run();

    if (dangNhapThanhCong) db.luuTatCa();
    return 0;
}