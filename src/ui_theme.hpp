// ui_theme.hpp - Claymorphism design system for the SpoofPC window.
// Matte opaque clay: soft outer shadow, inner light, inner shade, round shapes.
#pragma once

#include <Windows.h>
#include <cmath>
#include <cstdint>
#include <algorithm>

#include "imgui.h"

namespace ui {

// ---------------------------------------------------------------- palette
struct Palette {
    ImVec4 bg;          // page base
    ImVec4 bg2;         // page second stop
    ImVec4 text;
    ImVec4 textDim;
    ImVec4 surface;     // neutral clay
    ImVec4 lavender;
    ImVec4 pink;
    ImVec4 blue;
    ImVec4 mint;
    ImVec4 butter;
    ImVec4 peach;
    ImVec4 accent;      // action colour
    ImVec4 accentDeep;
    ImVec4 accentSoft;
    ImVec4 success;
    ImVec4 warning;
    ImVec4 danger;
    ImVec4 shadow;      // soft outer shadow colour
    ImVec4 highlight;   // light colour
};

inline Palette ClayLight() {
    Palette p;
    p.bg          = ImVec4(0.918f, 0.902f, 0.953f, 1.0f); // #EAE6F3
    p.bg2         = ImVec4(0.894f, 0.871f, 0.941f, 1.0f); // #E4DEF0
    p.text        = ImVec4(0.220f, 0.204f, 0.286f, 1.0f); // #383449
    p.textDim     = ImVec4(0.467f, 0.443f, 0.533f, 1.0f); // #777188
    p.surface     = ImVec4(0.949f, 0.929f, 0.984f, 1.0f); // #F2EDFB
    p.lavender    = ImVec4(0.784f, 0.722f, 0.941f, 1.0f); // #C8B8F0
    p.pink        = ImVec4(0.937f, 0.769f, 0.847f, 1.0f); // #EFC4D8
    p.blue        = ImVec4(0.722f, 0.851f, 0.945f, 1.0f); // #B8D9F1
    p.mint        = ImVec4(0.722f, 0.890f, 0.816f, 1.0f); // #B8E3D0
    p.butter      = ImVec4(0.953f, 0.875f, 0.678f, 1.0f); // #F3DFAD
    p.peach       = ImVec4(0.949f, 0.761f, 0.698f, 1.0f); // #F2C2B2
    p.accent      = ImVec4(0.557f, 0.463f, 0.847f, 1.0f); // #8E76D8
    p.accentDeep  = ImVec4(0.478f, 0.384f, 0.788f, 1.0f); // #7A62C9
    p.accentSoft  = ImVec4(0.902f, 0.871f, 0.973f, 1.0f); // #E6DEF8
    p.success     = ImVec4(0.247f, 0.561f, 0.420f, 1.0f);
    p.warning     = ImVec4(0.718f, 0.529f, 0.161f, 1.0f);
    p.danger      = ImVec4(0.722f, 0.314f, 0.369f, 1.0f);
    p.shadow      = ImVec4(0.290f, 0.235f, 0.431f, 1.0f);
    p.highlight   = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
    return p;
}

inline Palette ClayDark() {
    Palette p;
    p.bg          = ImVec4(0.141f, 0.122f, 0.200f, 1.0f);
    p.bg2         = ImVec4(0.169f, 0.149f, 0.235f, 1.0f);
    p.text        = ImVec4(0.949f, 0.933f, 0.984f, 1.0f);
    p.textDim     = ImVec4(0.706f, 0.671f, 0.796f, 1.0f);
    p.surface     = ImVec4(0.196f, 0.173f, 0.275f, 1.0f);
    p.lavender    = ImVec4(0.545f, 0.478f, 0.749f, 1.0f);
    p.pink        = ImVec4(0.639f, 0.482f, 0.553f, 1.0f);
    p.blue        = ImVec4(0.451f, 0.596f, 0.690f, 1.0f);
    p.mint        = ImVec4(0.420f, 0.631f, 0.541f, 1.0f);
    p.butter      = ImVec4(0.690f, 0.604f, 0.416f, 1.0f);
    p.peach       = ImVec4(0.729f, 0.545f, 0.475f, 1.0f);
    p.accent      = ImVec4(0.663f, 0.576f, 0.937f, 1.0f);
    p.accentDeep  = ImVec4(0.576f, 0.478f, 0.878f, 1.0f);
    p.accentSoft  = ImVec4(0.278f, 0.243f, 0.376f, 1.0f);
    p.success     = ImVec4(0.494f, 0.831f, 0.694f, 1.0f);
    p.warning     = ImVec4(0.941f, 0.792f, 0.478f, 1.0f);
    p.danger      = ImVec4(0.949f, 0.588f, 0.635f, 1.0f);
    p.shadow      = ImVec4(0.031f, 0.024f, 0.071f, 1.0f);
    p.highlight   = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
    return p;
}

inline ImVec4 Lerp(ImVec4 a, ImVec4 b, float t) {
    return ImVec4(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t,
                  a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t);
}

inline ImVec4 Mix(ImVec4 a, ImVec4 b, float t) { return Lerp(a, b, t); }

inline Palette Blend(const Palette& a, const Palette& b, float t) {
    Palette p;
    p.bg = Lerp(a.bg, b.bg, t); p.bg2 = Lerp(a.bg2, b.bg2, t);
    p.text = Lerp(a.text, b.text, t); p.textDim = Lerp(a.textDim, b.textDim, t);
    p.surface = Lerp(a.surface, b.surface, t);
    p.lavender = Lerp(a.lavender, b.lavender, t);
    p.pink = Lerp(a.pink, b.pink, t);
    p.blue = Lerp(a.blue, b.blue, t);
    p.mint = Lerp(a.mint, b.mint, t);
    p.butter = Lerp(a.butter, b.butter, t);
    p.peach = Lerp(a.peach, b.peach, t);
    p.accent = Lerp(a.accent, b.accent, t);
    p.accentDeep = Lerp(a.accentDeep, b.accentDeep, t);
    p.accentSoft = Lerp(a.accentSoft, b.accentSoft, t);
    p.success = Lerp(a.success, b.success, t);
    p.warning = Lerp(a.warning, b.warning, t);
    p.danger = Lerp(a.danger, b.danger, t);
    p.shadow = Lerp(a.shadow, b.shadow, t);
    p.highlight = Lerp(a.highlight, b.highlight, t);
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
    if (st != ERROR_SUCCESS) return false;
    return value == 0;
}

inline bool IsDark() {
    if (Mode() == ThemeLight) return false;
    if (Mode() == ThemeDark) return true;
    static bool cached = QuerySystemDark();
    static ULONGLONG stamp = 0;
    const ULONGLONG now = GetTickCount64();
    if (now - stamp > 2000) { cached = QuerySystemDark(); stamp = now; }
    return cached;
}

inline bool AnimationsEnabled() {
    BOOL enabled = TRUE;
    if (!SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &enabled, 0)) return true;
    return enabled != FALSE;
}

