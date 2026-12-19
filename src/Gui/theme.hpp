#pragma once
#include "imgui.h"

/*
    The app's visual language, in one place.

    This used to live inline in GuiApp's constructor, mixed in with window
    creation and font loading, and it only covered six of ImGui's sixty-odd
    colours -- so anything the palette missed (headers, scrollbars, tabs,
    checkboxes, title bars) fell back to ImGui's stock dark grey and looked
    borrowed. Pulling it out means the whole palette can be seen at once.
*/
namespace theme
{

// ---- palette ----
// A single accent plus a neutral ramp. Every colour below is built from these,
// so changing the accent re-themes the whole app.

// clang-format off
inline constexpr ImVec4 accent       = ImVec4(0.29f, 0.56f, 0.93f, 1.00f);
inline constexpr ImVec4 accentHover  = ImVec4(0.38f, 0.64f, 0.97f, 1.00f);
inline constexpr ImVec4 accentActive = ImVec4(0.22f, 0.45f, 0.80f, 1.00f);
inline constexpr ImVec4 accentMuted  = ImVec4(0.29f, 0.56f, 0.93f, 0.25f);

inline constexpr ImVec4 bgBase       = ImVec4(0.071f, 0.078f, 0.094f, 1.00f);  // window
inline constexpr ImVec4 bgPanel      = ImVec4(0.102f, 0.110f, 0.133f, 1.00f);  // sidebar
inline constexpr ImVec4 bgCard       = ImVec4(0.133f, 0.145f, 0.173f, 1.00f);  // raised blocks
inline constexpr ImVec4 bgInput      = ImVec4(0.161f, 0.176f, 0.212f, 1.00f);
inline constexpr ImVec4 bgInputHover = ImVec4(0.196f, 0.212f, 0.251f, 1.00f);

inline constexpr ImVec4 textPrimary  = ImVec4(0.925f, 0.933f, 0.949f, 1.00f);
inline constexpr ImVec4 textMuted    = ImVec4(0.561f, 0.588f, 0.639f, 1.00f);
inline constexpr ImVec4 border       = ImVec4(0.212f, 0.227f, 0.267f, 1.00f);

inline constexpr ImVec4 success      = ImVec4(0.325f, 0.769f, 0.459f, 1.00f);
inline constexpr ImVec4 warning      = ImVec4(0.945f, 0.714f, 0.306f, 1.00f);
// clang-format on

//Applies the palette, rounding and spacing to the current ImGui context.
void apply();

// ---- small drawing helpers shared across screens ----

//Text in the muted colour, for captions and secondary detail.
void mutedText(const char* fmt, ...);

//A horizontal rule with breathing room above and below, lighter than
//ImGui::Separator's default.
void sectionBreak();

//Vertical space, in the same units everywhere.
void verticalSpace(float height);

} // namespace theme
