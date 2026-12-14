// ui_theme.hpp - design tokens, themes and reusable widgets for the SpoofPC window.
// Everything visual lives here so a theme swap does not touch the screens.
#pragma once

#include <Windows.h>
#include <cstdio>
#include <cmath>

#include "imgui.h"

namespace ui {

// ---------------------------------------------------------------- tokens
struct Palette {
    ImVec4 bg;          // page background
    ImVec4 surface;     // card
    ImVec4 surfaceAlt;  // nested block / row
    ImVec4 text;        // primary text
    ImVec4 textDim;     // secondary text
    ImVec4 border;      // hairline
    ImVec4 highlight;   // 1px inner light on top of cards
    ImVec4 accent;      // primary action
    ImVec4 accentHover;
    ImVec4 accentSoft;  // tinted background
    ImVec4 success;
    ImVec4 warning;
    ImVec4 danger;
    ImVec4 shadow;      // shadow colour, alpha set per layer
};

inline Palette Light() {
    Palette p;
    p.bg         = ImVec4(0.961f, 0.961f, 0.969f, 1.0f); // #F5F5F7
    p.surface    = ImVec4(1.000f, 1.000f, 1.000f, 1.0f);
    p.surfaceAlt = ImVec4(0.969f, 0.969f, 0.976f, 1.0f);
    p.text       = ImVec4(0.114f, 0.114f, 0.122f, 1.0f); // #1D1D1F
    p.textDim    = ImVec4(0.431f, 0.443f, 0.470f, 1.0f);
    p.border     = ImVec4(0.0f, 0.0f, 0.0f, 0.08f);
    p.highlight  = ImVec4(1.0f, 1.0f, 1.0f, 0.90f);
    p.accent     = ImVec4(0.000f, 0.443f, 0.890f, 1.0f); // #0071E3
    p.accentHover= ImVec4(0.000f, 0.510f, 0.980f, 1.0f);
    p.accentSoft = ImVec4(0.000f, 0.443f, 0.890f, 0.10f);
    p.success    = ImVec4(0.114f, 0.541f, 0.302f, 1.0f);
    p.warning    = ImVec4(0.647f, 0.451f, 0.043f, 1.0f);
    p.danger     = ImVec4(0.776f, 0.176f, 0.176f, 1.0f);
    p.shadow     = ImVec4(0.055f, 0.086f, 0.157f, 1.0f);
    return p;
}

inline Palette Dark() {
    Palette p;
    p.bg         = ImVec4(0.039f, 0.039f, 0.043f, 1.0f); // #0A0A0B
    p.surface    = ImVec4(0.086f, 0.086f, 0.094f, 1.0f); // graphite
    p.surfaceAlt = ImVec4(0.118f, 0.118f, 0.129f, 1.0f);
    p.text       = ImVec4(0.961f, 0.961f, 0.969f, 1.0f);
    p.textDim    = ImVec4(0.612f, 0.620f, 0.651f, 1.0f);
    p.border     = ImVec4(1.0f, 1.0f, 1.0f, 0.09f);
    p.highlight  = ImVec4(1.0f, 1.0f, 1.0f, 0.08f);
    p.accent     = ImVec4(0.039f, 0.518f, 1.000f, 1.0f); // #0A84FF
    p.accentHover= ImVec4(0.153f, 0.588f, 1.000f, 1.0f);
    p.accentSoft = ImVec4(0.039f, 0.518f, 1.000f, 0.16f);
    p.success    = ImVec4(0.290f, 0.757f, 0.478f, 1.0f);
    p.warning    = ImVec4(0.949f, 0.749f, 0.310f, 1.0f);
    p.danger     = ImVec4(1.000f, 0.365f, 0.349f, 1.0f);
    p.shadow     = ImVec4(0.0f, 0.0f, 0.0f, 1.0f);
    return p;
}

// ---------------------------------------------------------------- state
enum ThemeMode { ThemeSystem = 0, ThemeLight = 1, ThemeDark = 2 };

inline ThemeMode& Mode() {
    static ThemeMode mode = ThemeSystem;
    return mode;
}

inline bool QuerySystemDark() {
    DWORD value = 1, size = sizeof(value);
    LSTATUS st = RegGetValueW(HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
        L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &value, &size);
    if (st != ERROR_SUCCESS) return true;
    return value == 0;
}

inline bool IsDark() {
    if (Mode() == ThemeLight) return false;
    if (Mode() == ThemeDark) return true;
    static bool cached = QuerySystemDark();
    static ULONGLONG stamp = 0;
    ULONGLONG now = GetTickCount64();
    if (now - stamp > 2000) { cached = QuerySystemDark(); stamp = now; }
    return cached;
}

inline const Palette& Colors() {
    static Palette light = Light();
    static Palette dark = Dark();
    return IsDark() ? dark : light;
}

inline void LoadMode() {
    DWORD value = 0, size = sizeof(value);
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\SpoofPC", L"Theme",
                     RRF_RT_REG_DWORD, nullptr, &value, &size) == ERROR_SUCCESS) {
        if (value <= 2) Mode() = static_cast<ThemeMode>(value);
    }
}

