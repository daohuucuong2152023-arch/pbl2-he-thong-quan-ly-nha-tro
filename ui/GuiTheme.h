#ifndef GUITHEME_H
#define GUITHEME_H

#include <string>
#include <cstdio>
#include <cmath>
#include <cctype>
#include "imgui/imgui.h"
#include "InputHelper.h"

using namespace std;

namespace gui {

// Bo font dung chung 
struct FontSet {
    ImFont* body  = nullptr;   // 17.5px - chuoi binh thuong
    ImFont* title = nullptr;   // 22px   - tieu de trang / modal
    ImFont* big   = nullptr;   // 30px   - so lieu KPI
    ImFont* tiny  = nullptr;   // 14px   - chu thich nho
};
inline FontSet& fonts() { static FontSet f; return f; }

// Toast thong bao goc phai tren

struct ToastState {
    enum Kind { K_SUCCESS, K_ERROR, K_INFO };
    string message;
    Kind kind = K_SUCCESS;
    bool isError = false;
    float timer = 0.0f;
    float life = 1.0f;

    void showSuccess(const string& msg) { message = msg; kind = K_SUCCESS; isError = false; timer = 4.0f; life = 4.0f; }
    void showError(const string& msg)   { message = msg; kind = K_ERROR;   isError = true;  timer = 5.0f; life = 5.0f; }
    void showInfo(const string& msg)    { message = msg; kind = K_INFO;    isError = false; timer = 3.5f; life = 3.5f; }
};

// Bang mau: nen sang diu + sidebar xanh than + accent xanh duong
namespace colors {
    inline ImVec4 bgMain()       { return ImVec4(0.953f, 0.965f, 0.980f, 1.0f); } // #F3F6FA
    inline ImVec4 bgCard()       { return ImVec4(1.000f, 1.000f, 1.000f, 1.0f); } // #FFFFFF
    inline ImVec4 bgSidebar()    { return ImVec4(0.118f, 0.161f, 0.231f, 1.0f); } // #1E293B
    inline ImVec4 bgSidebarSub() { return ImVec4(0.165f, 0.220f, 0.310f, 1.0f); } // #2A384F
    inline ImVec4 primary()      { return ImVec4(0.145f, 0.388f, 0.922f, 1.0f); } // #2563EB
    inline ImVec4 primaryHover() { return ImVec4(0.114f, 0.306f, 0.847f, 1.0f); } // #1D4ED8
    inline ImVec4 primarySoft()  { return ImVec4(0.898f, 0.937f, 0.996f, 1.0f); } // #E5EFFE
    inline ImVec4 success()      { return ImVec4(0.086f, 0.639f, 0.290f, 1.0f); } // #16A34A
    inline ImVec4 successSoft()  { return ImVec4(0.863f, 0.988f, 0.906f, 1.0f); } // #DCFCE7
    inline ImVec4 warning()      { return ImVec4(0.851f, 0.467f, 0.024f, 1.0f); } // #D97706
    inline ImVec4 warningSoft()  { return ImVec4(0.996f, 0.953f, 0.780f, 1.0f); } // #FEF3C7
    inline ImVec4 danger()       { return ImVec4(0.863f, 0.149f, 0.149f, 1.0f); } // #DC2626
    inline ImVec4 dangerSoft()   { return ImVec4(0.996f, 0.886f, 0.886f, 1.0f); } // #FEE2E2
    inline ImVec4 info()         { return ImVec4(0.055f, 0.647f, 0.914f, 1.0f); } // #0EA5E9
    inline ImVec4 textMain()     { return ImVec4(0.059f, 0.090f, 0.165f, 1.0f); } // #0F172A
    inline ImVec4 textMuted()    { return ImVec4(0.392f, 0.455f, 0.545f, 1.0f); } // #64748B
    inline ImVec4 textFaint()    { return ImVec4(0.580f, 0.639f, 0.722f, 1.0f); } // #94A3B8
    inline ImVec4 border()       { return ImVec4(0.855f, 0.886f, 0.925f, 1.0f); } // #DAE2EC
    inline ImVec4 borderSoft()   { return ImVec4(0.914f, 0.937f, 0.961f, 1.0f); } // #E9EFF5
    inline ImVec4 sidebarText()  { return ImVec4(0.855f, 0.894f, 0.945f, 1.0f); }
    inline ImVec4 sidebarMuted() { return ImVec4(0.580f, 0.667f, 0.780f, 1.0f); }
    inline ImVec4 white()        { return ImVec4(1.000f, 1.000f, 1.000f, 1.0f); }
}

inline void applyModernTheme() {
    ImGui::StyleColorsLight();
    ImGuiStyle& s = ImGui::GetStyle();

    s.WindowRounding    = 8.0f;
    s.ChildRounding     = 10.0f;
    s.FrameRounding     = 7.0f;
    s.PopupRounding     = 10.0f;
    s.ScrollbarRounding = 9.0f;
    s.GrabRounding      = 7.0f;
    s.TabRounding       = 7.0f;

    s.WindowPadding     = ImVec2(16, 16);
    s.FramePadding      = ImVec2(11, 8);
    s.CellPadding       = ImVec2(11, 9);
    s.ItemSpacing       = ImVec2(10, 9);
    s.ItemInnerSpacing  = ImVec2(7, 6);
    s.ScrollbarSize     = 12.0f;
    s.WindowBorderSize  = 0.0f;
    s.ChildBorderSize   = 1.0f;
    s.FrameBorderSize   = 1.0f;
    s.PopupBorderSize   = 1.0f;
    s.WindowTitleAlign  = ImVec2(0.0f, 0.5f);
    s.WindowMenuButtonPosition = ImGuiDir_None;

    ImVec4* c = s.Colors;
    c[ImGuiCol_WindowBg]             = colors::bgMain();
    c[ImGuiCol_ChildBg]              = colors::bgCard();
    c[ImGuiCol_PopupBg]              = colors::bgCard();
    c[ImGuiCol_Border]               = colors::border();
    c[ImGuiCol_BorderShadow]         = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_Text]                 = colors::textMain();
    c[ImGuiCol_TextDisabled]         = colors::textFaint();