inline float Smooth(float t) {
    if (t <= 0.0f) return 0.0f;
    if (t >= 1.0f) return 1.0f;
    return t * t * (3.0f - 2.0f * t);
}

inline float Approach(float value, float target, float speed) {
    if (!AnimationsEnabled()) return target;
    const float dt = ImGui::GetIO().DeltaTime;
    return value + (target - value) * (std::min)(1.0f, dt * speed);
}

inline Palette& Current() {
    static Palette current = IsDark() ? ClayDark() : ClayLight();
    static float blend = 1.0f;
    static bool last_dark = IsDark();
    const bool dark = IsDark();
    if (dark != last_dark) { last_dark = dark; blend = 0.0f; }
    const Palette target = dark ? ClayDark() : ClayLight();
    if (blend < 1.0f) {
        blend += ImGui::GetIO().DeltaTime * 5.0f;
        if (blend > 1.0f) blend = 1.0f;
        current = Blend(dark ? ClayLight() : ClayDark(), target, Smooth(blend));
    } else {
        current = target;
    }
    return current;
}

inline const Palette& Colors() { return Current(); }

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

// ---------------------------------------------------------------- fonts
inline ImFont* FontBody = nullptr;
inline ImFont* FontMedium = nullptr;
inline ImFont* FontTitle = nullptr;
inline ImFont* FontBrand = nullptr;
inline ImFont* FontSmall = nullptr;
inline ImFont* FontHuge = nullptr;

