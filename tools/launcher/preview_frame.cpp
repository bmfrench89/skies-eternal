/* What the launcher's preview stands on (preview_frame.h). */

#include "preview_frame.h"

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

struct Key {
  const char *name;
  ImGuiKey key;
};
const Key kKeys[] = {{"tab", ImGuiKey_Tab},         {"shift", ImGuiMod_Shift},      {"up", ImGuiKey_UpArrow},
                     {"down", ImGuiKey_DownArrow},  {"left", ImGuiKey_LeftArrow},   {"right", ImGuiKey_RightArrow},
                     {"enter", ImGuiKey_Enter},     {"space", ImGuiKey_Space},      {"escape", ImGuiKey_Escape},
                     {"pad-a", ImGuiKey_GamepadFaceDown},   {"pad-up", ImGuiKey_GamepadDpadUp},
                     {"pad-down", ImGuiKey_GamepadDpadDown}, {"pad-left", ImGuiKey_GamepadDpadLeft},
                     {"pad-right", ImGuiKey_GamepadDpadRight}};

struct Act {
  int frame;
  std::string what, name;
  float x = 0.0f, y = 0.0f;
};

int window_width, window_height;
float window_scale;
std::vector<Act> script;

void add_bytes(uint64_t *hash, const void *data, size_t size) {
  const unsigned char *bytes = static_cast<const unsigned char *>(data);
  for (size_t i = 0; i < size; i += 8) {
    uint64_t word = 0;
    std::memcpy(&word, bytes + i, std::min<size_t>(8, size - i));
    *hash = (*hash ^ word) * 0x9e3779b97f4a7c15ull;
    *hash ^= *hash >> 32;
  }
}

} // namespace

void preview_open(int width, int height, float scale) {
  window_width = width;
  window_height = height;
  window_scale = scale;
  ImGui::CreateContext();
  ImGuiIO &io = ImGui::GetIO();
  io.IniFilename = nullptr;
  io.DisplaySize = ImVec2((float)width, (float)height);
  io.DisplayFramebufferScale = ImVec2(scale, scale);
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;
  io.BackendFlags |= ImGuiBackendFlags_HasGamepad;
  io.Fonts->AddFontDefault();
}

void preview_textures(const char *logo, int logo_width, int logo_height) {
  ImGuiIO &io = ImGui::GetIO();
  Texture atlas;
  unsigned char *pixels = nullptr;
  io.Fonts->GetTexDataAsRGBA32(&pixels, &atlas.w, &atlas.h);
  atlas.rgba.assign(pixels, pixels + atlas.w * atlas.h * 4);
  textures.push_back(atlas);
  io.Fonts->SetTexID((ImTextureID)1);
  textures.push_back({logo_width, logo_height, read_file(logo)});
}

void preview_script(const char *path) {
  std::ifstream file(path);
  std::string line;
  while (std::getline(file, line)) {
    std::istringstream words(line);
    Act act;
    words >> act.frame >> act.what;
    if (act.what == "key") {
      words >> act.name;
    }
    words >> act.x >> act.y;
    script.push_back(act);
  }
}

void preview_begin(int frame, float x, float y, float wheel) {
  ImGuiIO &io = ImGui::GetIO();
  io.DeltaTime = 1.0f / 60.0f;
  if (x >= 0) {
    io.AddMousePosEvent(x, y);
  }
  if (wheel != 0.0f) {
    io.AddMouseWheelEvent(0.0f, wheel);
  }
  for (const Act &act : script) {
    if (act.frame != frame) {
      continue;
    }
    if (act.what == "move") {
      io.AddMousePosEvent(act.x, act.y);
    } else if (act.what == "wheel") {
      io.AddMouseWheelEvent(0.0f, act.x);
    } else if (act.what == "mouse") {
      io.AddMouseButtonEvent(0, act.x != 0.0f);
    } else {
      const Key *key = std::find_if(std::begin(kKeys), std::end(kKeys), [&](const Key &k) { return act.name == k.name; });
      if (act.what != "key" || key == std::end(kKeys)) {
        std::fprintf(stderr, "preview: no such act in the script: %s %s\n", act.what.c_str(), act.name.c_str());
        std::exit(2);
      }
      io.AddKeyEvent(key->key, act.x != 0.0f);
    }
  }
  ImGui::NewFrame();
}

uint64_t preview_end() {
  ImGui::Render();
  uint64_t hash = 0xcbf29ce484222325ull;
  const ImDrawData *data = ImGui::GetDrawData();
  for (int n = 0; n < data->CmdListsCount; ++n) {
    const ImDrawList *list = data->CmdLists[n];
    add_bytes(&hash, list->VtxBuffer.Data, list->VtxBuffer.size_in_bytes());
    add_bytes(&hash, list->IdxBuffer.Data, list->IdxBuffer.size_in_bytes());
    for (const ImDrawCmd &cmd : list->CmdBuffer) {
      const uint64_t texture = (uint64_t)cmd.GetTexID();
      const unsigned int range[] = {cmd.VtxOffset, cmd.IdxOffset, cmd.ElemCount};
      add_bytes(&hash, &cmd.ClipRect, sizeof(cmd.ClipRect));
      add_bytes(&hash, &texture, sizeof(texture));
      add_bytes(&hash, range, sizeof(range));
    }
  }
  return hash;
}

void preview_write(const char *path) {
  Frame f{(int)(window_width * window_scale), (int)(window_height * window_scale), {}};
  f.rgb.assign((size_t)f.w * f.h * 3, 0.0f);
  rasterize(f, ImGui::GetDrawData(), window_scale);
  std::vector<unsigned char> bytes((size_t)f.w * f.h * 4);
  for (size_t i = 0; i < (size_t)f.w * f.h; ++i) {
    for (int k = 0; k < 3; ++k) {
      bytes[i * 4 + k] = (unsigned char)std::clamp((int)std::lround(f.rgb[i * 3 + k] * 255.0f), 0, 255);
    }
    bytes[i * 4 + 3] = 255;
  }
  std::ofstream file(path, std::ios::binary);
  file.write((const char *)bytes.data(), (std::streamsize)bytes.size());
}