    c[ImGuiCol_FrameBg]              = ImVec4(0.976f, 0.984f, 0.992f, 1.0f);
    c[ImGuiCol_FrameBgHovered]       = ImVec4(0.937f, 0.957f, 0.988f, 1.0f);
    c[ImGuiCol_FrameBgActive]        = colors::primarySoft();

    c[ImGuiCol_Button]               = colors::primary();
    c[ImGuiCol_ButtonHovered]        = colors::primaryHover();
    c[ImGuiCol_ButtonActive]         = ImVec4(0.094f, 0.251f, 0.722f, 1.0f);

    c[ImGuiCol_Header]               = colors::primarySoft();
    c[ImGuiCol_HeaderHovered]        = ImVec4(0.835f, 0.902f, 0.996f, 1.0f);
    c[ImGuiCol_HeaderActive]         = ImVec4(0.749f, 0.859f, 0.996f, 1.0f);

    c[ImGuiCol_TableHeaderBg]        = ImVec4(0.957f, 0.969f, 0.984f, 1.0f);
    c[ImGuiCol_TableBorderStrong]    = colors::border();
    c[ImGuiCol_TableBorderLight]     = colors::borderSoft();
    c[ImGuiCol_TableRowBg]           = colors::bgCard();
    c[ImGuiCol_TableRowBgAlt]        = ImVec4(0.984f, 0.988f, 0.996f, 1.0f);

    c[ImGuiCol_TitleBg]              = colors::bgSidebar();
    c[ImGuiCol_TitleBgActive]        = colors::bgSidebar();
    c[ImGuiCol_TitleBgCollapsed]     = colors::bgSidebar();
    c[ImGuiCol_MenuBarBg]            = colors::bgCard();
    c[ImGuiCol_CheckMark]            = colors::primary();
    c[ImGuiCol_SliderGrab]           = colors::primary();
    c[ImGuiCol_SliderGrabActive]     = colors::primaryHover();
    c[ImGuiCol_PlotHistogram]        = colors::primary();
    c[ImGuiCol_Separator]            = colors::borderSoft();
    c[ImGuiCol_ScrollbarBg]          = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_ScrollbarGrab]        = ImVec4(0.804f, 0.843f, 0.894f, 1.0f);
    c[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.706f, 0.757f, 0.827f, 1.0f);
    c[ImGuiCol_ScrollbarGrabActive]  = ImVec4(0.620f, 0.678f, 0.761f, 1.0f);
    c[ImGuiCol_NavHighlight]         = colors::primary();
    c[ImGuiCol_TextSelectedBg]       = ImVec4(0.145f, 0.388f, 0.922f, 0.25f);
    c[ImGuiCol_ModalWindowDimBg]     = ImVec4(0.059f, 0.090f, 0.165f, 0.45f);
}