inline void LoadFonts(ImGuiIO& io) {
    ImFontConfig cfg;
    cfg.OversampleH = 2;
    cfg.PixelSnapH = true;
    const char* body = "C:\\Windows\\Fonts\\segoeui.ttf";
    const char* semi = "C:\\Windows\\Fonts\\seguisb.ttf";
    const char* bold = "C:\\Windows\\Fonts\\segoeuib.ttf";
    if (GetFileAttributesA(semi) == INVALID_FILE_ATTRIBUTES) semi = bold;
    if (GetFileAttributesA(bold) == INVALID_FILE_ATTRIBUTES) bold = body;
    FontBody   = io.Fonts->AddFontFromFileTTF(body, 16.5f, &cfg);
    FontMedium = io.Fonts->AddFontFromFileTTF(semi, 17.5f, &cfg);
    FontTitle  = io.Fonts->AddFontFromFileTTF(bold, 31.0f, &cfg);
    FontBrand  = io.Fonts->AddFontFromFileTTF(bold, 22.0f, &cfg);
    FontSmall  = io.Fonts->AddFontFromFileTTF(semi, 13.5f, &cfg);
    FontHuge   = io.Fonts->AddFontFromFileTTF(bold, 40.0f, &cfg);
    if (!FontBody) FontBody = io.Fonts->AddFontDefault();
    if (!FontMedium) FontMedium = FontBody;
    if (!FontTitle) FontTitle = FontBody;
    if (!FontBrand) FontBrand = FontBody;
    if (!FontSmall) FontSmall = FontBody;
    if (!FontHuge) FontHuge = FontTitle;
}

// ---------------------------------------------------------------- geometry tokens
constexpr float kRadiusCard = 30.0f;
constexpr float kRadiusTile = 24.0f;
constexpr float kRadiusPill = 18.0f;
constexpr float kGrid = 8.0f;

inline void ApplyStyle(ImGuiStyle& style) {
    const Palette& p = Colors();
    style.WindowRounding = 0.0f;
    style.ChildRounding = kRadiusCard;
    style.FrameRounding = kRadiusPill;
    style.PopupRounding = 22.0f;
    style.ScrollbarRounding = 12.0f;
    style.GrabRounding = 10.0f;
    style.TabRounding = 16.0f;
    style.ChildBorderSize = 0.0f;
    style.FrameBorderSize = 0.0f;
    style.PopupBorderSize = 0.0f;
    style.WindowPadding = ImVec2(26.0f, 26.0f);
    style.FramePadding = ImVec2(16.0f, 10.0f);
    style.ItemSpacing = ImVec2(16.0f, 14.0f);
    style.ItemInnerSpacing = ImVec2(10.0f, 10.0f);
    style.CellPadding = ImVec2(14.0f, 12.0f);
    style.ScrollbarSize = 12.0f;

    ImVec4* c = style.Colors;
    c[ImGuiCol_WindowBg]            = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_ChildBg]             = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_PopupBg]             = p.surface;
    c[ImGuiCol_Border]              = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_BorderShadow]        = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_Text]                = p.text;
    c[ImGuiCol_TextDisabled]        = p.textDim;
    c[ImGuiCol_FrameBg]             = p.accentSoft;
    c[ImGuiCol_FrameBgHovered]      = p.accentSoft;
    c[ImGuiCol_FrameBgActive]       = p.accentSoft;
    c[ImGuiCol_CheckMark]           = p.accentDeep;
    c[ImGuiCol_Button]              = p.surface;
    c[ImGuiCol_ButtonHovered]       = p.accentSoft;
    c[ImGuiCol_ButtonActive]        = p.accentSoft;
    c[ImGuiCol_Header]              = p.accentSoft;
    c[ImGuiCol_HeaderHovered]       = p.accentSoft;
    c[ImGuiCol_HeaderActive]        = p.accentSoft;
    c[ImGuiCol_Separator]           = ImVec4(p.shadow.x, p.shadow.y, p.shadow.z, 0.16f);
    c[ImGuiCol_ScrollbarBg]         = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_ScrollbarGrab]       = ImVec4(p.shadow.x, p.shadow.y, p.shadow.z, 0.24f);
    c[ImGuiCol_ScrollbarGrabHovered]= ImVec4(p.shadow.x, p.shadow.y, p.shadow.z, 0.38f);
    c[ImGuiCol_ScrollbarGrabActive] = ImVec4(p.shadow.x, p.shadow.y, p.shadow.z, 0.52f);
    c[ImGuiCol_TableHeaderBg]       = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_TableBorderStrong]   = ImVec4(p.shadow.x, p.shadow.y, p.shadow.z, 0.14f);
    c[ImGuiCol_TableBorderLight]    = ImVec4(p.shadow.x, p.shadow.y, p.shadow.z, 0.07f);
    c[ImGuiCol_TableRowBg]          = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_TableRowBgAlt]       = ImVec4(p.shadow.x, p.shadow.y, p.shadow.z, 0.045f);
    c[ImGuiCol_ModalWindowDimBg]    = ImVec4(0.10f, 0.08f, 0.15f, 0.42f);
    c[ImGuiCol_NavHighlight]        = p.accent;
}

