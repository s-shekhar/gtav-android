// Host-side preview of the menu look: the real menu_style.cpp / trainer_menu.cpp / trainer.cpp with Dear ImGui, the
// draw lists rasterized in software to a PPM. Not part of the game build.
//   usage: preview <width> <height> <phone 0|1> <page settings|trainer> <out.ppm>
#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "menu_style.h"
#include "trainer_menu.h"

namespace ms = gtav::native::menu_style;

struct Image {
  int w, h;
  std::vector<float> rgb;  // 3 floats per pixel
};

static void Fill(Image& img) {  // a stand-in for the game picture: dusk sky over a street
  for (int y = 0; y < img.h; ++y)
    for (int x = 0; x < img.w; ++x) {
      const float t = float(y) / img.h;
      float* p = &img.rgb[3 * (size_t(y) * img.w + x)];
      const bool street = t > 0.62f;
      p[0] = street ? 0.20f + 0.05f * std::sin(x * 0.02f) : 0.95f - 0.5f * t;
      p[1] = street ? 0.21f : 0.62f - 0.3f * t;
      p[2] = street ? 0.23f : 0.45f + 0.2f * t;
    }
}

static void Raster(Image& img, ImDrawData* dd, ImTextureData* tex) {
  for (int n = 0; n < dd->CmdListsCount; ++n) {
    const ImDrawList* list = dd->CmdLists[n];
    for (const ImDrawCmd& cmd : list->CmdBuffer) {
      const int cx0 = std::max(0, int(cmd.ClipRect.x)), cy0 = std::max(0, int(cmd.ClipRect.y));
      const int cx1 = std::min(img.w, int(std::ceil(cmd.ClipRect.z))), cy1 = std::min(img.h, int(std::ceil(cmd.ClipRect.w)));
      for (unsigned i = 0; i + 2 < cmd.ElemCount; i += 3) {
        const ImDrawIdx* idx = &list->IdxBuffer[cmd.IdxOffset + i];
        const ImDrawVert v[3] = {list->VtxBuffer[cmd.VtxOffset + idx[0]], list->VtxBuffer[cmd.VtxOffset + idx[1]],
                                 list->VtxBuffer[cmd.VtxOffset + idx[2]]};
        const float minx = std::min({v[0].pos.x, v[1].pos.x, v[2].pos.x}), maxx = std::max({v[0].pos.x, v[1].pos.x, v[2].pos.x});
        const float miny = std::min({v[0].pos.y, v[1].pos.y, v[2].pos.y}), maxy = std::max({v[0].pos.y, v[1].pos.y, v[2].pos.y});
        const float area = (v[1].pos.x - v[0].pos.x) * (v[2].pos.y - v[0].pos.y) - (v[2].pos.x - v[0].pos.x) * (v[1].pos.y - v[0].pos.y);
        if (std::fabs(area) < 1e-6f) continue;
        for (int y = std::max(cy0, int(std::floor(miny))); y < std::min(cy1, int(std::ceil(maxy)) + 1); ++y)
          for (int x = std::max(cx0, int(std::floor(minx))); x < std::min(cx1, int(std::ceil(maxx)) + 1); ++x) {
            const float px = x + 0.5f, py = y + 0.5f;
            float w0 = ((v[1].pos.x - px) * (v[2].pos.y - py) - (v[2].pos.x - px) * (v[1].pos.y - py)) / area;
            float w1 = ((v[2].pos.x - px) * (v[0].pos.y - py) - (v[0].pos.x - px) * (v[2].pos.y - py)) / area;
            float w2 = 1.0f - w0 - w1;
            if (w0 < 0 || w1 < 0 || w2 < 0) continue;
            const float u = w0 * v[0].uv.x + w1 * v[1].uv.x + w2 * v[2].uv.x;
            const float vv = w0 * v[0].uv.y + w1 * v[1].uv.y + w2 * v[2].uv.y;
            const int tx = std::clamp(int(u * tex->Width), 0, tex->Width - 1), ty = std::clamp(int(vv * tex->Height), 0, tex->Height - 1);
            const unsigned char* tp = static_cast<const unsigned char*>(tex->GetPixelsAt(tx, ty));
            float col[4];
            for (int k = 0; k < 4; ++k) {
              const float a = ((v[0].col >> (8 * k)) & 255) * w0 + ((v[1].col >> (8 * k)) & 255) * w1 + ((v[2].col >> (8 * k)) & 255) * w2;
              col[k] = a / 255.0f * (tp[k] / 255.0f);
            }
            float* dst = &img.rgb[3 * (size_t(y) * img.w + x)];
            for (int k = 0; k < 3; ++k) dst[k] = dst[k] * (1.0f - col[3]) + col[k] * col[3];
          }
      }
    }
  }
}

