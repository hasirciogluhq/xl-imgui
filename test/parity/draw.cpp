// The reference side of the draw list parity test: the scene of draw.xl, drawn by Dear ImGui itself.

#include <cstdio>
#include <cstring>
#include "imgui.h"
#include "imgui_internal.h"

static unsigned bits(float f) { unsigned u; memcpy(&u, &f, 4); return u; }
static void Callback(const ImDrawList*, const ImDrawCmd*) {}

int main()
{
    ImDrawListSharedData shared;
    shared.InitialDrawFlags = ImDrawFlags_AAFill | ImDrawFlags_AALines;
    shared.ClipRectFullscreen = ImVec4(-8192.0f, -8192.0f, 8192.0f, 8192.0f);
    ImDrawList list(&shared);
    list._SetPixelDensity(1.0f);
    list._ResetForNewFrame();

    list.PushClipRect(ImVec2(0, 0), ImVec2(640, 400));
    list.AddRectFilled(ImVec2(40, 40), ImVec2(360, 260), IM_COL32(36, 36, 44, 255));
    list.AddRectFilledMultiColor(ImVec2(40, 40), ImVec2(360, 64), IM_COL32(41, 74, 122, 255), IM_COL32(66, 150, 250, 255),
        IM_COL32(66, 150, 250, 255), IM_COL32(41, 74, 122, 255));
    list.AddRectFilled(ImVec2(60.25f, 90.5f), ImVec2(220.75f, 130.1f), IM_COL32(66, 150, 250, 200));
    list.AddRectFilled(ImVec2(10, 10), ImVec2(10.5f, 30), IM_COL32(255, 255, 255, 255));
    list.AddTriangleFilled(ImVec2(430.5f, 60.5f), ImVec2(560.5f, 230.5f), ImVec2(400.5f, 200.5f), IM_COL32(150, 100, 230, 255));
    list.AddTriangleFilled(ImVec2(0, 0), ImVec2(300, 1), ImVec2(0, 2), IM_COL32(1, 2, 3, 255));    // sharp: bevels
    list.PushClipRect(ImVec2(60, 210), ImVec2(200, 245), true);
    list.AddRectFilled(ImVec2(40, 200), ImVec2(330, 300), IM_COL32(230, 90, 150, 255));
    list.PopClipRect();
    list.AddRectFilled(ImVec2(1, 1), ImVec2(5, 5), IM_COL32(9, 9, 9, 0));      // invisible: adds nothing
    list.Flags &= ~ImDrawFlags_AAFill;
    list.AddTriangleFilled(ImVec2(1.5f, 2.5f), ImVec2(30, 3), ImVec2(4, 40), IM_COL32(4, 5, 6, 255));
    // Textures and callbacks: where commands split and merge.
    list.PushTexture(ImTextureRef((ImTextureID)7));
    list.AddRectFilled(ImVec2(2, 2), ImVec2(8, 8), IM_COL32(1, 1, 1, 255));
    list.AddImage(ImTextureRef((ImTextureID)9), ImVec2(10, 10), ImVec2(50, 60), ImVec2(0, 0.25f), ImVec2(1, 0.75f), IM_COL32(255, 255, 255, 255));
    list.AddImage(ImTextureRef((ImTextureID)7), ImVec2(1, 1), ImVec2(3, 3), ImVec2(0, 0), ImVec2(1, 1), IM_COL32(255, 255, 255, 255));
    list.PushTexture(ImTextureRef((ImTextureID)8));
    list.PopTexture();
    list.AddRectFilled(ImVec2(2, 2), ImVec2(8, 8), IM_COL32(1, 1, 1, 255));
    list.AddCallback(Callback, NULL);
    list.PushClipRect(ImVec2(0, 0), ImVec2(9, 9));
    list.PopClipRect();
    list.AddRectFilled(ImVec2(2, 2), ImVec2(8, 8), IM_COL32(1, 1, 1, 255));
    list.PopTexture();
    list.AddCallback(Callback, NULL);
    list._PopUnusedDrawCmd();

    for (const ImDrawCmd& c : list.CmdBuffer)
        printf("cmd %08x %08x %08x %08x %u %u %u %u %d\n", bits(c.ClipRect.x), bits(c.ClipRect.y), bits(c.ClipRect.z),
            bits(c.ClipRect.w), c.VtxOffset, c.IdxOffset, c.ElemCount, (unsigned)c.GetTexID(), c.UserCallback != NULL);
    for (const ImDrawVert& v : list.VtxBuffer)
        printf("vtx %08x %08x %08x %08x %08x\n", bits(v.pos.x), bits(v.pos.y), bits(v.uv.x), bits(v.uv.y), v.col);
    for (ImDrawIdx i : list.IdxBuffer)
        printf("idx %u\n", i);
    return 0;
}