// ---------------------------------------------------------------- primitives
inline ImU32 U32(const ImVec4& c) { return ImGui::ColorConvertFloat4ToU32(c); }
inline ImVec4 Fade(ImVec4 c, float a) { c.w = a; return c; }

// Soft outer shadow: several layers down and to the right, like a soft lamp light.
inline void ClayShadow(ImDrawList* dl, ImVec2 a, ImVec2 b, float r, float spread, float alpha) {
    const Palette& p = Colors();
    for (int i = 6; i >= 1; --i) {
        const float grow = spread * (static_cast<float>(i) / 6.0f);
        const float drop = spread * 0.42f * (static_cast<float>(i) / 6.0f);
        dl->AddRectFilled(ImVec2(a.x - grow * 0.35f, a.y - grow * 0.10f + drop),
                          ImVec2(b.x + grow * 0.35f, b.y + grow * 0.55f + drop),
                          U32(Fade(p.shadow, alpha * (0.30f / static_cast<float>(i)))),
                          r + grow * 0.55f);
    }
}

// Matte inset shading: soft light from the top, soft shade at the bottom.
// This is the core of the clay look: no thin borders, only volume.
inline void ClayInset(ImDrawList* dl, ImVec2 a, ImVec2 b, float r,
                      float light, float dark, float depth, float strength) {
    (void)depth;
    const Palette& p = Colors();
    const float h = b.y - a.y;
    if (h < 8.0f) return;
    int bands = static_cast<int>(h / 6.0f);
    if (bands < 8) bands = 8;
    if (bands > 48) bands = 48;
    const float bh = h / static_cast<float>(bands);
    for (int i = 0; i < bands; ++i) {
        const float y0 = a.y + i * bh;
        const float t = (y0 - a.y + bh * 0.5f) / h;   // 0 at the top, 1 at the bottom
        const float tc = (t < 0.0f) ? 0.0f : (t > 1.0f ? 1.0f : t);
        const float top = (1.0f - tc) * (1.0f - tc) * (1.0f - tc);
        const float bot = tc * tc * tc;
        if (top <= 0.002f && bot <= 0.002f) continue;
        dl->PushClipRect(ImVec2(a.x, y0), ImVec2(b.x, y0 + bh + 0.35f), true);
        if (top > 0.002f)
            dl->AddRectFilled(a, b, U32(Fade(p.highlight, light * strength * top)), r);
        if (bot > 0.002f)
            dl->AddRectFilled(a, b, U32(Fade(p.shadow, dark * strength * bot)), r);
        dl->PopClipRect();
    }
}

// Soft edge light: a light arc on the top edge and a shade arc on the bottom edge.
inline void ClayEdge(ImDrawList* dl, ImVec2 a, ImVec2 b, float r, float light, float dark) {
    (void)dark;
    const Palette& p = Colors();
    const float inset = 1.6f;
    const ImVec2 r0(a.x + inset, a.y + inset);
    const ImVec2 r1(b.x - inset, b.y - inset);
    const float rr = (r - inset > 1.0f) ? r - inset : 1.0f;
    const float band = (b.y - a.y) * 0.35f;
    dl->PushClipRect(ImVec2(a.x, a.y), ImVec2(b.x, a.y + band), true);
    dl->AddRect(r0, r1, U32(Fade(p.highlight, light)), rr, 0, 2.4f);
    dl->PopClipRect();
}

// One clay surface: opaque pastel fill, outer shadow, inset light and shade.
inline void ClaySurface(ImDrawList* dl, ImVec2 a, ImVec2 b, float r,
                        ImVec4 tint, float tint_amount, int level, float raised) {
    const Palette& p = Colors();
    ImVec4 fill = (tint_amount > 0.0f) ? Mix(p.surface, tint, tint_amount) : p.surface;
    const float spread = (level <= 1) ? 22.0f : ((level == 2) ? 12.0f : 8.0f);
    const float alpha = (level <= 1) ? 0.55f : ((level == 2) ? 0.44f : 0.26f);
    if (raised > 0.01f) ClayShadow(dl, a, b, r, spread * raised, alpha);
    dl->AddRectFilled(a, b, U32(fill), r);
    const float strength = (level <= 1) ? 1.0f : 0.85f;
    ClayInset(dl, a, b, r, 0.22f, 0.22f, 0.45f, strength);
}

