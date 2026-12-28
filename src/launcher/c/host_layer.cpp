/*
 * What the Rust launcher (src/launcher, decision 0055) calls of SDL, aurora, Android and the
 * port's C++, as plain C functions. Its other half is src/launcher/src/host/system.rs, which
 * declares each of these: change one, change the other. Nothing here decides anything; ImGui's
 * drawing is imgui_layer.cpp.
 */

#include "../../features/language/disc_import.h"
#include "../../features/language/disc_source.h"
#include "../../features/restorations/dreamcast_textures.h"

#include <aurora/aurora.h>
#include <aurora/dvd.h>
#include <aurora/event.h>
#include <aurora/gfx.h>
#include <aurora/imgui.h>
#include <dolphin/pad.h>
#include <imgui.h>
#include <imgui_internal.h>

#include <SDL3/SDL.h>

#ifdef __ANDROID__
#include <dlfcn.h>
#include <jni.h>
#endif

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

extern "C" {
#include "platform.h"
#include "skies_launcher.h"
}

namespace {

struct Point {
  float x, y;
};

/* A string that need not end in a zero. `data` is never null. */
struct Text {
  const char *data;
  size_t size;
  std::string string() const { return std::string(data, size); }
};

Text text(const std::string &from) { return {from.data(), from.size()}; }

/* For Rust to free (skies_host_free); null for an empty one. */
char *given(const std::string &from) { return from.empty() ? nullptr : strdup(from.c_str()); }

} // namespace

/* What system.rs says of the second discs. */
static_assert(std::string_view(SKIES_DISC_EU) == "GEAP8P" && std::string_view(SKIES_DISC_JP) == "GEAJ8P");
static_assert(SKIES_DISC_IMPORT_VERSION == 1);

/* The numbers bindings.rs gives SDL's names. */
static_assert(SDL_SCANCODE_RETURN == 40 && SDL_SCANCODE_GRAVE == 53 && SDL_SCANCODE_RIGHT == 79 &&
              SDL_SCANCODE_LEFT == 80 && SDL_SCANCODE_DOWN == 81 && SDL_SCANCODE_UP == 82);
static_assert(SDL_GAMEPAD_BUTTON_SOUTH == 0 && SDL_GAMEPAD_BUTTON_EAST == 1 && SDL_GAMEPAD_BUTTON_WEST == 2 &&
              SDL_GAMEPAD_BUTTON_NORTH == 3 && SDL_GAMEPAD_BUTTON_BACK == 4 && SDL_GAMEPAD_BUTTON_GUIDE == 5 &&
              SDL_GAMEPAD_BUTTON_START == 6 && SDL_GAMEPAD_BUTTON_LEFT_STICK == 7 &&
              SDL_GAMEPAD_BUTTON_RIGHT_STICK == 8 && SDL_GAMEPAD_BUTTON_LEFT_SHOULDER == 9 &&
              SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER == 10 && SDL_GAMEPAD_BUTTON_DPAD_UP == 11 &&
              SDL_GAMEPAD_BUTTON_DPAD_DOWN == 12 && SDL_GAMEPAD_BUTTON_DPAD_LEFT == 13 &&
              SDL_GAMEPAD_BUTTON_DPAD_RIGHT == 14 && SDL_GAMEPAD_BUTTON_MISC1 == 15 &&
              SDL_GAMEPAD_BUTTON_TOUCHPAD == 20);
static_assert(SDL_GAMEPAD_BUTTON_LABEL_A == 1 && SDL_GAMEPAD_BUTTON_LABEL_B == 2 && SDL_GAMEPAD_BUTTON_LABEL_X == 3 &&
              SDL_GAMEPAD_BUTTON_LABEL_Y == 4 && SDL_GAMEPAD_BUTTON_LABEL_CROSS == 5 &&
              SDL_GAMEPAD_BUTTON_LABEL_CIRCLE == 6 && SDL_GAMEPAD_BUTTON_LABEL_SQUARE == 7 &&
              SDL_GAMEPAD_BUTTON_LABEL_TRIANGLE == 8);
static_assert(SDL_GAMEPAD_TYPE_XBOX360 == 2 && SDL_GAMEPAD_TYPE_XBOXONE == 3 && SDL_GAMEPAD_TYPE_PS3 == 4 &&
              SDL_GAMEPAD_TYPE_PS4 == 5 && SDL_GAMEPAD_TYPE_PS5 == 6 && SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO == 7 &&
              SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR == 10);