// Dinh dang so / chuoi
inline string formatMoney(double val) {
    long long n = (long long)llround(val);
    bool neg = n < 0;
    if (neg) n = -n;
    string raw = to_string(n);
    string out;
    int cnt = 0;
    for (int i = (int)raw.size() - 1; i >= 0; i--) {
        if (cnt > 0 && cnt % 3 == 0) out.push_back('.');
        out.push_back(raw[i]);
        cnt++;
    }
    if (neg) out.push_back('-');
    for (size_t l = 0, r = out.size() ? out.size() - 1 : 0; l < r; l++, r--) {
        char t = out[l]; out[l] = out[r]; out[r] = t;
    }
    return out + " đ";
}

inline string formatMoneyPlain(double val) {
    long long n = (long long)llround(val);
    bool neg = n < 0;
    if (neg) n = -n;
    string raw = to_string(n);
    string out;
    int cnt = 0;
    for (int i = (int)raw.size() - 1; i >= 0; i--) {
        if (cnt > 0 && cnt % 3 == 0) out.push_back('.');
        out.push_back(raw[i]);
        cnt++;
    }
    if (neg) out.push_back('-');
    for (size_t l = 0, r = out.size() ? out.size() - 1 : 0; l < r; l++, r--) {
        char t = out[l]; out[l] = out[r]; out[r] = t;
    }
    return out;
}

inline string formatDouble2(double val) {
    char buf[64];
    snprintf(buf, sizeof(buf), "%.2f", val);
    return string(buf);
}

inline bool containsIgnoreCase(const string& hay, const string& needle) {
    if (needle.empty()) return true;
    string a = ui::toUpper(hay);
    string b = ui::toUpper(needle);
    return a.find(b) != string::npos;
}

inline bool hasPipe(const string& s) {
    return s.find('|') != string::npos;
}

// Nhan hien thi tieng Viet cho cac trang thai luu trong file (dang ASCII)

inline const char* statusLabel(const string& st) {
    if (st == "Trong")           return "Trống";
    if (st == "Dang thue")       return "Đang thuê";
    if (st == "Dang sua chua")   return "Đang sửa chữa";
    if (st == "Dang o")          return "Đang ở";
    if (st == "Da tra phong")    return "Đã trả phòng";
    if (st == "Con hieu luc")    return "Còn hiệu lực";
    if (st == "Da ket thuc")     return "Đã kết thúc";
    if (st == "Da thanh toan")   return "Đã thanh toán";
    if (st == "Chua thanh toan") return "Chưa thanh toán";
    return nullptr;
}

inline void statusPalette(const string& st, ImVec4& fg, ImVec4& bg, const char*& label) {
    if (st == "Trong") {
        fg = colors::success(); bg = colors::successSoft(); label = "Trống";
    } else if (st == "Dang thue") {
        fg = colors::primary(); bg = colors::primarySoft(); label = "Đang thuê";
    } else if (st == "Dang sua chua") {
        fg = colors::warning(); bg = colors::warningSoft(); label = "Đang sửa chữa";
    } else if (st == "Dang o") {
        fg = colors::success(); bg = colors::successSoft(); label = "Đang ở";
    } else if (st == "Da tra phong") {
        fg = colors::textMuted(); bg = ImVec4(0.929f, 0.941f, 0.961f, 1.0f); label = "Đã trả phòng";
    } else if (st == "Con hieu luc") {
        fg = colors::success(); bg = colors::successSoft(); label = "Còn hiệu lực";
    } else if (st == "Da ket thuc") {
        fg = colors::textMuted(); bg = ImVec4(0.929f, 0.941f, 0.961f, 1.0f); label = "Đã kết thúc";
    } else if (st == "Da thanh toan") {
        fg = colors::success(); bg = colors::successSoft(); label = "Đã thanh toán";
    } else if (st == "Chua thanh toan") {
        fg = colors::danger(); bg = colors::dangerSoft(); label = "Chưa thanh toán";
    } else {
        fg = colors::textMain(); bg = ImVec4(0.93f, 0.94f, 0.96f, 1.0f); label = st.c_str();
    }
}

// Nhan hien thi dang vien thuoc (pill)
inline void drawStatusBadge(const string& status) {
    ImVec4 fg, bg;
    const char* label = status.c_str();
    statusPalette(status, fg, bg, label);

    ImGui::PushStyleColor(ImGuiCol_Button, bg);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, bg);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, bg);
    ImGui::PushStyleColor(ImGuiCol_Text, fg);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10, 3));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 99.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
    ImGui::PushID(label);
    ImGui::SmallButton(label);
    ImGui::PopID();
    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(4);
}


// Nut bam

