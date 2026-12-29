/*
 * What the Rust launcher (src/launcher, decision 0055) calls of aurora's Dear ImGui, and of the
 * touch controls' layout editor, as plain C functions. Its other half is src/launcher/src/imgui.rs,
 * which declares each of these: change one, change the other. Nothing here decides anything; it
 * turns points, strings and flags into ImGui's own and calls the function named.
 */

#include "../../features/controls/touch_layout.h"

#include <imgui.h>
#include <imgui_internal.h>

#include <algorithm>
#include <cfloat>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <string>

namespace {

struct Point {
  float x, y;
};

/* A string that need not end in a zero. `data` is never null. */
struct Text {
  const char *data;
  size_t size;
  const char *end() const { return data + size; }
  std::string string() const { return std::string(data, size); }
};

ImVec2 vec(Point p) { return ImVec2(p.x, p.y); }
Point point(ImVec2 v) { return {v.x, v.y}; }
/* Rust's points are laid out as ImGui's, so an array of them is one of ImGui's. */
static_assert(sizeof(Point) == sizeof(ImVec2) && offsetof(Point, y) == offsetof(ImVec2, y));
const ImVec2 *vecs(const Point *points) { return reinterpret_cast<const ImVec2 *>(points); }

/* The numbers imgui.rs gives ImGui's flags and names. */
static_assert(IM_COL32(1, 2, 3, 4) == 0x04030201);
static_assert(sizeof(ImTextureID) == sizeof(uint64_t));
static_assert(ImDrawFlags_Closed == 1 && ImDrawFlags_RoundCornersTop == 0x30);
static_assert(ImGuiCol_NavCursor == 54);
static_assert(ImGuiCol_Text == 0 && ImGuiCol_TextDisabled == 1 && ImGuiCol_WindowBg == 2 && ImGuiCol_ChildBg == 3 &&
              ImGuiCol_PopupBg == 4 && ImGuiCol_Border == 5 && ImGuiCol_ScrollbarBg == 14 &&
              ImGuiCol_ScrollbarGrab == 15 && ImGuiCol_ScrollbarGrabHovered == 16 &&
              ImGuiCol_ScrollbarGrabActive == 17 && ImGuiCol_Button == 21 && ImGuiCol_ButtonHovered == 22 &&
              ImGuiCol_ButtonActive == 23);

} // namespace