static_assert(SKIES_LOG_INFO == 1 && SKIES_LOG_WARNING == 2 && SKIES_LOG_ERROR == 3);
static_assert(sizeof(ImTextureID) == sizeof(uint64_t));

/* The launcher's typefaces for the overlays drawn over the game (the dialogue log): Fredoka
 * for text, IM Fell for a heading. nullptr when the launcher never loaded them (a run started
 * with --disc), and the overlay keeps ImGui's default font. */
ImFont *skies_launcher_overlay_font(bool heading) {
  return static_cast<ImFont *>(skies_launcher_font(heading ? 1 : 0));
}

extern "C" {

/* Once ImGui starts, with its atlas not yet built. The default font stays the first, which the
 * cheats menu and the rest use. */
void skies_launcher_imgui_init(const AuroraWindowSize *size) {
  ImGui::GetIO().Fonts->AddFontDefault();
  if (size != nullptr) {
    skies_launcher_add_fonts(size->width, size->height, size->scale);
  } else {
    skies_launcher_add_fonts(0, 0, 0.0f);
  }
}

void skies_host_free(char *string) { free(string); }

void skies_host_log(int level, Text line) {
  skies_log((SkiesLogLevel)level, "skies::launcher", "%.*s", (int)line.size, line.data);
}

/* ---- Files and folders ------------------------------------------------------------- */

/* Where the program is, ending in a separator; null when SDL can't say. */
const char *skies_host_base_folder() { return SDL_GetBasePath(); }
const char *skies_host_home_folder() { return SDL_GetUserFolder(SDL_FOLDER_HOME); }
const char *skies_host_documents_folder() { return SDL_GetUserFolder(SDL_FOLDER_DOCUMENTS); }

/* Whether SDL opens this address (a content:// one, that the filesystem calls don't know). */
bool skies_host_opens(const char *address) {
  SDL_IOStream *io = SDL_IOFromFile(address, "rb");
  if (io == nullptr) {
    return false;
  }
  SDL_CloseIO(io);
  return true;
}

/* Hands an address to the system: the default browser or file browser, or on Android an
 * ACTION_VIEW intent (the Discord app when it is installed). Why it failed, or null. */
char *skies_host_open_url(const char *url) { return SDL_OpenURL(url) ? nullptr : strdup(SDL_GetError()); }

/* Opens the file dialog of this kind (system.rs's Dialog). `answered` is called once, on any
 * thread, with a null-ended list of what was picked (empty when cancelled), or null and why. */
struct Dialog {
  void *context;
  void (*answered)(void *context, const char *const *files, const char *error);
};
void skies_host_show_dialog(int kind, void *context,
                            void (*answered)(void *context, const char *const *files, const char *error)) {
  static const SDL_DialogFileFilter disc[] = {{"GameCube disc images", "iso;gcm;rvz;ciso;gcz;wbfs;nfs"},
                                              {"All files", "*"}};
  static const SDL_DialogFileFilter second_disc[] = {
      {"GameCube disc images and imported discs", "iso;gcm;rvz;ciso;gcz;wbfs;nfs;skiesdisc"}, {"All files", "*"}};
  static const SDL_DialogFileFilter font[] = {{"GameCube font", "bin"}, {"All files", "*"}};
  static const SDL_DialogFileFilter card[] = {{"Dolphin memory cards and saves", "raw;gcp;gci"}, {"All files", "*"}};
  static const SDL_DialogFileFilter dreamcast[] = {{"Dreamcast disc images (.chd, .gdi)", "chd;gdi"},
                                                   {"All files", "*"}};
  const SDL_DialogFileCallback callback = [](void *data, const char *const *files, int) {
    auto *dialog = static_cast<Dialog *>(data);
    dialog->answered(dialog->context, files, files == nullptr ? SDL_GetError() : nullptr);
    delete dialog;
  };
  auto *dialog = new Dialog{context, answered};
  SDL_Window *window = aurora_get_window();
  switch (kind) {
  case 0:
    SDL_ShowOpenFolderDialog(callback, dialog, window, nullptr, false);
    break;
  case 1:
    SDL_ShowOpenFileDialog(callback, dialog, window, disc, 2, nullptr, false);
    break;
  case 2:
    SDL_ShowOpenFileDialog(callback, dialog, window, second_disc, 2, nullptr, false);
    break;
  case 3:
    SDL_ShowOpenFileDialog(callback, dialog, window, font, 2, nullptr, false);
    break;
  case 4:
    SDL_ShowOpenFileDialog(callback, dialog, window, card, 2, nullptr, false);
    break;
  case 5:
    SDL_ShowOpenFileDialog(callback, dialog, window, dreamcast, 2, nullptr, true);
    break;
  default:
    SDL_ShowOpenFileDialog(callback, dialog, window, nullptr, 0, nullptr, false);
    break;
  }
}

/* ---- The window and the frame ------------------------------------------------------- */

/* Takes in what happened since the last call, giving `key` each key pressed (not repeats).
 * False when the player closed the window. */
bool skies_host_update(void *context, void (*key)(void *context, int scancode)) {
  bool open = true;
  const AuroraEvent *event = aurora_update();
  for (; event != nullptr && event->type != AURORA_NONE; ++event) {
    if (event->type == AURORA_EXIT) {
      open = false;
    } else if (event->type == AURORA_SDL_EVENT && event->sdl.type == SDL_EVENT_KEY_DOWN && !event->sdl.key.repeat) {
      key(context, event->sdl.key.scancode);
    }
  }
  return open;
}
bool skies_host_begin_frame() { return aurora_begin_frame(); }
void skies_host_end_frame() { aurora_end_frame(); }
unsigned skies_host_shaders_queued() { return aurora_get_stats()->queuedPipelines; }

/* Pixels a point of the window, 0 when unknown. */
float skies_host_pixel_density() {
  SDL_Window *window = aurora_get_window();
  return window != nullptr ? SDL_GetWindowPixelDensity(window) : 0.0f;
}
void skies_host_window_size(int *width, int *height) { SDL_GetWindowSize(aurora_get_window(), width, height); }
void skies_host_set_window_size(int width, int height) { SDL_SetWindowSize(aurora_get_window(), width, height); }
bool skies_host_is_fullscreen() { return (SDL_GetWindowFlags(aurora_get_window()) & SDL_WINDOW_FULLSCREEN) != 0; }
void skies_host_set_fullscreen(bool on) { SDL_SetWindowFullscreen(aurora_get_window(), on); }

/* A picture for ImGui to draw, from its RGBA bytes. */
uint64_t skies_host_add_texture(uint32_t width, uint32_t height, const uint8_t *rgba) {
  return (uint64_t)aurora_imgui_add_texture(width, height, rgba);
}

/* Whether the game's disc reader opens the image; it is closed again, so main opens it fresh. */
bool skies_host_opens_as_disc(const char *path) {
  if (!aurora_dvd_open(path)) {
    return false;
  }
  aurora_dvd_close();
  return true;
}

/* ---- ImGui outside a frame ----------------------------------------------------------- */

/* The style and flags the game's own windows use, to give back when the launcher closes. */
struct SkiesHostLook {
  ImGuiStyle style;
  ImGuiConfigFlags flags;
};
SkiesHostLook *skies_host_keep_look() { return new SkiesHostLook{ImGui::GetStyle(), ImGui::GetIO().ConfigFlags}; }
void skies_host_give_back_look(SkiesHostLook *kept) {
  ImGui::GetStyle() = kept->style;
  ImGui::GetIO().ConfigFlags = kept->flags;
  delete kept;
}
/* Whether the keys and the controller move round the windows. */
void skies_host_set_navigation(bool on) {
  const ImGuiConfigFlags both = ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;
  ImGuiConfigFlags &flags = ImGui::GetIO().ConfigFlags;
  flags = on ? flags | both : flags & ~both;
}

/* ---- Keys and controllers ------------------------------------------------------------- */

/* SDL's name for a key, "" for none. */
const char *skies_host_key_name(int scancode) { return SDL_GetScancodeName((SDL_Scancode)scancode); }
bool skies_host_any_key_held() {
  int count = 0;
  const bool *keys = SDL_GetKeyboardState(&count);
  for (int i = 0; keys != nullptr && i < count; ++i) {
    if (keys[i]) {
      return true;
    }
  }
  return false;
}
/* False where the system doesn't say (SDL_SYSTEM_THEME_UNKNOWN). */
bool skies_host_dark() { return SDL_GetSystemTheme() == SDL_SYSTEM_THEME_DARK; }
bool skies_host_shift_held() {
  const bool *keys = SDL_GetKeyboardState(nullptr);
  return (SDL_GetModState() & SDL_KMOD_SHIFT) != 0 ||
         (keys != nullptr && (keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT]));
}
/* Whether any controller's Select is held. aurora opens each controller as SDL announces it
 * (aurora_update); one it hasn't is opened here. */