inline bool drawSecondaryButton(const char* label, const ImVec2& size = ImVec2(0, 0)) {
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.941f, 0.957f, 0.976f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.878f, 0.906f, 0.949f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.804f, 0.847f, 0.906f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_Text, colors::textMain());
    ImGui::PushStyleColor(ImGuiCol_Border, colors::border());
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
    bool clicked = ImGui::Button(label, size);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(5);
    return clicked;
}

inline bool drawSuccessButton(const char* label, const ImVec2& size = ImVec2(0, 0)) {
    ImGui::PushStyleColor(ImGuiCol_Button, colors::success());
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.071f, 0.533f, 0.243f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.055f, 0.443f, 0.200f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_Text, colors::white());
    bool clicked = ImGui::Button(label, size);
    ImGui::PopStyleColor(4);
    return clicked;
}

inline bool drawWarningButton(const char* label, const ImVec2& size = ImVec2(0, 0)) {
    ImGui::PushStyleColor(ImGuiCol_Button, colors::warning());
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.733f, 0.396f, 0.020f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.620f, 0.325f, 0.016f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_Text, colors::white());
    bool clicked = ImGui::Button(label, size);
    ImGui::PopStyleColor(4);
    return clicked;
}

inline bool drawDangerButton(const char* label, const ImVec2& size = ImVec2(0, 0)) {
    ImGui::PushStyleColor(ImGuiCol_Button, colors::danger());
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.737f, 0.114f, 0.114f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.600f, 0.086f, 0.086f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_Text, colors::white());
    bool clicked = ImGui::Button(label, size);
    ImGui::PopStyleColor(4);
    return clicked;
}

// Card / tieu de / trang thai rong

inline bool beginCard(const char* id, const ImVec2& size = ImVec2(0, 0), float pad = 16.0f,
                       ImGuiWindowFlags extraFlags = ImGuiWindowFlags_None) {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, colors::bgCard());
    ImGui::PushStyleColor(ImGuiCol_Border, colors::border());
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 10.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(pad, pad));
    return ImGui::BeginChild(id, size, true, extraFlags);
}

inline void endCard() {
    ImGui::EndChild();
    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(2);
}

inline void drawSectionHeading(const char* title, const char* subtitle, ImFont* titleFont = nullptr) {
    ImFont* f = titleFont ? titleFont : fonts().title;
    if (f) ImGui::PushFont(f);
    ImGui::TextColored(colors::textMain(), "%s", title);
    if (f) ImGui::PopFont();
    if (subtitle && subtitle[0] != '\0') {
        ImGui::TextColored(colors::textMuted(), "%s", subtitle);
    }
    ImGui::Spacing();
}

// The KPI: vach mau ben trai + nhan + so lon + chu thich
inline void drawKpiCard(const char* id, const char* label, const char* value, const char* sub,
                        ImVec4 accent, float height = 128.0f) {
    if (beginCard(id, ImVec2(0, height), 16.0f)) {
        ImVec2 p = ImGui::GetWindowPos();
        float h = ImGui::GetWindowHeight();
        ImGui::GetWindowDrawList()->AddRectFilled(
            ImVec2(p.x + 1.0f, p.y + 1.0f), ImVec2(p.x + 5.0f, p.y + h - 1.0f),
            ImGui::GetColorU32(accent), 10.0f, ImDrawFlags_RoundCornersLeft);

        ImGui::Indent(6.0f);
        ImGui::TextColored(colors::textMuted(), "%s", label);
        ImGui::Spacing();
        if (fonts().big) ImGui::PushFont(fonts().big);
        ImGui::TextColored(accent, "%s", value);
        if (fonts().big) ImGui::PopFont();
        ImGui::Spacing();
        if (fonts().tiny) ImGui::PushFont(fonts().tiny);
        ImGui::TextColored(colors::textFaint(), "%s", sub);
        if (fonts().tiny) ImGui::PopFont();
        ImGui::Unindent(6.0f);
    }
    endCard();
}

// Khoi trong khi chua co du lieu
inline void drawEmptyState(const char* msg, const char* hint = nullptr) {
    ImGui::Spacing();
    ImGui::Spacing();
    float w = ImGui::GetContentRegionAvail().x;
    string m = string(msg);
    float tw = ImGui::CalcTextSize(m.c_str()).x;
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (w - tw) * 0.5f);
    ImGui::TextColored(colors::textMuted(), "%s", msg);
    if (hint && hint[0] != '\0') {
        string h = string(hint);
        float hw = ImGui::CalcTextSize(h.c_str()).x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (w - hw) * 0.5f);
        if (fonts().tiny) ImGui::PushFont(fonts().tiny);
        ImGui::TextColored(colors::textFaint(), "%s", hint);
        if (fonts().tiny) ImGui::PopFont();
    }
    ImGui::Spacing();
    ImGui::Spacing();
}