extern "C" {

/* ---- Set up once ------------------------------------------------------------------- */

/* A typeface at `pixels` high, drawn at 1/`density` of that. `data` outlives the atlas. */
ImFont *skies_imgui_add_font(const void *data, size_t size, float pixels, float density) {
  ImFontConfig config;
  config.FontDataOwnedByAtlas = false; /* compiled-in bytes */
  config.OversampleH = 2;
  config.PixelSnapH = false;
  ImFont *font = ImGui::GetIO().Fonts->AddFontFromMemoryTTF(const_cast<void *>(data), (int)size, pixels, &config, nullptr);
  if (font != nullptr) {
    font->Scale = 1.0f / density;
  }
  return font;
}

/* Letters for the typeface just added, which it lacks: Latin from U+0100, Greek, Cyrillic and
 * Vietnamese (assets/language). `data` outlives the atlas. */
void skies_imgui_add_letters(const void *data, size_t size, float pixels) {
  static const ImWchar ranges[] = {0x0100, 0x024F, 0x0370, 0x052F, 0x1E00, 0x1EFF, 0};
  ImFontConfig config;
  config.FontDataOwnedByAtlas = false;
  config.MergeMode = true;
  config.PixelSnapH = false;
  ImGui::GetIO().Fonts->AddFontFromMemoryTTF(const_cast<void *>(data), (int)size, pixels, &config, ranges);
}

struct Shape {
  float window_rounding, child_rounding, frame_rounding, scrollbar_size;
  Point frame_padding, item_spacing;
  float frame_border;
};

/* The style's sizes, all made `scale` times as big. From ImGui's own each time: the ones not named
 * here (the scrollbar's shortest grab) would grow again with every call. */
void skies_imgui_style_shape(const Shape *shape, float scale) {
  ImGuiStyle style;
  style.WindowRounding = shape->window_rounding;
  style.ChildRounding = shape->child_rounding;
  style.FrameRounding = shape->frame_rounding;
  style.GrabRounding = shape->frame_rounding;
  style.ScrollbarRounding = shape->frame_rounding;
  style.ScrollbarSize = shape->scrollbar_size;
  style.FramePadding = vec(shape->frame_padding);
  style.ItemSpacing = vec(shape->item_spacing);
  style.WindowPadding = ImVec2(9.0f, 6.0f); /* the tooltips' */
  style.FrameBorderSize = shape->frame_border;
  style.WindowBorderSize = 0.0f;
  style.ChildBorderSize = 0.0f;
  style.ScaleAllSizes(scale);
  std::copy(std::begin(ImGui::GetStyle().Colors), std::end(ImGui::GetStyle().Colors), style.Colors);
  ImGui::GetStyle() = style;
}

void skies_imgui_style_colour(int which, float r, float g, float b, float a) {
  ImGui::GetStyle().Colors[which] = ImVec4(r, g, b, a);
}
void skies_imgui_style_nav_cursor(float r, float g, float b, float a) {
  ImGui::GetStyle().Colors[ImGuiCol_NavCursor] = ImVec4(r, g, b, a);
}

/* ---- The frame, the mouse and the keys ---------------------------------------------- */

Point skies_imgui_display_size() { return point(ImGui::GetIO().DisplaySize); }
float skies_imgui_delta_time() { return ImGui::GetIO().DeltaTime; }
double skies_imgui_time() { return ImGui::GetTime(); }
bool skies_imgui_nav_visible() { return ImGui::GetIO().NavVisible; }
void skies_imgui_show_nav_cursor() { ImGui::SetNavCursorVisible(true); }
bool skies_imgui_left_held() { return ImGui::IsMouseDown(ImGuiMouseButton_Left); }
bool skies_imgui_left_clicked() { return ImGui::IsMouseClicked(ImGuiMouseButton_Left); }
bool skies_imgui_left_pressed() {
  return ImGui::IsKeyPressed(ImGuiKey_LeftArrow) || ImGui::IsKeyPressed(ImGuiKey_GamepadDpadLeft);
}
bool skies_imgui_up_pressed() {
  return ImGui::IsKeyPressed(ImGuiKey_UpArrow) || ImGui::IsKeyPressed(ImGuiKey_GamepadDpadUp);
}
bool skies_imgui_down_pressed() {
  return ImGui::IsKeyPressed(ImGuiKey_DownArrow) || ImGui::IsKeyPressed(ImGuiKey_GamepadDpadDown);
}
bool skies_imgui_right_pressed() {
  return ImGui::IsKeyPressed(ImGuiKey_RightArrow) || ImGui::IsKeyPressed(ImGuiKey_GamepadDpadRight);
}
/* Whether Up or Down has just gone down: not one held until it repeats. */
bool skies_imgui_first_press() {
  return ImGui::IsKeyPressed(ImGuiKey_UpArrow, false) || ImGui::IsKeyPressed(ImGuiKey_DownArrow, false) ||
         ImGui::IsKeyPressed(ImGuiKey_GamepadDpadUp, false) || ImGui::IsKeyPressed(ImGuiKey_GamepadDpadDown, false);
}
/* Up or Down, if ImGui is about to move the focus by it, moves it nowhere this frame. */
void skies_imgui_keep_focus() {
  const ImGuiDir way = ImGui::GetCurrentContext()->NavMoveDir;
  if (way == ImGuiDir_Up || way == ImGuiDir_Down) {
    ImGui::NavMoveRequestCancel();
  }
}
bool skies_imgui_escape_pressed() { return ImGui::IsKeyPressed(ImGuiKey_Escape); }
bool skies_imgui_back_pressed() {
  return ImGui::IsKeyPressed(ImGuiKey_Escape, false) || ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight, false);
}

/* Between frames, for a launcher script (src/launcher/src/screen/driver.rs): a touch at the point and off
 * it again, and a key pressed and let go. ImGui spreads them over the next frames. */
void skies_imgui_tap(Point p) {
  ImGuiIO &io = ImGui::GetIO();
  io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
  io.AddMousePosEvent(p.x, p.y);
  io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
  io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
}
void skies_imgui_press_key(int which) {
  /* In the order of imgui.rs's Key. */
  static const ImGuiKey keys[] = {ImGuiKey_UpArrow,    ImGuiKey_DownArrow, ImGuiKey_LeftArrow,
                                  ImGuiKey_RightArrow, ImGuiKey_Enter,     ImGuiKey_Escape};
  ImGuiIO &io = ImGui::GetIO();
  io.AddKeyEvent(keys[which], true);
  io.AddKeyEvent(keys[which], false);
}