inline void SaveMode() {
    DWORD value = static_cast<DWORD>(Mode());
    HKEY key = nullptr;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\SpoofPC", 0, nullptr, 0,
                        KEY_SET_VALUE, nullptr, &key, nullptr) == ERROR_SUCCESS) {
        RegSetValueExW(key, L"Theme", 0, REG_DWORD,
                       reinterpret_cast<const BYTE*>(&value), sizeof(value));
        RegCloseKey(key);
    }
}

inline bool AnimationsEnabled() {
    BOOL enabled = TRUE;
    if (!SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &enabled, 0)) return true;
    return enabled != FALSE;
}

// ---------------------------------------------------------------- fonts
inline ImFont* FontBody = nullptr;
inline ImFont* FontMedium = nullptr;
inline ImFont* FontTitle = nullptr;
inline ImFont* FontBrand = nullptr;
inline ImFont* FontSmall = nullptr;

inline void LoadFonts(ImGuiIO& io) {
    ImFontConfig cfg;
    cfg.OversampleH = 2;
    cfg.PixelSnapH = true;
    const char* body = "C:\\Windows\\Fonts\\segoeui.ttf";
    const char* bold = "C:\\Windows\\Fonts\\segoeuib.ttf";
    if (GetFileAttributesA(bold) == INVALID_FILE_ATTRIBUTES) bold = body;
    FontBody   = io.Fonts->AddFontFromFileTTF(body, 16.0f, &cfg);
    FontMedium = io.Fonts->AddFontFromFileTTF(bold, 16.0f, &cfg);
    FontTitle  = io.Fonts->AddFontFromFileTTF(bold, 30.0f, &cfg);
    FontBrand  = io.Fonts->AddFontFromFileTTF(bold, 21.0f, &cfg);
    FontSmall  = io.Fonts->AddFontFromFileTTF(body, 14.0f, &cfg);
    if (!FontBody) FontBody = io.Fonts->AddFontDefault();
    if (!FontMedium) FontMedium = FontBody;
    if (!FontTitle) FontTitle = FontBody;
    if (!FontBrand) FontBrand = FontMedium;
    if (!FontSmall) FontSmall = FontBody;
}