// Thanh dem nhanh (dung cho ti le lap day)
inline void drawMeter(const char* id, float ratio, ImVec4 color, const ImVec2& size = ImVec2(-1, 8)) {
    if (ratio < 0) ratio = 0;
    if (ratio > 1) ratio = 1;
    ImGui::PushStyleColor(ImGuiCol_PlotHistogram, color);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.929f, 0.945f, 0.969f, 1.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 99.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
    ImGui::ProgressBar(ratio, size, "");
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(2);
}

// Combo co mui ten mau trung tinh (tranh bi to mau primary cua nut bam)
inline bool drawCombo(const char* label, int* current, const char* const items[], int count) {
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.941f, 0.957f, 0.976f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.878f, 0.906f, 0.949f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.804f, 0.847f, 0.906f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_Text, colors::textMain());
    bool changed = ImGui::Combo(label, current, items, count);
    ImGui::PopStyleColor(4);
    return changed;
}
inline ImGuiTableFlags tableFlags() {
    return ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
           ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingStretchProp;
}


inline bool inputNumber(const char* id, double* v, const char* fmt = "%.0f") {
    return ImGui::InputScalar(id, ImGuiDataType_Double, v, NULL, NULL, fmt);
}


inline void kvRow(const char* label, const char* value, ImVec4 valueColor,
                  float labelWidth = 150.0f, bool bold = false) {
    ImGui::AlignTextToFramePadding();
    ImGui::TextColored(colors::textMuted(), "%s", label);
    ImGui::SameLine(labelWidth);
    if (bold && fonts().title) ImGui::PushFont(fonts().title);
    ImGui::TextColored(valueColor, "%s", value);
    if (bold && fonts().title) ImGui::PopFont();
}

inline void kvRow(const char* label, const char* value, float labelWidth = 150.0f) {
    kvRow(label, value, colors::textMain(), labelWidth, false);
}


inline bool beginModal(const char* title) {
    bool open = ImGui::BeginPopupModal(title, nullptr,
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysAutoResize);
    if (open) {
        if (fonts().title) ImGui::PushFont(fonts().title);
        ImGui::TextColored(colors::textMain(), "%s", title);
        if (fonts().title) ImGui::PopFont();
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();
    }
    return open;
}

inline void endModal() {
    ImGui::EndPopup();
}


// Toast

inline void drawToastBanner(ToastState& toast, float dt) {
    if (toast.timer <= 0.0f || toast.message.empty()) return;
    toast.timer -= dt;
    if (toast.timer <= 0.0f) return;

    float fade = 1.0f;
    if (toast.timer < 0.5f) fade = toast.timer / 0.5f;

    ImVec4 accent = toast.kind == ToastState::K_ERROR ? colors::danger()
                  : toast.kind == ToastState::K_INFO  ? colors::info()
                                                    : colors::success();
    ImVec4 soft   = toast.kind == ToastState::K_ERROR ? colors::dangerSoft()
                  : toast.kind == ToastState::K_INFO  ? ImVec4(0.878f, 0.949f, 0.996f, 1.0f)
                                                    : colors::successSoft();

    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImVec2 pos(vp->WorkPos.x + vp->WorkSize.x - 22.0f, vp->WorkPos.y + 22.0f);
    ImGui::SetNextWindowPos(pos, ImGuiCond_Always, ImVec2(1.0f, 0.0f));

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 10.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16, 12));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0f);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(soft.x, soft.y, soft.z, 0.98f * fade));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(accent.x, accent.y, accent.z, fade));
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(accent.x, accent.y, accent.z, fade));

    ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
                             ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing |
                             ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoMove;
    if (ImGui::Begin("##ToastBanner", nullptr, flags)) {
        const char* tag = toast.kind == ToastState::K_ERROR ? "Lỗi"
                        : toast.kind == ToastState::K_INFO  ? "Thông báo" : "Thành công";
        ImGui::TextColored(ImVec4(accent.x, accent.y, accent.z, fade), "%s", tag);
        ImGui::SameLine(0, 10);
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(colors::textMain().x, colors::textMain().y,
                                                    colors::textMain().z, fade));
        ImGui::TextUnformatted(toast.message.c_str());
        ImGui::PopStyleColor();
    }
    ImGui::End();
    ImGui::PopStyleColor(3);
    ImGui::PopStyleVar(3);
}

} // namespace gui

#endif
