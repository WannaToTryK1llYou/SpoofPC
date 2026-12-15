// ui_layout.hpp - one desktop layout system for the SpoofPC window.
// Grid: sidebar 220 px + gap 16 px + main fills the rest. Border-box everywhere.
#pragma once

#include "ui_theme.hpp"

namespace ui {

// ------------------------------------------------------------ layout tokens
constexpr float kShellPad = 18.0f;     // outer margin of the whole shell
constexpr float kSidebarW = 220.0f;    // fixed sidebar width
constexpr float kShellGap = 16.0f;     // gap between sidebar and main
constexpr float kMainPad = 26.0f;      // inner padding of the main panel
constexpr float kSectionGap = 16.0f;   // vertical gap between sections
constexpr float kHeaderH = 92.0f;      // title + subtitle block
constexpr float kTileH = 92.0f;        // statistic tile height
constexpr float kRowH = 46.0f;         // action row height
constexpr float kSurfaceH = 164.0f;    // surface integrity card height
constexpr float kCheckRow = 38.0f;     // one check row (34 + 4 spacing)
constexpr float kToolbarH = 54.0f;     // card header row with a button

struct Layout {
    ImVec2 win;
    ImVec2 side_pos, side_size;
    ImVec2 main_pos, main_size;
    float content_x, content_w;
    float content_top, content_bottom;
    float content_h() const { return content_bottom - content_top; }
};

inline Layout ComputeLayout(ImVec2 win) {
    Layout l;
    l.win = win;
    l.side_pos = ImVec2(kShellPad, kShellPad);
    l.side_size = ImVec2(kSidebarW, win.y - kShellPad * 2.0f);
    l.main_pos = ImVec2(kShellPad + kSidebarW + kShellGap, kShellPad);
    l.main_size = ImVec2(win.x - kShellPad * 2.0f - kSidebarW - kShellGap, win.y - kShellPad * 2.0f);
    l.content_x = kMainPad;
    l.content_w = l.main_size.x - kMainPad * 2.0f;
    l.content_top = kMainPad + kHeaderH + kSectionGap;   // 26 + 92 + 16 = 134
    l.content_bottom = l.main_size.y - kMainPad;
    return l;
}

// ------------------------------------------------------------ shell panels
inline void ShellBackground(ImDrawList* dl, const Palette& p, ImVec2 win) {
    dl->AddRectFilled(ImVec2(0, 0), win, U32(p.bg));
}

inline void DrawSidebarPanel(ImDrawList* dl, const Layout& l, const Palette& p) {
    ClaySurface(dl, l.side_pos,
                ImVec2(l.side_pos.x + l.side_size.x, l.side_pos.y + l.side_size.y),
                kRadiusCard, p.lavender, 0.55f, 1, 1.0f);
}

inline void DrawMainPanel(ImDrawList* dl, const Layout& l, const Palette& p) {
    ClaySurface(dl, l.main_pos,
                ImVec2(l.main_pos.x + l.main_size.x, l.main_pos.y + l.main_size.y),
                kRadiusCard, p.surface, 0.0f, 1, 0.6f);
}

// ------------------------------------------------------------ sidebar parts
// Logo row at the top of the sidebar. Call inside the sidebar child window.
inline void SidebarBrand(const Palette& p) {
    const float x = 20.0f;
    const float y = 26.0f;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 pos = ImGui::GetWindowPos();
    ClayBall(ImVec2(pos.x + x + 16.0f, pos.y + y + 16.0f), 16.0f, p.lavender);
    if (FontBrand) ImGui::PushFont(FontBrand);
    const float th = ImGui::GetFontSize();
    dl->AddText(ImGui::GetFont(), th, ImVec2(pos.x + x + 44.0f, pos.y + y + (32.0f - th) * 0.5f + 1.0f),
                U32(p.text), "SpoofPC");
    if (FontBrand) ImGui::PopFont();
}

// Fixed footer block of the sidebar: label, theme button, admin tag.
// `theme_label` is drawn by QuietButton, the click result is returned.
inline bool SidebarFooter(const Palette& p, const char* theme_label, float side_h,
                          const char* tag_text, ImVec4 tag_colour) {
    const float x = 20.0f;
    const float w = kSidebarW - 40.0f;
    const float theme_y = side_h - 110.0f;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 pos = ImGui::GetWindowPos();
    if (FontSmall) ImGui::PushFont(FontSmall);
    dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(),
                ImVec2(pos.x + x, pos.y + theme_y - 26.0f), U32(p.textDim), "APPEARANCE");
    if (FontSmall) ImGui::PopFont();