// ---------------------------------------------------------------- motion slots
inline float& Slot(const char* key) {
    static float values[32] = {0};
    static const void* keys[32] = {nullptr};
    const void* k = static_cast<const void*>(key);
    for (int i = 0; i < 32; ++i) if (keys[i] == k) return values[i];
    for (int i = 0; i < 32; ++i) {
        if (keys[i] == nullptr) { keys[i] = k; values[i] = 0.0f; return values[i]; }
    }
    const int idx = static_cast<int>(reinterpret_cast<uintptr_t>(k) % 32u);
    keys[idx] = k;
    values[idx] = 0.0f;
    return values[idx];
}

// ---------------------------------------------------------------- card
struct CardStyle {
    ImVec4 tint = ImVec4(0, 0, 0, 0);
    float tint_amount = 0.0f;
    float rounding = kRadiusCard;
    int level = 1;
};

inline bool BeginClayCard(const char* id, ImVec2 size, const CardStyle& style,
                          ImGuiWindowFlags flags = 0) {
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    if (size.x <= 0.0f) size.x = avail.x;
    if (size.y <= 0.0f) size.y = avail.y;
    if (size.x < 32.0f) size.x = 32.0f;
    if (size.y > avail.y && avail.y > 40.0f) size.y = avail.y;
    if (size.y < 32.0f) size.y = 32.0f;
    ImVec2 a = ImGui::GetCursorScreenPos();

    float& hover = Slot(id);
    const bool hovered = ImGui::IsMouseHoveringRect(a, ImVec2(a.x + size.x, a.y + size.y)) &&
                         ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows);
    hover = Approach(hover, hovered ? 1.0f : 0.0f, 10.0f);
    const float lift = hover * 2.0f;

    ImGui::SetCursorScreenPos(ImVec2(a.x, a.y - lift));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, style.rounding);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    const bool open = ImGui::BeginChild(id, size, false, flags);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 wp = ImGui::GetWindowPos();
    const ImVec2 ws = ImGui::GetWindowSize();
    ClaySurface(dl, wp, ImVec2(wp.x + ws.x, wp.y + ws.y), style.rounding,
                style.tint, style.tint_amount, style.level, 1.0f + hover * 0.30f);
    return open;
}

inline bool BeginClayCard(const char* id, ImVec2 size = ImVec2(0, 0), ImGuiWindowFlags flags = 0) {
    CardStyle style;
    return BeginClayCard(id, size, style, flags);
}

inline void EndClayCard() {
    ImGui::EndChild();
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() - ImGui::GetStyle().ItemSpacing.y);
    ImGui::PopStyleVar(2);
}

// ---------------------------------------------------------------- text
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

// ---------------------------------------------------------------- icons
// Small clay ball with a light spot: used as a soft 3D marker.
inline void ClayBall(ImVec2 center, float radius, ImVec4 colour) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const Palette& p = Colors();
    for (int i = 3; i >= 1; --i) {
        const float r = radius + i * 1.8f;
        dl->AddCircleFilled(ImVec2(center.x + 0.5f, center.y + 2.8f), r,
                            U32(Fade(p.shadow, 0.09f + 0.02f * i)), 28);
    }
    dl->AddCircleFilled(center, radius, U32(colour), 28);
    // inset light from the top, shade at the bottom
    for (int i = 0; i < 6; ++i) {
        const float t = static_cast<float>(i) / 5.0f;
        dl->AddCircleFilled(ImVec2(center.x, center.y + radius * 0.10f),
                            radius * (1.0f - t * 0.94f), U32(Fade(p.highlight, 0.16f * (1.0f - t))), 28);
    }
    dl->AddCircleFilled(ImVec2(center.x - radius * 0.30f, center.y - radius * 0.36f),
                        radius * 0.26f, U32(Fade(p.highlight, 0.72f)), 20);
}

// ---------------------------------------------------------------- buttons
enum class ButtonKind { Action, Quiet, Ghost };