bool skies_host_select_held() {
  int count = 0;
  SDL_JoystickID *ids = SDL_GetGamepads(&count);
  bool held = false;
  if (ids == nullptr) {
    return false;
  }
  SDL_UpdateGamepads();
  for (int i = 0; i < count && !held; ++i) {
    SDL_Gamepad *pad = SDL_GetGamepadFromID(ids[i]);
    const bool opened_here = pad == nullptr;
    if (opened_here) {
      pad = SDL_OpenGamepad(ids[i]);
    }
    if (pad != nullptr) {
      held = SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_BACK);
      if (opened_here) {
        SDL_CloseGamepad(pad);
      }
    }
  }
  SDL_free(ids);
  return held;
}
void skies_host_start_pads() { PADInit(); }
/* Controller 1's name, null with none. */
const char *skies_host_pad_name() { return PADGetName(0); }
static SDL_Gamepad *first_pad() {
  const s32 index = PADGetIndexForPort(0);
  return index >= 0 ? PADGetSDLGamepadForIndex((u32)index) : nullptr;
}
/* Controller 1's SDL_GamepadType, and the SDL_GamepadButtonLabel on one of its buttons; 0 for
 * neither known. */
int skies_host_pad_type() {
  SDL_Gamepad *pad = first_pad();
  return pad != nullptr ? (int)SDL_GetGamepadType(pad) : 0;
}
int skies_host_pad_label(int button) {
  SDL_Gamepad *pad = first_pad();
  return pad != nullptr ? (int)SDL_GetGamepadButtonLabel(pad, (SDL_GamepadButton)button) : 0;
}
/* The button controller 1 holds, -1 for none. */
int skies_host_pad_button_held() { return (int)PADGetNativeButtonPressed(0); }

