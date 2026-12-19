#include "theme.hpp"
#include <cstdarg>

namespace theme
{

void apply()
{
    ImGuiStyle& style = ImGui::GetStyle();

    // ---- shape ----
    style.WindowRounding    = 0.0f;  //the window fills the screen, so no corners to round
    style.ChildRounding     = 8.0f;
    style.FrameRounding     = 6.0f;
    style.PopupRounding     = 6.0f;
    style.ScrollbarRounding = 8.0f;
    style.GrabRounding      = 6.0f;
    style.TabRounding       = 6.0f;

    // ---- borders ----
    //One hairline border on raised blocks reads as depth; borders on every
    //frame reads as a form from 1998.
    style.WindowBorderSize = 0.0f;
    style.ChildBorderSize  = 1.0f;
    style.FrameBorderSize  = 0.0f;
    style.PopupBorderSize  = 1.0f;

    // ---- spacing ----
    style.WindowPadding    = ImVec2(28, 24);
    style.FramePadding     = ImVec2(14, 9);
    style.ItemSpacing      = ImVec2(12, 10);
    style.ItemInnerSpacing = ImVec2(8, 6);
    style.CellPadding      = ImVec2(10, 8);
    style.IndentSpacing    = 20.0f;
    style.ScrollbarSize    = 12.0f;
    style.GrabMinSize      = 10.0f;

    //Left-align window titles and centre nothing by accident.
    style.WindowTitleAlign = ImVec2(0.0f, 0.5f);
    style.ButtonTextAlign  = ImVec2(0.5f, 0.5f);

    // ---- colours ----
    ImVec4* c = style.Colors;

    c[ImGuiCol_Text]                  = textPrimary;
    c[ImGuiCol_TextDisabled]          = textMuted;

    c[ImGuiCol_WindowBg]              = bgBase;
    c[ImGuiCol_ChildBg]               = bgCard;
    c[ImGuiCol_PopupBg]               = bgPanel;

    c[ImGuiCol_Border]                = border;
    c[ImGuiCol_BorderShadow]          = ImVec4(0, 0, 0, 0);

    c[ImGuiCol_FrameBg]               = bgInput;
    c[ImGuiCol_FrameBgHovered]        = bgInputHover;
    c[ImGuiCol_FrameBgActive]         = bgInputHover;

    c[ImGuiCol_TitleBg]               = bgPanel;
    c[ImGuiCol_TitleBgActive]         = bgPanel;
    c[ImGuiCol_TitleBgCollapsed]      = bgPanel;
    c[ImGuiCol_MenuBarBg]             = bgPanel;

    c[ImGuiCol_ScrollbarBg]           = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_ScrollbarGrab]         = border;
    c[ImGuiCol_ScrollbarGrabHovered]  = textMuted;
    c[ImGuiCol_ScrollbarGrabActive]   = accent;

    c[ImGuiCol_CheckMark]             = accent;
    c[ImGuiCol_SliderGrab]            = accent;
    c[ImGuiCol_SliderGrabActive]      = accentActive;

    c[ImGuiCol_Button]                = accent;
    c[ImGuiCol_ButtonHovered]         = accentHover;
    c[ImGuiCol_ButtonActive]          = accentActive;

    c[ImGuiCol_Header]                = accentMuted;
    c[ImGuiCol_HeaderHovered]         = accentHover;
    c[ImGuiCol_HeaderActive]          = accentActive;

    c[ImGuiCol_Separator]             = border;
    c[ImGuiCol_SeparatorHovered]      = accent;
    c[ImGuiCol_SeparatorActive]       = accentActive;

    c[ImGuiCol_ResizeGrip]            = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_ResizeGripHovered]     = accentMuted;
    c[ImGuiCol_ResizeGripActive]      = accent;

    c[ImGuiCol_Tab]                   = bgPanel;
    c[ImGuiCol_TabHovered]            = accentHover;
    c[ImGuiCol_TabSelected]           = accent;
    c[ImGuiCol_TabDimmed]             = bgPanel;
    c[ImGuiCol_TabDimmedSelected]     = accentActive;

    c[ImGuiCol_PlotLines]             = accent;
    c[ImGuiCol_PlotLinesHovered]      = accentHover;
    c[ImGuiCol_PlotHistogram]         = accent;
    c[ImGuiCol_PlotHistogramHovered]  = accentHover;

    c[ImGuiCol_TableHeaderBg]         = bgPanel;
    c[ImGuiCol_TableBorderStrong]     = border;
    c[ImGuiCol_TableBorderLight]      = border;
    c[ImGuiCol_TableRowBg]            = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_TableRowBgAlt]         = ImVec4(1, 1, 1, 0.02f);

    c[ImGuiCol_TextSelectedBg]        = accentMuted;
    c[ImGuiCol_NavHighlight]             = accent;
    c[ImGuiCol_DragDropTarget]        = warning;
    c[ImGuiCol_ModalWindowDimBg]      = ImVec4(0.0f, 0.0f, 0.0f, 0.55f);
}

void mutedText(const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    ImGui::PushStyleColor(ImGuiCol_Text, textMuted);
    ImGui::TextV(fmt, args);
    ImGui::PopStyleColor();
    va_end(args);
}

void sectionBreak()
{
    verticalSpace(8.0f);
    ImGui::Separator();
    verticalSpace(8.0f);
}

void verticalSpace(float height)
{
    ImGui::Dummy(ImVec2(0.0f, height));
}

} // namespace theme