// ---------------------------------------------------------------- style
inline void ApplyStyle(ImGuiStyle& style) {
    const Palette& p = Colors();
    style.WindowRounding = 0.0f;
    style.ChildRounding = 18.0f;
    style.FrameRounding = 10.0f;
    style.PopupRounding = 14.0f;
    style.ScrollbarRounding = 10.0f;
    style.GrabRounding = 8.0f;
    style.TabRounding = 10.0f;
    style.ChildBorderSize = 1.0f;
    style.FrameBorderSize = 1.0f;
    style.PopupBorderSize = 1.0f;
    style.WindowPadding = ImVec2(24.0f, 24.0f);
    style.FramePadding = ImVec2(14.0f, 9.0f);
    style.ItemSpacing = ImVec2(16.0f, 12.0f);
    style.ItemInnerSpacing = ImVec2(8.0f, 8.0f);
    style.CellPadding = ImVec2(12.0f, 10.0f);
    style.ScrollbarSize = 10.0f;

    ImVec4* c = style.Colors;
    c[ImGuiCol_WindowBg]            = p.bg;
    c[ImGuiCol_ChildBg]             = p.surface;
    c[ImGuiCol_PopupBg]             = p.surface;
    c[ImGuiCol_Border]              = p.border;
    c[ImGuiCol_BorderShadow]        = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_Text]                = p.text;
    c[ImGuiCol_TextDisabled]        = p.textDim;
    c[ImGuiCol_FrameBg]             = p.surfaceAlt;
    c[ImGuiCol_FrameBgHovered]      = p.surfaceAlt;
    c[ImGuiCol_FrameBgActive]       = p.accentSoft;
    c[ImGuiCol_CheckMark]           = p.accent;
    c[ImGuiCol_Button]              = p.surfaceAlt;
    c[ImGuiCol_ButtonHovered]       = ImVec4(p.textDim.x, p.textDim.y, p.textDim.z, 0.20f);
    c[ImGuiCol_ButtonActive]        = p.accentSoft;
    c[ImGuiCol_Header]              = p.accentSoft;
    c[ImGuiCol_HeaderHovered]       = ImVec4(p.textDim.x, p.textDim.y, p.textDim.z, 0.18f);
    c[ImGuiCol_HeaderActive]        = p.accentSoft;
    c[ImGuiCol_Separator]           = p.border;
    c[ImGuiCol_ScrollbarBg]         = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_ScrollbarGrab]       = ImVec4(p.textDim.x, p.textDim.y, p.textDim.z, 0.30f);
    c[ImGuiCol_ScrollbarGrabHovered]= ImVec4(p.textDim.x, p.textDim.y, p.textDim.z, 0.50f);
    c[ImGuiCol_ScrollbarGrabActive] = ImVec4(p.textDim.x, p.textDim.y, p.textDim.z, 0.70f);
    c[ImGuiCol_TableHeaderBg]       = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_TableBorderStrong]   = p.border;
    c[ImGuiCol_TableBorderLight]    = ImVec4(p.border.x, p.border.y, p.border.z, p.border.w * 0.6f);
    c[ImGuiCol_TableRowBg]          = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_TableRowBgAlt]       = ImVec4(p.textDim.x, p.textDim.y, p.textDim.z, 0.05f);
    c[ImGuiCol_ModalWindowDimBg]    = ImVec4(0.02f, 0.02f, 0.03f, 0.55f);
    c[ImGuiCol_NavHighlight]        = p.accent;
}

// ---------------------------------------------------------------- helpers
inline ImU32 U32(const ImVec4& c) { return ImGui::ColorConvertFloat4ToU32(c); }

inline ImVec4 Fade(ImVec4 c, float a) { c.w = a; return c; }

// Soft multi-layer shadow, drawn before the card itself.
inline void Shadow(ImVec2 a, ImVec2 b, float rounding, float strength = 1.0f) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const bool dark = IsDark();
    for (int i = 5; i >= 1; --i) {
        const float grow = i * 3.0f;
        const float alpha = (dark ? 0.055f : 0.030f) * strength * static_cast<float>(6 - i);
        dl->AddRectFilled(ImVec2(a.x - grow, a.y - grow * 0.7f + 6.0f),
                          ImVec2(b.x + grow, b.y + grow + 8.0f),
                          U32(Fade(Colors().shadow, alpha)), rounding + grow);
    }
    dl->AddRectFilled(ImVec2(a.x, a.y + 2.0f), ImVec2(b.x, b.y + 4.0f),
                      U32(Fade(Colors().shadow, dark ? 0.22f : 0.06f)), rounding);
}

