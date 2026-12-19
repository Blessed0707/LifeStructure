#include "theme.hpp"
#include <cstdarg>

namespace
{

//Draws formatted text in a given colour. Shared by mutedText and subtleText.
void colouredTextV(const ImVec4& colour, const char* fmt, va_list args)
{
    ImGui::PushStyleColor(ImGuiCol_Text, colour);
    ImGui::TextV(fmt, args);
    ImGui::PopStyleColor();
}

//A text-only button that only shows a surface on hover. Used for both the
//neutral and destructive low-emphasis buttons.
bool quietButton(const char* label, const ImVec4& textColour, const ImVec4& hoverColour)
{
    ImGui::PushStyleColor(ImGuiCol_Text, textColour);
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, hoverColour);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, hoverColour);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8, 5));

    const bool clicked = ImGui::Button(label);

    ImGui::PopStyleVar();
    ImGui::PopStyleColor(4);
    return clicked;
}

} // namespace

namespace theme
{

void apply()
{
    ImGuiStyle& style = ImGui::GetStyle();

    // ---- shape ----
    //Softer corners than ImGui's default, consistent across every widget. The
    //window fills the screen, so it has no corners to round.
    style.WindowRounding = 0.0f;
    style.ChildRounding = 10.0f;
    style.FrameRounding = 8.0f;
    style.PopupRounding = 10.0f;
    style.ScrollbarRounding = 10.0f;
    style.GrabRounding = 8.0f;
    style.TabRounding = 8.0f;

    // ---- borders ----
    //One hairline on raised surfaces reads as depth. A border on every input
    //reads as a form from 1998, so frames have none.
    style.WindowBorderSize = 0.0f;
    style.ChildBorderSize = 1.0f;
    style.FrameBorderSize = 0.0f;
    style.PopupBorderSize = 1.0f;

    // ---- spacing ----
    //Generous and even. Cramped spacing is most of what makes an interface feel
    //unfinished.
    style.WindowPadding = ImVec2(32, 28);
    style.FramePadding = ImVec2(14, 10);
    style.ItemSpacing = ImVec2(12, 12);
    style.ItemInnerSpacing = ImVec2(10, 8);
    style.CellPadding = ImVec2(12, 10);
    style.IndentSpacing = 22.0f;
    style.ScrollbarSize = 10.0f;
    style.GrabMinSize = 12.0f;

    style.WindowTitleAlign = ImVec2(0.0f, 0.5f);
    style.ButtonTextAlign = ImVec2(0.5f, 0.5f);
    style.SelectableTextAlign = ImVec2(0.0f, 0.5f);

    // clang-format off
    // ---- colours ----
    ImVec4* c = style.Colors;

    c[ImGuiCol_Text]                 = textPrimary;
    c[ImGuiCol_TextDisabled]         = textSubtle;

    c[ImGuiCol_WindowBg]             = bgBase;
    c[ImGuiCol_ChildBg]              = bgCard;
    c[ImGuiCol_PopupBg]              = bgPanel;

    c[ImGuiCol_Border]               = border;
    c[ImGuiCol_BorderShadow]         = ImVec4(0, 0, 0, 0);

    c[ImGuiCol_FrameBg]              = bgInput;
    c[ImGuiCol_FrameBgHovered]       = bgInputHover;
    c[ImGuiCol_FrameBgActive]        = bgInputHover;

    c[ImGuiCol_TitleBg]              = bgPanel;
    c[ImGuiCol_TitleBgActive]        = bgPanel;
    c[ImGuiCol_TitleBgCollapsed]     = bgPanel;
    c[ImGuiCol_MenuBarBg]            = bgPanel;

    //An invisible track, so the scrollbar is only its thumb.
    c[ImGuiCol_ScrollbarBg]          = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_ScrollbarGrab]        = border;
    c[ImGuiCol_ScrollbarGrabHovered] = textSubtle;
    c[ImGuiCol_ScrollbarGrabActive]  = accent;

    c[ImGuiCol_CheckMark]            = ImVec4(1, 1, 1, 1);
    c[ImGuiCol_SliderGrab]           = accent;
    c[ImGuiCol_SliderGrabActive]     = accentActive;

    c[ImGuiCol_Button]               = accent;
    c[ImGuiCol_ButtonHovered]        = accentHover;
    c[ImGuiCol_ButtonActive]         = accentActive;

    //Selectables in the sidebar: a tinted wash rather than a solid block.
    c[ImGuiCol_Header]               = accentGhost;
    c[ImGuiCol_HeaderHovered]        = bgInputHover;
    c[ImGuiCol_HeaderActive]         = accentGhost;

    c[ImGuiCol_Separator]            = border;
    c[ImGuiCol_SeparatorHovered]     = accent;
    c[ImGuiCol_SeparatorActive]      = accentActive;

    c[ImGuiCol_ResizeGrip]           = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_ResizeGripHovered]    = accentGhost;
    c[ImGuiCol_ResizeGripActive]     = accent;

    c[ImGuiCol_Tab]                  = bgPanel;
    c[ImGuiCol_TabHovered]           = accentGhost;
    c[ImGuiCol_TabSelected]          = accent;
    c[ImGuiCol_TabDimmed]            = bgPanel;
    c[ImGuiCol_TabDimmedSelected]    = accentActive;

    c[ImGuiCol_PlotLines]            = accent;
    c[ImGuiCol_PlotLinesHovered]     = accentHover;
    c[ImGuiCol_PlotHistogram]        = accent;
    c[ImGuiCol_PlotHistogramHovered] = accentHover;

    c[ImGuiCol_TableHeaderBg]        = bgPanel;
    c[ImGuiCol_TableBorderStrong]    = border;
    c[ImGuiCol_TableBorderLight]     = border;
    c[ImGuiCol_TableRowBg]           = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_TableRowBgAlt]        = ImVec4(1, 1, 1, 0.015f);

    c[ImGuiCol_TextSelectedBg]       = accentGhost;
    c[ImGuiCol_NavHighlight]         = accent;
    c[ImGuiCol_DragDropTarget]       = accent;
    c[ImGuiCol_ModalWindowDimBg]     = ImVec4(0.0f, 0.0f, 0.0f, 0.60f);
    // clang-format on
}