/* ---- Fingers ---------------------------------------------------------------------------- */

/* A finger on a touch screen, `x` and `y` from 0 to 1 across the window. */
struct Finger {
  uint64_t id;
  uint64_t time; /* nanoseconds, on skies_host_ticks' clock */
  float x, y;
  int phase; /* 0 down, 1 moved, 2 up, 3 cancelled */
};
struct SkiesFingerWatch {
  void *context;
  void (*finger)(void *context, const Finger *finger);
};
static bool SDLCALL watch_finger(void *data, SDL_Event *event) {
  int phase;
  switch (event->type) {
  case SDL_EVENT_FINGER_DOWN:
    phase = 0;
    break;
  case SDL_EVENT_FINGER_MOTION:
    phase = 1;
    break;
  case SDL_EVENT_FINGER_UP:
    phase = 2;
    break;
  case SDL_EVENT_FINGER_CANCELED:
    phase = 3;
    break;
  default:
    return true;
  }
  /* Only a touch screen points. SDL on macOS also reports a trackpad's fingers, at
   * their place on the pad (an indirect device), which would click and drag wherever
   * that place falls in the window; the trackpad already moves and scrolls the mouse. */
  if (SDL_GetTouchDeviceType(event->tfinger.touchID) == SDL_TOUCH_DEVICE_DIRECT) {
    const SDL_TouchFingerEvent &from = event->tfinger;
    const Finger finger{from.fingerID, from.timestamp, from.x, from.y, phase};
    auto *watch = static_cast<SkiesFingerWatch *>(data);
    watch->finger(watch->context, &finger);
  }
  return true;
}
/* Gives `finger` each finger event as it comes, on whatever thread SDL has it, until the watch
 * is closed. */
SkiesFingerWatch *skies_host_watch_fingers(void *context, void (*finger)(void *context, const Finger *finger)) {
  auto *watch = new SkiesFingerWatch{context, finger};
  SDL_AddEventWatch(watch_finger, watch);
  return watch;
}
void skies_host_unwatch_fingers(SkiesFingerWatch *watch) {
  SDL_RemoveEventWatch(watch_finger, watch);
  delete watch;
}
uint64_t skies_host_ticks() { return SDL_GetTicksNS(); }