// A card: rounded surface, hairline border, inner light on top, soft shadow.
inline bool BeginCard(const char* id, ImVec2 size = ImVec2(0, 0),
                      float rounding = 18.0f, ImGuiWindowFlags flags = 0) {
    const Palette& p = Colors();
    ImVec2 avail = ImGui::GetContentRegionAvail();
    if (size.x <= 0.0f) size.x = avail.x;
    if (size.y <= 0.0f) size.y = avail.y;
    ImVec2 a = ImGui::GetCursorScreenPos();
    ImVec2 b = ImVec2(a.x + size.x, a.y + size.y);
    Shadow(a, b, rounding);

    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, rounding);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(20.0f, 20.0f));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, p.surface);
    ImGui::PushStyleColor(ImGuiCol_Border, p.border);
    bool open = ImGui::BeginChild(id, size, true, flags);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddLine(ImVec2(a.x + rounding, a.y + 1.0f),
                ImVec2(b.x - rounding, a.y + 1.0f), U32(p.highlight), 1.0f);
    return open;
}

inline void EndCard() {
    ImGui::EndChild();
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(2);
}

inline void Heading(const char* title, const char* subtitle = nullptr) {
    if (FontTitle) ImGui::PushFont(FontTitle);
    ImGui::TextUnformatted(title);
    if (FontTitle) ImGui::PopFont();
    if (subtitle) {
        ImGui::PushStyleColor(ImGuiCol_Text, Colors().textDim);
        ImGui::PushTextWrapPos(ImGui::GetContentRegionAvail().x);
        ImGui::TextUnformatted(subtitle);
        ImGui::PopTextWrapPos();
        ImGui::PopStyleColor();
    }
    ImGui::Dummy(ImVec2(0, 4));
}

inline void SectionLabel(const char* text) {
    ImGui::PushStyleColor(ImGuiCol_Text, Colors().textDim);
    if (FontSmall) ImGui::PushFont(FontSmall);
    ImGui::TextUnformatted(text);
    if (FontSmall) ImGui::PopFont();
    ImGui::PopStyleColor();
}

// Primary action button with accent fill.
inline bool AccentButton(const char* label, ImVec2 size = ImVec2(0, 40)) {
    const Palette& p = Colors();
    ImGui::PushStyleColor(ImGuiCol_Button, p.accent);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, p.accentHover);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, p.accent);
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, 1, 1, 1));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 12.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(20.0f, 10.0f));
    if (FontMedium) ImGui::PushFont(FontMedium);
    bool clicked = ImGui::Button(label, size);
    if (FontMedium) ImGui::PopFont();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(5);
    return clicked;
}

inline bool QuietButton(const char* label, ImVec2 size = ImVec2(0, 40)) {
    const Palette& p = Colors();
    ImGui::PushStyleColor(ImGuiCol_Button, p.surfaceAlt);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Fade(p.textDim, 0.22f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, p.accentSoft);
    ImGui::PushStyleColor(ImGuiCol_Text, p.text);
    ImGui::PushStyleColor(ImGuiCol_Border, p.border);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 12.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(18.0f, 10.0f));
    bool clicked = ImGui::Button(label, size);
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(5);
    return clicked;
}

inline bool IconButton(const char* label, const char* tip, ImVec2 size = ImVec2(40, 36)) {
    bool clicked = QuietButton(label, size);
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal) && tip) {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12, 8));
        ImGui::BeginTooltip();
        ImGui::PushTextWrapPos(260.0f);
        ImGui::TextUnformatted(tip);
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
        ImGui::PopStyleVar();
    }
    return clicked;
}

inline void Tip(const char* text) {
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
        ImGui::SetTooltip("%s", text);
    }
}