/* ---- Windows ------------------------------------------------------------------------ */

/* A window over the whole screen, with nothing of its own to see. */
void skies_imgui_begin_screen(Text name) {
  ImGui::SetNextWindowPos(ImVec2(0, 0));
  ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
  ImGui::Begin(name.string().c_str(), nullptr,
               ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoSavedSettings |
                   ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoScrollWithMouse);
  ImGui::PopStyleVar();
}
void skies_imgui_end_screen() { ImGui::End(); }
/* The arrows and the D-pad go in and out of it as if it were part of the window round it. */
void skies_imgui_begin_child(Text name, Point size, bool scrollbar) {
  ImGui::BeginChild(name.string().c_str(), vec(size), ImGuiChildFlags_NavFlattened,
                    ImGuiWindowFlags_NoBackground | (scrollbar ? 0 : ImGuiWindowFlags_NoScrollbar));
}
void skies_imgui_end_child() { ImGui::EndChild(); }
bool skies_imgui_begin_tooltip() { return ImGui::BeginTooltip(); }
void skies_imgui_end_tooltip() { ImGui::EndTooltip(); }
void skies_imgui_set_tooltip(Text text) { ImGui::SetTooltip("%.*s", (int)text.size, text.data); }

/* ---- Where things go ----------------------------------------------------------------- */

Point skies_imgui_cursor() { return point(ImGui::GetCursorScreenPos()); }
void skies_imgui_set_cursor(Point p) { ImGui::SetCursorScreenPos(vec(p)); }
Point skies_imgui_local_cursor() { return point(ImGui::GetCursorPos()); }
void skies_imgui_set_local_cursor(Point p) { ImGui::SetCursorPos(vec(p)); }
void skies_imgui_set_local_cursor_x(float x) { ImGui::SetCursorPosX(x); }
void skies_imgui_set_local_cursor_y(float y) { ImGui::SetCursorPosY(y); }
void skies_imgui_same_line(float offset, float spacing) { ImGui::SameLine(offset, spacing); }
void skies_imgui_dummy(Point size) { ImGui::Dummy(vec(size)); }
void skies_imgui_align_text_to_frame() { ImGui::AlignTextToFramePadding(); }
Point skies_imgui_available() { return point(ImGui::GetContentRegionAvail()); }
float skies_imgui_content_left() { return ImGui::GetWindowContentRegionMin().x; }
Point skies_imgui_frame_padding() { return point(ImGui::GetStyle().FramePadding); }
Point skies_imgui_item_spacing() { return point(ImGui::GetStyle().ItemSpacing); }

/* ---- Names, fonts, colours and the rest that is pushed and popped --------------------- */

void skies_imgui_push_id(Text id) { ImGui::PushID(id.data, id.end()); }
void skies_imgui_push_id_number(int id) { ImGui::PushID(id); }
void skies_imgui_pop_id() { ImGui::PopID(); }
void skies_imgui_push_font(ImFont *font) { ImGui::PushFont(font); }
void skies_imgui_pop_font() { ImGui::PopFont(); }
void skies_imgui_push_colour(int which, uint32_t colour) { ImGui::PushStyleColor(which, colour); }
void skies_imgui_pop_colours(int count) { ImGui::PopStyleColor(count); }
void skies_imgui_push_alpha(float alpha) { ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha); }
void skies_imgui_pop_alpha() { ImGui::PopStyleVar(); }
float skies_imgui_alpha() { return ImGui::GetStyle().Alpha; }
void skies_imgui_begin_disabled(bool disabled) { ImGui::BeginDisabled(disabled); }
void skies_imgui_end_disabled() { ImGui::EndDisabled(); }
void skies_imgui_push_wrap(float x) { ImGui::PushTextWrapPos(x); }
void skies_imgui_pop_wrap() { ImGui::PopTextWrapPos(); }

/* ---- Text --------------------------------------------------------------------------- */