inline bool ClayButton(const char* label, ImVec2 size, ButtonKind kind) {
    const Palette& p = Colors();
    if (size.y <= 0.0f) size.y = 44.0f;
    if (size.x <= 0.0f) size.x = ImGui::CalcTextSize(label).x + 52.0f;

    const ImVec2 a = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton(label, size);
    const bool hovered = ImGui::IsItemHovered();
    const bool held = ImGui::IsItemActive();
    const bool clicked = ImGui::IsItemClicked();

    float& hover = Slot(label);
    float& press = Slot(reinterpret_cast<const char*>(label) + 1);
    hover = Approach(hover, hovered && !held ? 1.0f : 0.0f, 16.0f);
    press = Approach(press, held ? 1.0f : 0.0f, 26.0f);

    const float lift = hover * 2.5f - press * 3.5f;
    const float r = size.y * 0.5f;
    ImVec2 top(a.x, a.y - lift);
    ImVec2 bottom(a.x + size.x, a.y + size.y - lift);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec4 fill = p.surface;
    ImVec4 text_col = p.text;
    float spread = 10.0f;
    float alpha = 0.22f;
    float light = 0.55f;
    float dark = 0.10f;

    if (kind == ButtonKind::Action) {
        fill = Mix(p.accent, p.accentDeep, 0.35f + press * 0.45f);
        text_col = ImVec4(1, 1, 1, 1);
        spread = 14.0f;
        alpha = 0.38f;
        light = 0.34f;
        dark = 0.14f;
    } else if (kind == ButtonKind::Quiet) {
        fill = Mix(p.surface, p.lavender, 0.30f + hover * 0.22f);
        spread = 10.0f;
        alpha = 0.24f;
    } else {
        fill = Mix(p.surface, p.lavender, 0.16f + hover * 0.14f);
        spread = 8.0f;
        alpha = 0.18f;
        light = 0.42f;
    }

    if (press < 0.5f)
        ClayShadow(dl, top, bottom, r, spread * (1.0f - press * 0.4f), alpha * (1.0f - press * 0.35f));
    dl->AddRectFilled(top, bottom, U32(fill), r);
    // Raised: light on top. Pressed: shade on top, light at the bottom.
    if (press < 0.5f)
        ClayInset(dl, top, bottom, r, light, dark, 0.55f, 1.0f - press * 0.4f);
    else
        ClayInset(dl, top, bottom, r, 0.10f, 0.30f, 0.85f, press);

    if (kind == ButtonKind::Action)
        dl->AddRectFilled(top, ImVec2(bottom.x, top.y + size.y * 0.45f),
                          U32(Fade(p.highlight, 0.10f)), r);

    if (FontMedium) ImGui::PushFont(FontMedium);
    const float fs = ImGui::GetFontSize();
    const ImVec2 ts = ImGui::CalcTextSize(label);
    dl->AddText(ImGui::GetFont(), fs,
                ImVec2(top.x + (size.x - ts.x) * 0.5f, top.y + (size.y - fs) * 0.5f + 1.0f),
                U32(text_col), label);
    if (FontMedium) ImGui::PopFont();
    return clicked;
}

inline bool AccentButton(const char* label, ImVec2 size = ImVec2(0, 46)) {
    return ClayButton(label, size, ButtonKind::Action);
}

inline bool QuietButton(const char* label, ImVec2 size = ImVec2(0, 40)) {
    return ClayButton(label, size, ButtonKind::Quiet);
}

inline bool GhostButton(const char* label, ImVec2 size = ImVec2(0, 36)) {
    return ClayButton(label, size, ButtonKind::Ghost);
}

inline void Tip(const char* text) {
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal))
        ImGui::SetTooltip("%s", text);
}