Point skies_host_display_size() { return {ImGui::GetIO().DisplaySize.x, ImGui::GetIO().DisplaySize.y}; }
/* ImGui's mouse, moved and pressed by a finger. */
void skies_host_touch_point(Point at) {
  ImGuiIO &io = ImGui::GetIO();
  io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
  io.AddMousePosEvent(at.x, at.y);
}
void skies_host_touch_press(bool down) {
  ImGuiIO &io = ImGui::GetIO();
  io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
  io.AddMouseButtonEvent(ImGuiMouseButton_Left, down);
}
/* Whether pressing a scrollbar beside its grab pages, or brings the grab there. What it was. */
bool skies_host_scrollbar_pages(bool pages) {
  bool &setting = ImGui::GetIO().ConfigScrollbarScrollByPage;
  const bool was = setting;
  setting = pages;
  return was;
}

/* The front-most vertical scrollbar at the point, its touch area `inward` wider towards the
 * content and `outward` the other way. `x` is the bar's centre line. */
bool skies_host_scrollbar_at(Point at, float inward, float outward, float *x) {
  ImGuiContext &g = *GImGui;
  for (int i = g.Windows.Size - 1; i >= 0; --i) {
    ImGuiWindow *window = g.Windows[i];
    if (!window->Active || window->Hidden || !window->ScrollbarY) {
      continue;
    }
    const ImRect bar = ImGui::GetWindowScrollbarRect(window, ImGuiAxis_Y);
    const ImRect area(bar.Min.x - inward, bar.Min.y, bar.Max.x + outward, bar.Max.y);
    if (area.Contains(ImVec2(at.x, at.y)) && window->OuterRectClipped.Contains(ImVec2(bar.GetCenter().x, at.y))) {
      *x = bar.GetCenter().x;
      return true;
    }
  }
  return false;
}
/* The window a drag at the point scrolls: the one there, or the nearest parent that can
 * scroll, as ImGui picks for the mouse wheel. Its id and how far it is scrolled; 0 for none. */
uint32_t skies_host_scrollable_at(Point at, float *scroll) {
  ImGuiWindow *window = nullptr;
  ImGuiWindow *under_moving = nullptr;
  ImGui::FindHoveredWindowEx(ImVec2(at.x, at.y), false, &window, &under_moving);
  while (window != nullptr && (window->ScrollMax.y <= 0.0f || (window->Flags & ImGuiWindowFlags_NoScrollWithMouse))) {
    window = (window->Flags & ImGuiWindowFlags_ChildWindow) ? window->ParentWindow : nullptr;
  }
  if (window == nullptr) {
    return 0;
  }
  *scroll = window->Scroll.y;
  return window->ID;
}
/* Scrolls the window as near to `y` as it goes. False when there is no such window. */
bool skies_host_scroll(uint32_t id, float y, float *reached) {
  ImGuiWindow *window = ImGui::FindWindowByID(id);
  if (window == nullptr) {
    return false;
  }
  *reached = ImClamp(y, 0.0f, window->ScrollMax.y);
  ImGui::SetScrollY(window, *reached);
  return true;
}

/* ---- Android ------------------------------------------------------------------------------ */

/* SkiesActivity's static methods (platforms/android), called from the game's thread: one taking
 * a string (null for none) and answering a string, one answering a boolean, and one answering
 * nothing. Elsewhere they answer nothing, and are not asked. */
