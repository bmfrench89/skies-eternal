/*
 * Draws the launcher (src/features/launcher) without a window or a GPU, so a session with
 * no Mac can see it: ImGui builds the frame as usual and a small software rasterizer here
 * fills its triangles. tools/launcher/preview.py builds and runs this; see docs/launcher.md.
 *
 *     preview <out.rgba> <width> <height> <scale> <assets> <logo.rgba> <logo w> <logo h>
 *             [--deck N] [--time T] [--settings FILE] [--base "ARGS"] [--hover X,Y [--wheel N]] [--mods a,b,_c] [--ui S]
 *             [--import STATE] [--texture-import STATE] [--version V] [--whats-new FILE]
 *             [--handheld 0|1] [--android 0|1] [--controls pad|none|listen|own]
 *             [--touch-edit gamecube|diamond] [--touch-select N]
 *
 * --import shows the Dreamcast music import as it stands: none (no discs found), found,
 * DONE/TOTAL (running), done, failed, or missing (no importer); --texture-import the
 * Dreamcast textures' the same way.
 *
 * Writes width*scale x height*scale RGBA pixels.
 */

#include "launcher_ui.h"

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

namespace {

struct Texture {
  int w = 0, h = 0;
  std::vector<unsigned char> rgba;
};

std::vector<Texture> textures; /* ImTextureID is the index + 1 */

std::vector<unsigned char> read_file(const std::string &path) {
  std::ifstream file(path, std::ios::binary);
  return std::vector<unsigned char>(std::istreambuf_iterator<char>(file), {});
}

void sample(const Texture &t, float u, float v, float out[4]) {
  float x = u * t.w - 0.5f, y = v * t.h - 0.5f;
  int x0 = (int)std::floor(x), y0 = (int)std::floor(y);
  float fx = x - x0, fy = y - y0;
  float acc[4] = {0, 0, 0, 0};
  for (int dy = 0; dy < 2; ++dy) {
    for (int dx = 0; dx < 2; ++dx) {
      int sx = std::clamp(x0 + dx, 0, t.w - 1), sy = std::clamp(y0 + dy, 0, t.h - 1);
      float wgt = (dx ? fx : 1 - fx) * (dy ? fy : 1 - fy);
      const unsigned char *p = &t.rgba[(sy * t.w + sx) * 4];
      for (int k = 0; k < 4; ++k) {
        acc[k] += wgt * p[k] / 255.0f;
      }
    }
  }
  std::memcpy(out, acc, sizeof(acc));
}

struct Frame {
  int w, h;
  std::vector<float> rgb;
};

float edge(const ImVec2 &a, const ImVec2 &b, float px, float py) {
  return (b.x - a.x) * (py - a.y) - (b.y - a.y) * (px - a.x);
}

bool top_left(const ImVec2 &a, const ImVec2 &b) { return (a.y == b.y && b.x < a.x) || b.y < a.y; }

void triangle(Frame &f, ImDrawVert v0, ImDrawVert v1, ImDrawVert v2, const Texture *tex, ImVec4 clip, float s) {
  ImVec2 p0(v0.pos.x * s, v0.pos.y * s), p1(v1.pos.x * s, v1.pos.y * s), p2(v2.pos.x * s, v2.pos.y * s);
  float area = edge(p0, p1, p2.x, p2.y);
  if (area == 0) {
    return;
  }
  if (area < 0) {
    std::swap(p1, p2);
    std::swap(v1, v2);
    area = -area;
  }
  int x0 = std::max((int)std::floor(std::min({p0.x, p1.x, p2.x})), (int)(clip.x * s));
  int x1 = std::min((int)std::ceil(std::max({p0.x, p1.x, p2.x})), std::min(f.w, (int)std::ceil(clip.z * s)));
  int y0 = std::max((int)std::floor(std::min({p0.y, p1.y, p2.y})), (int)(clip.y * s));
  int y1 = std::min((int)std::ceil(std::max({p0.y, p1.y, p2.y})), std::min(f.h, (int)std::ceil(clip.w * s)));
  x0 = std::max(x0, 0);
  y0 = std::max(y0, 0);
  bool tl0 = top_left(p1, p2), tl1 = top_left(p2, p0), tl2 = top_left(p0, p1);
  ImVec4 c0 = ImGui::ColorConvertU32ToFloat4(v0.col), c1 = ImGui::ColorConvertU32ToFloat4(v1.col),
         c2 = ImGui::ColorConvertU32ToFloat4(v2.col);
  for (int y = y0; y < y1; ++y) {
    for (int x = x0; x < x1; ++x) {
      float px = x + 0.5f, py = y + 0.5f;
      float w0 = edge(p1, p2, px, py), w1 = edge(p2, p0, px, py), w2 = edge(p0, p1, px, py);
      if (w0 < 0 || w1 < 0 || w2 < 0 || (w0 == 0 && !tl0) || (w1 == 0 && !tl1) || (w2 == 0 && !tl2)) {
        continue;
      }
      w0 /= area;
      w1 /= area;
      w2 /= area;
      float col[4] = {c0.x * w0 + c1.x * w1 + c2.x * w2, c0.y * w0 + c1.y * w1 + c2.y * w2,
                      c0.z * w0 + c1.z * w1 + c2.z * w2, c0.w * w0 + c1.w * w1 + c2.w * w2};
      if (tex != nullptr) {
        float t[4];
        sample(*tex, v0.uv.x * w0 + v1.uv.x * w1 + v2.uv.x * w2, v0.uv.y * w0 + v1.uv.y * w1 + v2.uv.y * w2, t);
        for (int k = 0; k < 4; ++k) {
          col[k] *= t[k];
        }
      }
      float *d = &f.rgb[(y * f.w + x) * 3];
      for (int k = 0; k < 3; ++k) {
        d[k] = d[k] * (1 - col[3]) + col[k] * col[3];
      }
    }
  }
}

void rasterize(Frame &f, ImDrawData *data, float s) {
  for (int n = 0; n < data->CmdListsCount; ++n) {
    const ImDrawList *list = data->CmdLists[n];
    for (const ImDrawCmd &cmd : list->CmdBuffer) {
      if (cmd.UserCallback != nullptr) {
        continue;
      }
      size_t id = (size_t)cmd.GetTexID();
      const Texture *tex = id >= 1 && id <= textures.size() ? &textures[id - 1] : nullptr;
      for (unsigned int i = 0; i + 2 < cmd.ElemCount; i += 3) {
        const ImDrawIdx *idx = &list->IdxBuffer[cmd.IdxOffset + i];
        triangle(f, list->VtxBuffer[cmd.VtxOffset + idx[0]], list->VtxBuffer[cmd.VtxOffset + idx[1]],
                 list->VtxBuffer[cmd.VtxOffset + idx[2]], tex, cmd.ClipRect, s);
      }
    }
  }
}

class PreviewHost : public skies::launcher::Host {
public:
  void pick(const skies::launcher::Option &) override {}
  void open_folder(const std::string &) override {}
  void open_url(const std::string &) override {}
  std::string status(const skies::launcher::Option &option, const skies::launcher::Settings &settings,
                     bool *good) override {
    std::string id = option.id;
    if (id == "disc" && !settings.get(option).empty()) {
      /* A path naming Europe stands for the European disc, whose languages need no second disc. */
      bool europe = settings.get(option).find("(Europe)") != std::string::npos;
      skies::launcher::set_disc_european(europe);
      *good = true;
      return europe ? "Aboard: Skies of Arcadia Legends (Europe), GEAP8P." : "Aboard: Skies of Arcadia Legends (USA), GEAE8P.";
    }
    if ((id == "eu_disc" || id == "jp_disc") && !settings.get(option).empty()) {
      *good = true;
      return id == "eu_disc" ? "Aboard: the European disc opens." : "Aboard: the Japanese disc opens.";
    }
    if (id == "font") {
      *good = true;
      return settings.get(option).empty() || settings.get("font.use") == "off"
                 ? "Using the built-in font, a free look-alike from Dolphin. Nothing to do here."
                 : "Found in Dolphin's GC folder.";
    }
    return "";
  }
  std::string hint(const skies::launcher::Option &option, const skies::launcher::Settings &settings) override {
    return old_import && std::string(option.id) == "dreamcast_music" && !settings.get(option).empty() &&
                   !settings.on("gamecube_intro_music")
               ? skies::launcher::kOldOpeningHint
               : "";
  }
  unsigned shaders_queued() override { return queued; }
  skies::launcher::DiscImport import_state(skies::launcher::Import what) override {
    switch (what) {
    case skies::launcher::Import::European: return european;
    case skies::launcher::Import::Japanese: return japanese;
    case skies::launcher::Import::Textures: return textures;
    default: return music;
    }
  }
  void start_import(skies::launcher::Import, bool) override {}
  void cancel_import(skies::launcher::Import) override {}
  /* --controls: the Controls deck with Dolphin's keys and an Xbox controller (pad), with no
   * controller (none), with the B row listening for a key (listen), or with keys of the
   * player's own (own). */
  skies::launcher::ControlsView controls() override {
    static const char *const dolphin[] = {"X", "Z", "C", "S", "D", "Enter", "Q", "W", "Up arrow", "Down arrow",
                                          "Left arrow", "Right arrow", "T", "G", "F", "H", "I", "K", "J", "L"};
    static const char *const xbox[] = {"A", "B", "X", "Y", "Right shoulder", "Start", "Left trigger", "Right trigger",
                                       "Left stick", "Left stick", "Left stick", "Left stick", "D-pad up",
                                       "D-pad down", "D-pad left", "D-pad right", "Right stick", "Right stick",
                                       "Right stick", "Right stick"};
    skies::launcher::ControlsView view;
    view.layout = controls_state == "own" ? -1 : SKIES_LAYOUT_DOLPHIN;
    view.controller = controls_state == "none" ? "" : "Xbox Series X Controller";
    for (int control = 0; control < SKIES_CONTROL_COUNT; ++control) {
      skies::launcher::ControlRow row;
      row.key = dolphin[control];
      if (controls_state == "own" && control == SKIES_CONTROL_A) {
        row.key = "Space";
      }
      const bool takes_button =
          control < SKIES_CONTROL_L || (control >= SKIES_CONTROL_DPAD_UP && control <= SKIES_CONTROL_DPAD_RIGHT);
      row.button_settable = takes_button && !view.controller.empty();
      row.button = takes_button && view.controller.empty() ? "" : xbox[control];
      view.rows.push_back(row);
    }
    if (controls_state == "listen") {
      view.listening = SKIES_CONTROL_B;
    }
    return view;
  }
  std::string controls_state = "pad";
  unsigned queued = 0;
  bool old_import = false; /* --old-import 1: the soundtrack's folder is from before 1.4.2 */
  skies::launcher::DiscImport music, textures, european, japanese;
};

/* --import's states, with what a player would see in them. */
void set_import(skies::launcher::DiscImport *music, const std::string &state) {
  using Phase = skies::launcher::DiscImport::Phase;
  music->available = state != "missing";
  int done = 0, total = 0;
  if (std::sscanf(state.c_str(), "%d/%d", &done, &total) == 2) {
    music->phase = Phase::Running;
    music->done = done;
    music->total = total;
    music->song = "m0367_0";
    music->seconds = 30.0 * done;
  } else if (state == "found" || state == "done" || state == "failed") {
    music->discs = {"/Users/captain/Games/Dreamcast/Skies of Arcadia (USA) (Disc 1).chd",
                    "/Users/captain/Games/Dreamcast/Skies of Arcadia (USA) (Disc 2).chd"};
    if (state == "done") {
      music->phase = Phase::Done;
      music->message = "The Dreamcast soundtrack is aboard: 105 songs from your discs.";
    } else if (state == "failed") {
      music->phase = Phase::Failed;
      music->message = "no Skies of Arcadia sound driver on this disc (BONITO.DRV and ARESNEW.MLT): is it the "
                       "Dreamcast Skies of Arcadia?";
    }
  }
}

} // namespace