    ImGui::SetCursorPos(ImVec2(x, theme_y));
    const bool clicked = QuietButton(theme_label, ImVec2(w, 42.0f));

    ImGui::SetCursorPos(ImVec2(x, theme_y + 56.0f));
    Tag(tag_text, tag_colour);
    return clicked;
}

// ------------------------------------------------------------ page header
// One header block for every page: title, subtitle, status chip on the right.
inline void PageHeader(const Layout& l, const Palette& p, const char* title,
                       const char* subtitle, const char* status, ImVec4 status_colour) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 pos = ImGui::GetWindowPos();
    const float x = l.content_x;
    const float y = kMainPad;

    if (FontTitle) ImGui::PushFont(FontTitle);
    const float th = ImGui::GetFontSize();
    dl->AddText(ImGui::GetFont(), th, ImVec2(pos.x + x, pos.y + y), U32(p.text), title);
    if (FontTitle) ImGui::PopFont();

    // status chip, right aligned on the title line
    if (status && status[0]) {
        const float chip_h = 34.0f;
        const ImVec2 ts = ImGui::CalcTextSize(status);
        const float chip_w = 20.0f + 16.0f + 10.0f + ts.x + 16.0f;
        ImVec2 a(pos.x + l.content_x + l.content_w - chip_w, pos.y + y + (th - chip_h) * 0.5f + 2.0f);
        ImVec2 b(a.x + chip_w, a.y + chip_h);
        ClaySurface(dl, a, b, chip_h * 0.5f, status_colour, 0.80f, 3, 1.0f);
        ClayBall(ImVec2(a.x + 22.0f, a.y + chip_h * 0.5f), 6.0f, status_colour);
        dl->AddText(ImVec2(a.x + 38.0f, a.y + (chip_h - ImGui::GetFontSize()) * 0.5f),
                    U32(p.text), status);
    }

    ImGui::PushStyleColor(ImGuiCol_Text, p.textDim);
    dl->AddText(ImVec2(pos.x + x, pos.y + y + th + 6.0f), U32(p.textDim), subtitle);
    ImGui::PopStyleColor();

    // reserve nothing: content starts at content_top by absolute cursor moves
}

// ------------------------------------------------------------ page blocks
// Statistic tile. x is local to the main panel.
inline void StatTile(const char* id, float x, float y, float w, float h,
                     const char* label, const char* value, ImVec4 tint) {
    CardStyle ts;
    ts.tint = tint;
    ts.tint_amount = 0.92f;
    ts.level = 2;
    ts.rounding = kRadiusTile;
    ImGui::SetCursorPos(ImVec2(x, y));
    ImGui::PushID(id);
    if (BeginClayCard("tile", ImVec2(w, h), ts, ImGuiWindowFlags_NoScrollbar)) {
        const ImVec2 size = ImGui::GetWindowSize();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 pos = ImGui::GetWindowPos();
        if (FontSmall) ImGui::PushFont(FontSmall);
        dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(pos.x + 22.0f, pos.y + 16.0f),
                    U32(Mix(Colors().text, Colors().textDim, 0.35f)), label);
        if (FontSmall) ImGui::PopFont();
        if (FontHuge) ImGui::PushFont(FontHuge);
        const float fh = ImGui::GetFontSize();
        dl->AddText(ImGui::GetFont(), fh, ImVec2(pos.x + 22.0f, pos.y + (h - fh) * 0.5f + 12.0f),
                    U32(Colors().text), value);
        if (FontHuge) ImGui::PopFont();
        (void)size;
    }
    EndClayCard();
    ImGui::PopID();
}

// Card header row: section label on the left and an optional button on the right.
// Returns the local y where the card body starts.
inline bool CardHeader(const char* label, const char* button, float card_w, float card_h,
                        bool disabled = false) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 pos = ImGui::GetWindowPos();
    if (FontSmall) ImGui::PushFont(FontSmall);
    dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(pos.x + kMainPad - 2.0f, pos.y + 22.0f),
                U32(Colors().textDim), label);
    if (FontSmall) ImGui::PopFont();
    float body_y = kToolbarH;
    bool clicked = false;
    if (button && button[0]) {
        ImGui::SetCursorPos(ImVec2(card_w - kMainPad + 2.0f - 118.0f, 14.0f));
        if (disabled) ImGui::BeginDisabled();
        clicked = QuietButton(button, ImVec2(118.0f, 38.0f));
        if (disabled) ImGui::EndDisabled();
        (void)clicked;
        body_y = kToolbarH + 2.0f;
    }
    (void)card_h;
    return clicked;
}

} // namespace ui