// ---------------------------------------------------------------- forms
// Clay toggle: a pressed groove and a raised knob.
inline bool ClayToggle(const char* label, bool* value, const char* tip = nullptr, float width = 0.0f) {
    (void)width;
    const Palette& p = Colors();
    const float track_w = 54.0f;
    const float track_h = 30.0f;
    const float knob_r = 11.5f;
    const float row_h = 38.0f;
    const float gap = 16.0f;

    ImVec2 row = ImGui::GetCursorScreenPos();
    const float label_w = ImGui::CalcTextSize(label).x;
    const float row_w = label_w + gap + track_w;
    ImGui::InvisibleButton(label, ImVec2(row_w, row_h));
    const bool row_hovered = ImGui::IsItemHovered();
    bool changed = false;
    if (ImGui::IsItemClicked()) { *value = !*value; changed = true; }
    if (tip && ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) ImGui::SetTooltip("%s", tip);

    float& anim = Slot(label);
    anim = Approach(anim, *value ? 1.0f : 0.0f, 22.0f);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float ty = row.y + (row_h - track_h) * 0.5f;
    ImVec2 t0(row.x + label_w + gap, ty);
    ImVec2 t1(t0.x + track_w, ty + track_h);
    const float round = track_h * 0.5f;

    ImVec4 track = Mix(Mix(p.surface, p.shadow, 0.12f), p.accent, 0.20f + anim * 0.80f);
    dl->AddRectFilled(t0, t1, U32(track), round);
    // groove: dark at the top, light at the bottom
    ClayInset(dl, t0, t1, round, 0.12f, 0.22f, 0.9f, 1.0f);

    const float knob_x = t0.x + round + anim * (track_w - track_h);
    const ImVec2 knob(knob_x, t0.y + round);
    ClayShadow(dl, ImVec2(knob.x - knob_r, knob.y - knob_r),
               ImVec2(knob.x + knob_r, knob.y + knob_r), knob_r, 6.0f, 0.28f);
    dl->AddCircleFilled(knob, knob_r, U32(p.surface), 32);
    ClayInset(dl, ImVec2(knob.x - knob_r, knob.y - knob_r),
              ImVec2(knob.x + knob_r, knob.y + knob_r), knob_r, 0.60f, 0.12f, 0.6f, 1.0f);
    dl->AddCircleFilled(ImVec2(knob.x - 3.0f, knob.y - 4.0f), knob_r * 0.30f,
                        U32(Fade(p.highlight, 0.85f)), 20);

    dl->AddText(ImVec2(row.x, row.y + (row_h - ImGui::GetFontSize()) * 0.5f),
                U32(row_hovered ? p.text : Mix(p.text, p.textDim, 0.30f)), label);
    return changed;
}

inline bool ClayCheck(const char* label, bool* value, float width = 0.0f) {
    const Palette& p = Colors();
    const float box = 27.0f;
    const float row_h = 34.0f;
    ImVec2 row = ImGui::GetCursorScreenPos();
    const float row_w = (width > 0.0f) ? width : ImGui::GetContentRegionAvail().x;
    ImGui::InvisibleButton(label, ImVec2(row_w, row_h));
    const bool hovered = ImGui::IsItemHovered();
    bool changed = false;
    if (ImGui::IsItemClicked()) { *value = !*value; changed = true; }

    float& anim = Slot(label);
    anim = Approach(anim, *value ? 1.0f : 0.0f, 20.0f);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 b0(row.x, row.y + (row_h - box) * 0.5f);
    ImVec2 b1(b0.x + box, b0.y + box);
    const float br = box * 0.36f;
    ImVec4 fill = Mix(Mix(p.surface, p.shadow, 0.12f), p.accent, anim);
    if (anim < 0.5f)
        ClayShadow(dl, b0, b1, br, 5.0f, 0.20f * (1.0f - anim));
    dl->AddRectFilled(b0, b1, U32(fill), br);
    // unchecked box reads as a pressed clay well, checked box looks raised
    if (anim < 0.5f)
        ClayInset(dl, b0, b1, br, 0.10f, 0.24f, 0.9f, 1.0f);
    else
        ClayInset(dl, b0, b1, br, 0.28f, 0.10f, 0.6f, anim);

    if (anim > 0.05f) {
        const ImU32 tick = U32(Fade(ImVec4(1, 1, 1, 1), anim));
        dl->AddLine(ImVec2(b0.x + 7.5f, b0.y + 13.5f), ImVec2(b0.x + 12.0f, b0.y + 18.5f), tick, 2.8f);
        dl->AddLine(ImVec2(b0.x + 12.0f, b0.y + 18.5f), ImVec2(b0.x + 20.0f, b0.y + 8.5f), tick, 2.8f);
    }
    dl->AddText(ImVec2(b1.x + 13.0f, row.y + (row_h - ImGui::GetFontSize()) * 0.5f),
                U32(hovered ? p.text : Mix(p.text, p.textDim, 0.22f)), label);
    return changed;
}