#ifdef __ANDROID__
} /* extern "C" */
template <typename Call> static void on_activity(const char *method, const char *signature, Call &&call) {
  auto *env = static_cast<JNIEnv *>(SDL_GetAndroidJNIEnv());
  auto activity = static_cast<jobject>(SDL_GetAndroidActivity());
  if (env == nullptr || activity == nullptr) {
    return;
  }
  jclass type = env->GetObjectClass(activity);
  if (jmethodID id = env->GetStaticMethodID(type, method, signature)) {
    call(env, type, id);
  }
  if (env->ExceptionCheck()) {
    env->ExceptionClear();
    skies_log(SKIES_LOG_WARNING, "skies::launcher", "SkiesActivity.%s threw", method);
  }
  env->DeleteLocalRef(type);
  env->DeleteLocalRef(activity);
}
extern "C" {
char *skies_host_activity_text(const char *method, const char *argument) {
  char *answer = nullptr;
  const char *signature = argument != nullptr ? "(Ljava/lang/String;)Ljava/lang/String;" : "()Ljava/lang/String;";
  on_activity(method, signature, [&](JNIEnv *env, jclass type, jmethodID id) {
    jstring given_text = argument != nullptr ? env->NewStringUTF(argument) : nullptr;
    auto result = static_cast<jstring>(argument != nullptr ? env->CallStaticObjectMethod(type, id, given_text)
                                                           : env->CallStaticObjectMethod(type, id));
    if (result != nullptr && !env->ExceptionCheck()) {
      if (const char *chars = env->GetStringUTFChars(result, nullptr)) {
        answer = strdup(chars);
        env->ReleaseStringUTFChars(result, chars);
      }
    }
    if (result != nullptr) {
      env->DeleteLocalRef(result);
    }
    if (given_text != nullptr) {
      env->DeleteLocalRef(given_text);
    }
  });
  return answer;
}
bool skies_host_activity_asks(const char *method) {
  bool answer = false;
  on_activity(method, "()Z", [&](JNIEnv *env, jclass type, jmethodID id) {
    answer = env->CallStaticBooleanMethod(type, id) != JNI_FALSE;
  });
  return answer;
}
void skies_host_activity_do(const char *method) {
  on_activity(method, "()V", [](JNIEnv *env, jclass type, jmethodID id) { env->CallStaticVoidMethod(type, id); });
}
/* The app's native library folder, where libmain.so is. */
char *skies_host_library_folder() {
  Dl_info info{};
  if (dladdr(reinterpret_cast<void *>(&skies_host_library_folder), &info) == 0 || info.dli_fname == nullptr) {
    return nullptr;
  }
  const std::string path = info.dli_fname;
  return given(path.substr(0, path.rfind('/') + 1));
}
#else
char *skies_host_activity_text(const char *, const char *) { return nullptr; }
bool skies_host_activity_asks(const char *) { return false; }
void skies_host_activity_do(const char *) {}
char *skies_host_library_folder() { return nullptr; }
#endif

/* ---- The Dreamcast's textures (dreamcast_textures.h) ---------------------------------------- */

using LineSink = std::function<void(const std::string &)>;

struct TextureWork {
  Text gamecube;
  const Text *dreamcast;
  size_t dreamcast_count;
  Text folder;
  const std::atomic<bool> *cancelled; /* a Rust AtomicBool, checked between files; null for never */
  void *context;
  /* Runs dcaudio, giving each line it prints to skies_host_texture_line(lines) and a reason it
   * could not to skies_host_texture_error(error). Its exit status, or -1. */
  int (*dcaudio)(void *context, const Text *args, size_t count, const void *lines, void *error);
  void (*progress)(void *context, float part, const char *doing);
};
static_assert(sizeof(std::atomic<bool>) == 1 && std::atomic<bool>::is_always_lock_free);

struct TextureResult {
  int originals, full_size, faces, clouds;
  bool pose;
  char *error; /* to free; null when it worked */
};

void skies_host_texture_line(const void *lines, Text line) {
  (*static_cast<const LineSink *>(lines))(line.string());
}
void skies_host_texture_error(void *error, Text why) { *static_cast<std::string *>(error) = why.string(); }

TextureResult skies_host_import_textures(const TextureWork *work) {
  skies::restorations::TextureImport import;
  import.gamecube = work->gamecube.string();
  for (size_t i = 0; i < work->dreamcast_count; ++i) {
    import.dreamcast.push_back(work->dreamcast[i].string());
  }
  import.folder = work->folder.string();
  import.cancelled = work->cancelled;
  import.dcaudio = [work](const std::vector<std::string> &args, const LineSink &line, std::string *error) {
    std::vector<Text> given_args;
    for (const std::string &arg : args) {
      given_args.push_back(text(arg));
    }
    return work->dcaudio(work->context, given_args.data(), given_args.size(), &line, error);
  };
  if (work->progress != nullptr) {
    import.progress = [work](float part, const char *doing) { work->progress(work->context, part, doing); };
  }
  const skies::restorations::TextureImportResult made = skies::restorations::import_textures(import);
  return {made.originals, made.full_size, made.faces, made.clouds, made.pose, given(made.error)};
}

} /* extern "C" */