int main(int argc, char** argv) {
  if (argc < 6) return 2;
  const int W = std::atoi(argv[1]), H = std::atoi(argv[2]);
  const bool phone = std::atoi(argv[3]) != 0;
  const bool trainer = std::string(argv[4]) == "trainer";

  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGuiIO& io = ImGui::GetIO();
  io.IniFilename = nullptr;
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
  float scale = std::max(1.0f, float(H) / 720.0f);
  if (phone) scale *= 1.6f;
  if (argc > 6) scale = float(std::atof(argv[6]));  // a fixed scale, for a taller virtual screen
  ms::LoadFont(io, 15.0f * scale);
  ms::ApplyTheme(scale, phone);
  unsigned char* pixels;
  int fw, fh;
  io.Fonts->GetTexDataAsRGBA32(&pixels, &fw, &fh);
  io.DisplaySize = ImVec2(float(W), float(H));
  io.DeltaTime = 1.0f / 60.0f;

  for (int frame = 0; frame < 3; ++frame) {  // a few frames: layout settles
    ImGui::NewFrame();
    bool open = true;
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse;
    if (phone) {
      const float top = H * 0.16f;
      ImGui::SetNextWindowPos(ImVec2(W * 0.5f, top), ImGuiCond_Always, ImVec2(0.5f, 0.0f));
      ImGui::SetNextWindowSizeConstraints(ImVec2(0, 0), ImVec2(float(W), H - top - 4.0f * scale));
      ImGui::SetNextWindowSize(ImVec2(std::min(W * 0.94f, 800.0f * scale), 0.0f), ImGuiCond_Always);
      flags |= ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize;
    } else {
      ImGui::SetNextWindowPos(ImVec2(40.0f * scale, 40.0f * scale), ImGuiCond_Always);
      ImGui::SetNextWindowSize(ImVec2(trainer ? 760.0f * scale : 520.0f * scale, 0.0f), ImGuiCond_Always);
    }
    if (ImGui::Begin(phone ? "Menu###menu" : (trainer ? "Trainer (RB + R3 / B to close)###menu" : "Settings (F1 / Esc / B to close)###menu"),
                     &open, flags)) {
      if (argc > 7)  // every section open
        for (const char* name : {"Player", "Money", "Time and weather", "Wanted level", "Teleport", "Vehicles"})
          ImGui::GetStateStorage()->SetInt(ImGui::GetID(name), 1);
      if (ms::PageTab("Settings", !trainer)) {}
      ImGui::SameLine();
      if (ms::PageTab("Trainer", trainer)) {}
      ImGui::SameLine();
      ImGui::AlignTextToFramePadding();
      ImGui::TextDisabled("%u fps  (%.1f ms)", 60u, 16.7);
      if (phone) {
        const float close_w = 110.0f * scale;
        ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - close_w);
        ImGui::Button("Close", ImVec2(close_w, 0.0f));
      }
      ImGui::Separator();
      if (trainer) {
        gtav::native::trainer_menu::DrawContents(scale);
      } else {  // stand-in rows: the look of the settings page, not its contents
        bool a = true, b = false;
        ImGui::Columns(phone ? 2 : 1, "p", false);
        if (ImGui::CollapsingHeader("Picture", ImGuiTreeNodeFlags_DefaultOpen)) {
          ms::ToggleRow("Widescreen", &a);
          ms::ToggleRow("Bigger crosshair", &b);
          ms::ToggleRow("Xbox 360 TV look", &a);
          ms::ToggleRow("FPS counter", &b);
          float v = 0.8125f;
          ImGui::TextUnformatted("Render scale");
          ImGui::SetNextItemWidth(-FLT_MIN);
          ImGui::SliderFloat("##rs", &v, 0.5f, 1.5f, "%.4f");
          int c = 1;
          ImGui::TextUnformatted("Upscaler");
          ImGui::SetNextItemWidth(-FLT_MIN);
          ImGui::Combo("##up", &c, "Bilinear\0Snapdragon GSR 1\0");
        }
        ImGui::NextColumn();
        if (ImGui::CollapsingHeader("Performance", ImGuiTreeNodeFlags_DefaultOpen)) {
          ms::ToggleRow("VSync", &a);
          ms::ToggleRow("Per-pixel sun shadows", &a);
          ms::ToggleRow("Touch controls", &b);
          ImGui::Button("Best image", ImVec2(-FLT_MIN, 0));
          ImGui::Button("Max performance", ImVec2(-FLT_MIN, 0));
        }
        ImGui::Columns(1);
      }
      ImGui::TextDisabled("Controller: D-pad + A to select, B to close.");
    }
    ImGui::End();
    ImGui::Render();
    if (frame == 2) {
      Image img{W, H, std::vector<float>(size_t(W) * H * 3)};
      Fill(img);
      Raster(img, ImGui::GetDrawData(), io.Fonts->TexData);
      std::vector<unsigned char> out(img.rgb.size());
      for (size_t i = 0; i < out.size(); ++i) out[i] = (unsigned char)std::clamp(int(img.rgb[i] * 255.0f + 0.5f), 0, 255);
      FILE* f = std::fopen(argv[5], "wb");
      std::fprintf(f, "P6\n%d %d\n255\n", W, H);
      std::fwrite(out.data(), 1, out.size(), f);
      std::fclose(f);
    }
  }
  return 0;
}