int main(int argc, char **argv) {
  if (argc < 9) {
    std::fprintf(stderr, "usage: see the comment at the top of preview.cpp\n");
    return 2;
  }
  std::string out = argv[1];
  int width = std::atoi(argv[2]), height = std::atoi(argv[3]);
  float scale = (float)std::atof(argv[4]);
  std::string assets = argv[5];
  Texture logo;
  logo.rgba = read_file(argv[6]);
  logo.w = std::atoi(argv[7]);
  logo.h = std::atoi(argv[8]);

  /* handheld=1: the launcher as a handheld lays it out (a Steam Deck, Android), decided
   * before the options are first read. */
  for (int i = 9; i + 1 < argc; i += 2) {
    if (std::string(argv[i]) == "--handheld") {
      skies::launcher::set_handheld(std::atoi(argv[i + 1]) != 0);
    } else if (std::string(argv[i]) == "--android") {
      skies::launcher::set_android(std::atoi(argv[i + 1]) != 0);
    }
  }

  skies::launcher::State state;
  PreviewHost host;
  double time = 4.0;
  float hover_x = -1, hover_y = -1;
  float wheel = 0.0f; /* --wheel N: the mouse wheel turned N notches down over the hover point */
  for (int i = 9; i + 1 < argc; i += 2) {
    std::string flag = argv[i], value = argv[i + 1];
    if (flag == "--deck") {
      state.deck = std::atoi(value.c_str());
    } else if (flag == "--time") {
      time = std::atof(value.c_str());
    } else if (flag == "--settings") {
      state.settings.load(value);
    } else if (flag == "--base") {
      std::istringstream words(value);
      std::string word;
      while (words >> word) {
        state.base.args.push_back(word);
      }
    } else if (flag == "--hover") {
      std::sscanf(value.c_str(), "%f,%f", &hover_x, &hover_y);
    } else if (flag == "--wheel") {
      wheel = (float)std::atof(value.c_str());
    } else if (flag == "--mods") {
      std::istringstream names(value);
      std::string name;
      while (std::getline(names, name, ',')) {
        bool off = name[0] == '_';
        state.mods.push_back({off ? name.substr(1) : name, !off});
      }
    } else if (flag == "--scenes") {
      for (char reached : value) {
        if (reached != ',') {
          state.scenes_reached.push_back(reached == '1');
        }
      }
    } else if (flag == "--shaders") {
      host.queued = (unsigned)std::atoi(value.c_str());
    } else if (flag == "--sail") {
      state.sail_time = time - std::atof(value.c_str());
    } else if (flag == "--ui") {
      skies::launcher::set_ui_scale((float)std::atof(value.c_str()));
    } else if (flag == "--import") {
      set_import(&host.music, value);
    } else if (flag == "--old-import") {
      host.old_import = std::atoi(value.c_str()) != 0;
    } else if (flag == "--texture-import") {
      set_import(&host.textures, value);
      host.textures.song = "Reading the Dreamcast discs";
      if (value == "done") {
        host.textures.message = "The Dreamcast's textures are aboard: 30 originals and 3998 in full size, from your "
                                "discs.";
      }
    } else if (flag == "--disc-import") {
      /* The Japanese disc's: offered (found), N/1000 done, or done. */
      set_import(&host.japanese, value);
      host.japanese.available = value == "found";
      host.european.available = true;
      if (value == "done") {
        host.japanese.message = "Imported and checked: 2312 files, 321 MB. The game no longer reads the original image, "
                                "so you can move it off this device. Keep a copy: a later version may need to import "
                                "again.";
      }
    } else if (flag == "--controls") {
      host.controls_state = value;
    } else if (flag == "--touch-edit") {
      /* Arrange the touch controls, open on the style's own layout. */
      skies::touch::Style style = skies::touch::kGameCube;
      skies::touch::parse_style(value.c_str(), &style);
      state.settings.set("touch_style", value);
      state.touch_layout = skies::touch::defaults(style);
      state.touch_editing = true;
    } else if (flag == "--touch-select") {
      state.touch_editor.selected = std::atoi(value.c_str());
    } else if (flag == "--version") {
      state.version = value;
    } else if (flag == "--whats-new") {
      std::vector<unsigned char> text = read_file(value);
      state.whats_new.assign(text.begin(), text.end());
    }
  }
  state.scripts_folder = "~/Library/Application Support/Skies Eternal/scripts";

  ImGui::CreateContext();
  ImGuiIO &io = ImGui::GetIO();
  io.IniFilename = nullptr;
  io.DisplaySize = ImVec2((float)width, (float)height);
  io.DisplayFramebufferScale = ImVec2(scale, scale);
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
  io.Fonts->AddFontDefault();
  std::vector<unsigned char> medium = read_file(assets + "/Fredoka-Medium.ttf");
  std::vector<unsigned char> semibold = read_file(assets + "/Fredoka-SemiBold.ttf");
  std::vector<unsigned char> fell = read_file(assets + "/IMFellEnglishSC-Regular.ttf");
  skies::launcher::Fonts fonts = skies::launcher::add_fonts(
      io.Fonts, {medium.data(), medium.size(), semibold.data(), semibold.size(), fell.data(), fell.size()}, scale);
  Texture atlas;
  unsigned char *pixels = nullptr;
  io.Fonts->GetTexDataAsRGBA32(&pixels, &atlas.w, &atlas.h);
  atlas.rgba.assign(pixels, pixels + atlas.w * atlas.h * 4);
  textures.push_back(atlas);
  io.Fonts->SetTexID((ImTextureID)1);
  textures.push_back(logo);
  state.logo = (ImTextureID)2;
  state.logo_width = (float)logo.w;
  state.logo_height = (float)logo.h;
  skies::launcher::apply_style(ImGui::GetStyle());
  state.focus_sail = false;

  /* Settle the layout and the toggles' slide over a second of frames, ending at `time`. */
  const int settle = 60;
  for (int frame = 0; frame <= settle; ++frame) {
    io.DeltaTime = 1.0f / 60.0f;
    state.time = time - (settle - frame) / 60.0;
    if (hover_x >= 0) {
      io.AddMousePosEvent(hover_x, hover_y);
      if (wheel != 0.0f && frame >= 2 && frame < 12) {
        io.AddMouseWheelEvent(0.0f, -wheel / 10.0f); /* spread over ten frames */
      }
    }
    ImGui::NewFrame();
    skies::launcher::draw(state, host, fonts);
    ImGui::Render();
  }

  Frame f{(int)(width * scale), (int)(height * scale), {}};
  f.rgb.assign((size_t)f.w * f.h * 3, 0.0f);
  rasterize(f, ImGui::GetDrawData(), scale);
  std::vector<unsigned char> bytes((size_t)f.w * f.h * 4);
  for (size_t i = 0; i < (size_t)f.w * f.h; ++i) {
    for (int k = 0; k < 3; ++k) {
      bytes[i * 4 + k] = (unsigned char)std::clamp((int)std::lround(f.rgb[i * 3 + k] * 255.0f), 0, 255);
    }
    bytes[i * 4 + 3] = 255;
  }
  std::ofstream file(out, std::ios::binary);
  file.write((const char *)bytes.data(), (std::streamsize)bytes.size());
  ImGui::DestroyContext();
  return 0;
}