void skies_imgui_text(Text text) { ImGui::TextUnformatted(text.data, text.end()); }
Point skies_imgui_text_size(Text text) { return point(ImGui::CalcTextSize(text.data, text.end())); }
float skies_imgui_line_height() { return ImGui::GetFontSize(); }
/* A font's own height as it is drawn, and a line's size in it, whichever font is pushed. */
float skies_imgui_font_height(const ImFont *font) { return font->FontSize * font->Scale; }
Point skies_imgui_font_text_size(ImFont *font, Text text) {
  return point(font->CalcTextSizeA(font->FontSize * font->Scale, FLT_MAX, 0.0f, text.data, text.end()));
}

/* ---- Items -------------------------------------------------------------------------- */

bool skies_imgui_button(Text label, Point size) { return ImGui::Button(label.string().c_str(), vec(size)); }
bool skies_imgui_small_button(Text label) { return ImGui::SmallButton(label.string().c_str()); }
bool skies_imgui_arrow_button(Text id, bool down) {
  return ImGui::ArrowButton(id.string().c_str(), down ? ImGuiDir_Down : ImGuiDir_Up);
}
/* One the keyboard and the controller reach too, which ImGui leaves out unless asked. */
bool skies_imgui_invisible_button(Text id, Point size) {
  return ImGui::InvisibleButton(id.string().c_str(), vec(size), ImGuiButtonFlags_EnableNav);
}
uint32_t skies_imgui_item_id() { return ImGui::GetItemID(); }
bool skies_imgui_item_hovered() { return ImGui::IsItemHovered(); }
bool skies_imgui_item_focused() { return ImGui::IsItemFocused(); }
bool skies_imgui_item_active() { return ImGui::IsItemActive(); }
/* The last item's middle. True when its window shows it there; when not, the window scrolls to it. */
bool skies_imgui_reach_item(Point *middle) {
  const ImRect item(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
  *middle = point(item.GetCenter());
  if (ImGui::GetCurrentWindow()->ClipRect.Contains(item.GetCenter())) {
    return true;
  }
  ImGui::ScrollToItem();
  return false;
}
float skies_imgui_item_right() { return ImGui::GetItemRectMax().x; }
/* Whether an item drawn now is greyed. */
bool skies_imgui_disabled() { return (ImGui::GetCurrentContext()->CurrentItemFlags & ImGuiItemFlags_Disabled) != 0; }
/* The last item is the window's first choice of focus; and takes the focus now. */
void skies_imgui_item_default_focus() { ImGui::SetItemDefaultFocus(); }
void skies_imgui_focus_last_item() { ImGui::SetKeyboardFocusHere(-1); }
void skies_imgui_focus_next_item() { ImGui::SetKeyboardFocusHere(0); }
/* The focus, there at once: a request (the two above) made in one window is dropped when an
 * item drawn later in another still has the focus. */
void skies_imgui_take_focus() {
  ImGui::SetFocusID(ImGui::GetItemID(), ImGui::GetCurrentWindow());
  ImGui::SetNavCursorVisible(true); /* SetFocusID hides it */
  ImGui::ScrollToItem();
}
/* What the keyboard or the controller is on, and whether it is in this window. */
uint32_t skies_imgui_nav_item() { return ImGui::GetCurrentContext()->NavId; }
float skies_imgui_window_top() { return ImGui::GetWindowPos().y; }
float skies_imgui_window_height() { return ImGui::GetWindowHeight(); }
float skies_imgui_scroll() { return ImGui::GetScrollY(); }
float skies_imgui_scroll_end() { return ImGui::GetScrollMaxY(); }
void skies_imgui_scroll_to(float y) { ImGui::SetScrollY(y); }
bool skies_imgui_window_focused() { return ImGui::IsWindowFocused(); }
/* A number the window keeps between frames for an item. */
float skies_imgui_kept(uint32_t id, float initial) { return ImGui::GetStateStorage()->GetFloat(id, initial); }
void skies_imgui_keep(uint32_t id, float value) { ImGui::GetStateStorage()->SetFloat(id, value); }

/* ---- Drawing ------------------------------------------------------------------------ */

ImDrawList *skies_imgui_window_list() { return ImGui::GetWindowDrawList(); }
ImDrawList *skies_imgui_background_list() { return ImGui::GetBackgroundDrawList(); }
ImDrawList *skies_imgui_foreground_list() { return ImGui::GetForegroundDrawList(); }

void skies_imgui_draw_line(ImDrawList *list, Point a, Point b, uint32_t colour, float width) {
  list->AddLine(vec(a), vec(b), colour, width);
}
void skies_imgui_draw_rect(ImDrawList *list, Point a, Point b, uint32_t colour, float rounding, float width) {
  list->AddRect(vec(a), vec(b), colour, rounding, 0, width);
}
void skies_imgui_fill_rect(ImDrawList *list, Point a, Point b, uint32_t colour, float rounding, int flags) {
  list->AddRectFilled(vec(a), vec(b), colour, rounding, flags);
}
void skies_imgui_fill_rect_fade(ImDrawList *list, Point a, Point b, uint32_t top, uint32_t bottom) {
  list->AddRectFilledMultiColor(vec(a), vec(b), top, top, bottom, bottom);
}
void skies_imgui_draw_circle(ImDrawList *list, Point c, float r, uint32_t colour, int segments, float width) {
  list->AddCircle(vec(c), r, colour, segments, width);
}
void skies_imgui_fill_circle(ImDrawList *list, Point c, float r, uint32_t colour, int segments) {
  list->AddCircleFilled(vec(c), r, colour, segments);
}
void skies_imgui_draw_polyline(ImDrawList *list, const Point *points, size_t count, uint32_t colour, int flags,
                               float width) {
  list->AddPolyline(vecs(points), (int)count, colour, flags, width);
}
void skies_imgui_fill_convex(ImDrawList *list, const Point *points, size_t count, uint32_t colour) {
  list->AddConvexPolyFilled(vecs(points), (int)count, colour);
}
void skies_imgui_fill_concave(ImDrawList *list, const Point *points, size_t count, uint32_t colour) {
  list->AddConcavePolyFilled(vecs(points), (int)count, colour);
}
/* In the font pushed, or in `font` at its own height. */
void skies_imgui_draw_text(ImDrawList *list, Point at, uint32_t colour, Text text) {
  list->AddText(vec(at), colour, text.data, text.end());
}
void skies_imgui_draw_font_text(ImDrawList *list, ImFont *font, Point at, uint32_t colour, Text text) {
  list->AddText(font, font->FontSize * font->Scale, vec(at), colour, text.data, text.end());
}
void skies_imgui_draw_image(ImDrawList *list, uint64_t texture, Point a, Point b, uint32_t colour) {
  list->AddImage((ImTextureID)texture, vec(a), vec(b), ImVec2(0, 0), ImVec2(1, 1), colour);
}
void skies_imgui_push_clip(ImDrawList *list, Point a, Point b) { list->PushClipRect(vec(a), vec(b), true); }
void skies_imgui_push_wider_clip(ImDrawList *list, Point a, Point b) { list->PushClipRect(vec(a), vec(b), false); }
void skies_imgui_pop_clip(ImDrawList *list) { list->PopClipRect(); }

/* ---- Arranging the touch controls (src/features/controls/touch_layout.h) --------------- */

struct SkiesTouchEditor {
  skies::touch::Editor editor;
  skies::touch::Layout layout;
};

/* Opens the editor on the style's arrangement: the file's, or the style's own. */
SkiesTouchEditor *skies_touch_editor_open(Text path, Text style_name) {
  skies::touch::Style style = skies::touch::kGameCube;
  skies::touch::parse_style(style_name.string().c_str(), &style);
  return new SkiesTouchEditor{{}, skies::touch::load(path.string(), style)};
}
void skies_touch_editor_close(SkiesTouchEditor *editor) { delete editor; }
void skies_touch_editor_select(SkiesTouchEditor *editor, int control) { editor->editor.selected = control; }
/* Draws it over the whole window, the controls at `size` (1 is medium). True once Done is pressed. */
bool skies_touch_editor_draw(SkiesTouchEditor *editor, float size, ImFont *letters, ImFont *text, float ui_scale) {
  skies::touch::Screen screen;
  const ImVec2 window = ImGui::GetIO().DisplaySize;
  if (window.y > 0.0f) {
    screen.width = 100.0f * window.x / window.y;
  }
  screen.size = size;
  screen.fast_forward = true; /* the editor shows every control */
  return skies::touch::edit(editor->editor, editor->layout, screen, letters, text, ui_scale);
}
bool skies_touch_editor_changed(const SkiesTouchEditor *editor) { return editor->editor.changed; }
bool skies_touch_editor_save(const SkiesTouchEditor *editor, Text path) {
  return skies::touch::save(path.string(), editor->layout);
}

} /* extern "C" */