// ---------------------------------------------------------------- tag
inline void Tag(const char* text, ImVec4 colour) {
    const Palette& p = Colors();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 pad(13.0f, 6.0f);
    const ImVec2 ts = ImGui::CalcTextSize(text);
    ImVec2 a = ImGui::GetCursorScreenPos();
    ImVec2 b(a.x + ts.x + pad.x * 2, a.y + ts.y + pad.y * 2);
    const float r = (b.y - a.y) * 0.5f;
    ClayShadow(dl, a, b, r, 7.0f, 0.20f);
    dl->AddRectFilled(a, b, U32(Mix(p.surface, colour, 0.80f)), r);
    ClayInset(dl, a, b, r, 0.45f, 0.12f, 0.6f, 1.0f);
    dl->AddText(ImVec2(a.x + pad.x, a.y + pad.y), U32(Mix(p.text, colour, 0.18f)), text);
    ImGui::Dummy(ImVec2(b.x - a.x, b.y - a.y));
}

inline void EmptyState(const char* title, const char* hint) {
    ImGui::Dummy(ImVec2(0, 22));
    const float width = ImGui::GetContentRegionAvail().x;
    if (FontMedium) ImGui::PushFont(FontMedium);
    const float tw = ImGui::CalcTextSize(title).x;
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (width - tw) * 0.5f);
    ImGui::TextUnformatted(title);
    if (FontMedium) ImGui::PopFont();
    ImGui::PushStyleColor(ImGuiCol_Text, Colors().textDim);
    float hw = ImGui::CalcTextSize(hint).x;
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (width - hw) * 0.5f);
    ImGui::TextUnformatted(hint);
    ImGui::PopStyleColor();
    ImGui::Dummy(ImVec2(0, 22));
}

// ---------------------------------------------------------------- navigation
inline bool ClayNavItem(const char* label, bool active, int slot, float width,
                        const ImVec4& tint) {
    const Palette& p = Colors();
    const float height = 46.0f;
    ImVec2 a = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton(label, ImVec2(width, height));
    const bool hovered = ImGui::IsItemHovered();
    const bool clicked = ImGui::IsItemClicked();

    float& hover = Slot(reinterpret_cast<const char*>(label) + 2);
    float& select = Slot(reinterpret_cast<const char*>(label) + 3);
    hover = Approach(hover, hovered ? 1.0f : 0.0f, 16.0f);
    select = Approach(select, active ? 1.0f : 0.0f, 14.0f);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 b(a.x + width, a.y + height);

    if (select > 0.02f) {
        ClayShadow(dl, ImVec2(a.x, a.y + 2.0f), ImVec2(b.x, b.y + 2.0f), 16.0f,
                   10.0f * select, 0.24f * select);
        dl->AddRectFilled(a, b, U32(Mix(p.surface, tint, 0.85f * select)), 16.0f);
        ClayInset(dl, a, b, 16.0f, 0.45f, 0.14f, 0.6f, select);
    } else if (hover > 0.02f) {
        dl->AddRectFilled(a, b, U32(Mix(p.surface, tint, 0.45f * hover)), 16.0f);
    }

    const ImVec2 icon(a.x + 26.0f, a.y + height * 0.5f);
    ClayBall(icon, 9.0f + select * 1.5f, tint);
    if (FontMedium) ImGui::PushFont(FontMedium);
    dl->AddText(ImVec2(icon.x + 20.0f, a.y + (height - ImGui::GetFontSize()) * 0.5f),
                U32(active ? p.text : Mix(p.text, p.textDim, 0.40f - hover * 0.30f)), label);
    if (FontMedium) ImGui::PopFont();
    return clicked;
}

// ---------------------------------------------------------------- page motion
inline float& PagePhase() { static float p = 1.0f; return p; }
inline float& LastTab() { static float t = -1.0f; return t; }

inline void Tick(int active_tab) {
    const float dt = ImGui::GetIO().DeltaTime;
    float& phase = PagePhase();
    if (LastTab() != static_cast<float>(active_tab)) {
        LastTab() = static_cast<float>(active_tab);
        phase = 0.0f;
    }
    if (phase < 1.0f) {
        phase += AnimationsEnabled() ? dt * 5.0f : 1.0f;
        if (phase > 1.0f) phase = 1.0f;
    }
}

inline float PageAlpha() { return 0.35f + 0.65f * Smooth(PagePhase()); }
inline float PageOffsetY() { return (1.0f - Smooth(PagePhase())) * 14.0f; }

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