void mutedText(const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    colouredTextV(textMuted, fmt, args);
    va_end(args);
}

void subtleText(const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    colouredTextV(textSubtle, fmt, args);
    va_end(args);
}

bool cardBegin(const char* id, float height)
{
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18, 16));

    //AutoResizeY only takes effect when the height is left at zero.
    ImGuiChildFlags flags = ImGuiChildFlags_Border;
    if (height == 0.0f)
    {
        flags |= ImGuiChildFlags_AutoResizeY;
    }

    const bool visible = ImGui::BeginChild(id, ImVec2(0, height), flags);
    ImGui::PopStyleVar();
    return visible;
}

void cardEnd()
{
    ImGui::EndChild();
}

void rightAlign(float itemWidth)
{
    const float available = ImGui::GetContentRegionAvail().x;
    if (available > itemWidth)
    {
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + available - itemWidth);
    }
}

void verticalSpace(float height)
{
    ImGui::Dummy(ImVec2(0.0f, height));
}

void sectionBreak()
{
    verticalSpace(6.0f);
    ImGui::Separator();
    verticalSpace(6.0f);
}

void badge(const char* text, const ImVec4& colour)
{
    const ImVec2 textSize = ImGui::CalcTextSize(text);
    const ImVec2 padding(10.0f, 4.0f);
    const ImVec2 size(textSize.x + padding.x * 2.0f, textSize.y + padding.y * 2.0f);
    const ImVec2 origin = ImGui::GetCursorScreenPos();

    //A tinted wash of the same hue behind the text, rather than a solid fill,
    //so a row of badges does not shout.
    ImVec4 wash = colour;
    wash.w = 0.16f;

    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(origin, ImVec2(origin.x + size.x, origin.y + size.y),
                        ImGui::GetColorU32(wash), size.y * 0.5f);
    draw->AddText(ImVec2(origin.x + padding.x, origin.y + padding.y), ImGui::GetColorU32(colour),
                  text);

    //Reserve the space so the items after it lay out around the pill.
    ImGui::Dummy(size);
}

bool ghostButton(const char* label)
{
    return quietButton(label, textMuted, bgInputHover);
}

bool dangerButton(const char* label)
{
    ImVec4 wash = danger;
    wash.w = 0.18f;
    return quietButton(label, danger, wash);
}

void statTile(const std::string& value, const char* caption, const ImVec4& colour, float width,
              ImFont* valueFont)
{
    const float startX = ImGui::GetCursorPosX();

    //Gutter between tiles, taken out of the column so the caller can divide the
    //row evenly and still get gaps.
    const float gutter = 14.0f;
    const ImVec2 padding(18.0f, 14.0f);
    const float lineGap = 2.0f;

    //Measure under the font the figure will actually be drawn in, otherwise a
    //tall number overflows a box sized for body text.
    if (valueFont != nullptr)
    {
        ImGui::PushFont(valueFont);
    }
    const ImVec2 valueSize = ImGui::CalcTextSize(value.c_str());
    if (valueFont != nullptr)
    {
        ImGui::PopFont();
    }

    const ImVec2 captionSize = ImGui::CalcTextSize(caption);
    const ImVec2 size(width - gutter, padding.y * 2.0f + valueSize.y + lineGap + captionSize.y);

    const ImVec2 origin = ImGui::GetCursorScreenPos();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const ImVec2 corner(origin.x + size.x, origin.y + size.y);

    draw->AddRectFilled(origin, corner, ImGui::GetColorU32(bgCard), 10.0f);
    draw->AddRect(origin, corner, ImGui::GetColorU32(border), 10.0f);

    //Draw the contents inside the box, then put the cursor back and reserve the
    //whole box, so layout sees one item the size of the tile.
    ImGui::SetCursorScreenPos(ImVec2(origin.x + padding.x, origin.y + padding.y));
    ImGui::BeginGroup();

    //The number carries the colour and the weight; the caption stays quiet
    //underneath it, so a row of these reads as figures rather than sentences.
    if (valueFont != nullptr)
    {
        ImGui::PushFont(valueFont);
    }
    ImGui::PushStyleColor(ImGuiCol_Text, colour);
    ImGui::TextUnformatted(value.c_str());
    ImGui::PopStyleColor();
    if (valueFont != nullptr)
    {
        ImGui::PopFont();
    }

    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, lineGap));
    subtleText("%s", caption);
    ImGui::PopStyleVar();

    ImGui::EndGroup();

    ImGui::SetCursorScreenPos(origin);
    ImGui::Dummy(size);

    //Park the cursor at the start of the next column, so a row of tiles lines
    //up on a grid rather than on however many digits each one happened to have.
    ImGui::SameLine(0.0f, 0.0f);
    ImGui::SetCursorPosX(startX + width);
}

void progress(float fraction, const std::string& overlay, float width)
{
    ImGui::PushStyleColor(ImGuiCol_PlotHistogram, accent);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, bgInput);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 6.0f);

    //A slim bar with the label beside it, rather than text crammed inside.
    ImGui::ProgressBar(fraction, ImVec2(width, 10.0f), "");

    ImGui::PopStyleVar();
    ImGui::PopStyleColor(2);

    if (!overlay.empty())
    {
        ImGui::SameLine();
        mutedText("%s", overlay.c_str());
    }
}

} // namespace theme