inline void Tag(const char* text, const ImVec4& color) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 pad(10.0f, 4.0f);
    ImVec2 tsz = ImGui::CalcTextSize(text);
    ImVec2 a = ImGui::GetCursorScreenPos();
    ImVec2 b = ImVec2(a.x + tsz.x + pad.x * 2, a.y + tsz.y + pad.y * 2);
    dl->AddRectFilled(a, b, U32(Fade(color, 0.14f)), 8.0f);
    dl->AddText(ImVec2(a.x + pad.x, a.y + pad.y), U32(color), text);
    ImGui::Dummy(ImVec2(b.x - a.x, b.y - a.y));
}

inline void EmptyState(const char* title, const char* hint) {
    ImGui::Dummy(ImVec2(0, 24));
    float width = ImGui::GetContentRegionAvail().x;
    if (FontMedium) ImGui::PushFont(FontMedium);
    float tw = ImGui::CalcTextSize(title).x;
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (width - tw) * 0.5f);
    ImGui::TextUnformatted(title);
    if (FontMedium) ImGui::PopFont();
    ImGui::PushStyleColor(ImGuiCol_Text, Colors().textDim);
    float hw = ImGui::CalcTextSize(hint).x;
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (width - hw) * 0.5f);
    ImGui::TextUnformatted(hint);
    ImGui::PopStyleColor();
    ImGui::Dummy(ImVec2(0, 24));
}

// Animated navigation pill.
inline bool NavPill(const char* label, bool active, int slot) {
    static float glow[8] = {0};
    const Palette& p = Colors();
    ImGuiIO& io = ImGui::GetIO();
    ImVec2 tsz = ImGui::CalcTextSize(label);
    ImVec2 size(tsz.x + 32.0f, 34.0f);
    ImVec2 a = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton(label, size);
    const bool hovered = ImGui::IsItemHovered();
    bool clicked = ImGui::IsItemClicked();
    const float step = AnimationsEnabled() ? io.DeltaTime * 9.0f : 1.0f;
    glow[slot] += ((active ? 1.0f : (hovered ? 0.45f : 0.0f)) - glow[slot]) * step;
    if (glow[slot] < 0.002f) glow[slot] = 0.0f;

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 b(a.x + size.x, a.y + size.y);
    if (glow[slot] > 0.0f) {
        ImVec4 fill = active ? p.accentSoft : Fade(p.textDim, 0.14f * glow[slot]);
        dl->AddRectFilled(a, b, U32(Fade(fill, fill.w * (active ? 1.0f : glow[slot] / 0.45f))), 10.0f);
    }
    ImVec4 col = active ? p.accent : (hovered ? p.text : p.textDim);
    if (FontMedium) ImGui::PushFont(FontMedium);
    ImVec2 pos(a.x + (size.x - tsz.x) * 0.5f, a.y + (size.y - tsz.y) * 0.5f);
    dl->AddText(pos, U32(col), label);
    if (FontMedium) ImGui::PopFont();
    return clicked;
}

// ---------------------------------------------------------------- onboarding
inline bool& OnboardingOpen() {
    static int seen = -1;
    if (seen < 0) {
        DWORD value = 0, size = sizeof(value);
        if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\SpoofPC", L"OnboardingDone",
                         RRF_RT_REG_DWORD, nullptr, &value, &size) == ERROR_SUCCESS) {
            seen = value ? 1 : 0;
        } else {
            seen = 0;
        }
    }
    static bool open = (seen == 0);
    return open;
}

inline void MarkOnboardingSeen() {
    OnboardingOpen() = false;
    DWORD one = 1;
    HKEY key = nullptr;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\SpoofPC", 0, nullptr, 0,
                        KEY_SET_VALUE, nullptr, &key, nullptr) == ERROR_SUCCESS) {
        RegSetValueExW(key, L"OnboardingDone", 0, REG_DWORD,
                       reinterpret_cast<const BYTE*>(&one), sizeof(one));
        RegCloseKey(key);
    }
}

} // namespace ui
