// The reference side of the font and text parity test: the scenarios of text.xl, run by Dear ImGui itself, without a
// context. It reads the fonts of test/parity/fonts/, so it runs from the root of the project.

#include <cfloat>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "imgui.h"
#include "imgui_internal.h"

const char* ImGui_GetDefaultCompressedFontDataProggyClean(int* out_size);

static unsigned bits(float f) { unsigned u; memcpy(&u, &f, 4); return u; }

struct Hash
{
    unsigned h = 2166136261u;
    void Bytes(const void* data, size_t n) { const unsigned char* p = (const unsigned char*)data; for (size_t i = 0; i < n; i++) h = (h ^ p[i]) * 16777619u; }
    void U32(unsigned v) { Bytes(&v, 4); }
    void F32(float v) { U32(bits(v)); }
};

static const char* FONT_ROBOTO = "test/parity/fonts/Roboto-Medium.ttf";
static const char* FONT_PROGGY = "test/parity/fonts/ProggyClean.ttf";

struct Scene
{
    ImDrawListSharedData Shared;
    ImFontAtlas Atlas;
    ImDrawList List;
    int Frame = 0;

    Scene() : List(&Shared)
    {
        Shared.InitialDrawFlags = ImDrawFlags_AAFill | ImDrawFlags_AALines;
        Shared.ClipRectFullscreen = ImVec4(-8192.0f, -8192.0f, 8192.0f, 8192.0f);
        ImFontAtlasAddDrawListSharedData(&Atlas, &Shared);
        Shared.FontAtlas = &Atlas;
        List._SetPixelDensity(1.0f);
    }
    ~Scene() { ImFontAtlasRemoveDrawListSharedData(&Atlas, &Shared); }

    void NewFrame(bool renderer_has_textures = true)
    {
        ImFontAtlasUpdateNewFrame(&Atlas, ++Frame, renderer_has_textures);
        List._ResetForNewFrame();
        List.PushTexture(Atlas.TexRef);
        List.PushClipRect(ImVec2(0, 0), ImVec2(1280, 800));
    }

    // What a renderer does with the requests.
    void Render()
    {
        for (ImTextureData* tex : Atlas.TexList)
        {
            if (tex->Status == ImTextureStatus_WantCreate) { tex->SetTexID((ImTextureID)(tex->UniqueID + 100)); tex->SetStatus(ImTextureStatus_OK); }
            else if (tex->Status == ImTextureStatus_WantUpdates) { tex->SetStatus(ImTextureStatus_OK); }
            else if (tex->Status == ImTextureStatus_WantDestroy && tex->UnusedFrames > 0) { tex->SetTexID(ImTextureID_Invalid); tex->SetStatus(ImTextureStatus_Destroyed); }
        }
    }
};

static void DumpList(const char* name, const ImDrawList& list)
{
    printf("list %s cmds %d vtx %d idx %d\n", name, list.CmdBuffer.Size, list.VtxBuffer.Size, list.IdxBuffer.Size);
    for (const ImDrawCmd& c : list.CmdBuffer)
        printf("cmd %08x %08x %08x %08x %u %u %u tex %d\n", bits(c.ClipRect.x), bits(c.ClipRect.y), bits(c.ClipRect.z), bits(c.ClipRect.w),
            c.VtxOffset, c.IdxOffset, c.ElemCount, c.TexRef._TexData ? c.TexRef._TexData->UniqueID : (int)c.TexRef._TexID);
    if (list.VtxBuffer.Size <= 48)
    {
        for (const ImDrawVert& v : list.VtxBuffer)
            printf("vtx %08x %08x %08x %08x %08x\n", bits(v.pos.x), bits(v.pos.y), bits(v.uv.x), bits(v.uv.y), v.col);
    }
    else
    {
        for (int first = 0; first < list.VtxBuffer.Size; first += 64)
        {
            Hash h;
            int n = ImMin(64, list.VtxBuffer.Size - first);
            h.Bytes(list.VtxBuffer.Data + first, n * sizeof(ImDrawVert));
            printf("vtxs %d %08x\n", first, h.h);
        }
    }
    if (list.IdxBuffer.Size <= 36)
    {
        for (ImDrawIdx i : list.IdxBuffer)
            printf("idx %u\n", i);
    }
    else
    {
        Hash h;
        h.Bytes(list.IdxBuffer.Data, list.IdxBuffer.Size * sizeof(ImDrawIdx));
        printf("idxs %08x\n", h.h);
    }
}

static void DumpAtlas(const char* name, ImFontAtlas& atlas)
{
    printf("atlas %s fonts %d sources %d built %d colors %d scale %08x %08x white %08x %08x textures %d\n", name, atlas.Fonts.Size, atlas.Sources.Size,
        atlas.TexIsBuilt, atlas.TexPixelsUseColors, bits(atlas.TexUvScale.x), bits(atlas.TexUvScale.y), bits(atlas.TexUvWhitePixel.x), bits(atlas.TexUvWhitePixel.y), atlas.TexList.Size);
    for (ImTextureData* t : atlas.TexList)
    {
        Hash pixels;
        if (t->Pixels)
            pixels.Bytes(t->Pixels, t->GetSizeInBytes());
        printf("tex %d status %d %dx%d format %d unused %d destroy %d current %d used %d %d %d %d update %d %d %d %d pixels %d %08x\n", t->UniqueID, t->Status, t->Width, t->Height, t->Format,
            t->UnusedFrames, t->WantDestroyNextFrame, t == atlas.TexData, t->UsedRect.x, t->UsedRect.y, t->UsedRect.w, t->UsedRect.h,
            t->UpdateRect.x, t->UpdateRect.y, t->UpdateRect.w, t->UpdateRect.h, t->Pixels != NULL, pixels.h);
        if (t->Updates.Size > 0 && t->Pixels)
        {
            Hash h;
            for (const ImTextureRect& r : t->Updates)
            {
                h.U32(r.x); h.U32(r.y); h.U32(r.w); h.U32(r.h);
                for (int y = 0; y < r.h; y++)
                    h.Bytes(t->GetPixelsAt(r.x, r.y + y), r.w * t->BytesPerPixel);
            }
            printf("updates %d %08x\n", t->Updates.Size, h.h);
        }
    }
    ImFontAtlasBuilder* b = atlas.Builder;
    if (b == NULL)
        return;
    Hash rects, index, lines, corners;
    for (const ImTextureRect& r : b->Rects) { rects.U32(r.x); rects.U32(r.y); rects.U32(r.w); rects.U32(r.h); }
    for (const ImFontAtlasRectEntry& e : b->RectsIndex) { index.U32(e.TargetIndex); index.U32(e.Generation); index.U32(e.IsUsed); }
    for (const ImVec4& v : b->TexUvLines) { lines.F32(v.x); lines.F32(v.y); lines.F32(v.z); lines.F32(v.w); }
    for (const ImVec4& v : b->TexUvCorners) { corners.F32(v.x); corners.F32(v.y); corners.F32(v.z); corners.F32(v.w); }
    printf("builder packed %d %d discarded %d %d max %d %d bounds %d %d rects %d %08x index %d %08x free %d lines %08x corners %08x ids %d %d %d pool %d discarded %d\n",
        b->RectsPackedCount, b->RectsPackedSurface, b->RectsDiscardedCount, b->RectsDiscardedSurface, b->MaxRectSize.x, b->MaxRectSize.y, b->MaxRectBounds.x, b->MaxRectBounds.y,
        b->Rects.Size, rects.h, b->RectsIndex.Size, index.h, b->RectsIndexFreeListStart, lines.h, corners.h, b->PackIdMouseCursors, b->PackIdLinesTexData, b->PackIdCornersTexData,
        b->BakedPool.Size, b->BakedDiscardedCount);
}

static void HashGlyph(Hash& h, const ImFontGlyph& g)
{
    h.U32(g.Codepoint); h.U32(g.Visible); h.U32(g.Colored); h.U32(g.SourceIdx); h.F32(g.AdvanceX);
    h.F32(g.X0); h.F32(g.Y0); h.F32(g.X1); h.F32(g.Y1); h.F32(g.U0); h.F32(g.V0); h.F32(g.U1); h.F32(g.V1); h.U32(g.PackId);
}

static void DumpBaked(ImFontBaked* b)
{
    Hash advance, lookup;
    for (float a : b->IndexAdvanceX) advance.F32(a);
    for (ImU16 i : b->IndexLookup) lookup.U32(i);
    printf("baked %08x density %08x ascent %08x descent %08x id %08x fallback %d %08x surface %u destroy %d used %d glyphs %d index %d %08x %08x\n",
        bits(b->Size), bits(b->RasterizerDensity), bits(b->Ascent), bits(b->Descent), b->BakedId, b->FallbackGlyphIndex, bits(b->FallbackAdvanceX),
        (unsigned)b->MetricsTotalSurface, (int)b->WantDestroy, b->LastUsedFrame, b->Glyphs.Size, b->IndexLookup.Size, advance.h, lookup.h);
    if (b->Glyphs.Size <= 12)
    {
        for (const ImFontGlyph& g : b->Glyphs)
            printf("glyph %u %d %d %u %08x %08x %08x %08x %08x %08x %08x %08x %08x %d\n", (unsigned)g.Codepoint, (int)g.Visible, (int)g.Colored, (unsigned)g.SourceIdx,
                bits(g.AdvanceX), bits(g.X0), bits(g.Y0), bits(g.X1), bits(g.Y1), bits(g.U0), bits(g.V0), bits(g.U1), bits(g.V1), g.PackId);
    }
    else
    {
        for (int first = 0; first < b->Glyphs.Size; first += 32)
        {
            Hash h;
            for (int i = first; i < b->Glyphs.Size && i < first + 32; i++)
                HashGlyph(h, b->Glyphs[i]);
            printf("glyphs %d %08x\n", first, h.h);
        }
    }
}

static void DumpFonts(ImFontAtlas& atlas)
{
    for (ImFont* f : atlas.Fonts)
        printf("font %u flags %d legacy %08x density %08x fallback %u ellipsis %u auto %d used %d sources %d name %s\n", f->FontId, f->Flags, bits(f->LegacySize),
            bits(f->CurrentRasterizerDensity), f->FallbackChar, f->EllipsisChar, f->EllipsisAutoBake, f->Used8kPagesMap[0], f->Sources.Size, f->GetDebugName());
    if (atlas.Builder)
        for (int n = 0; n < atlas.Builder->BakedPool.Size; n++)
            DumpBaked(&atlas.Builder->BakedPool[n]);
}

static void Measure(ImFont* font, float size, float max_width, float wrap_width, const char* text)
{
    const char* remaining = NULL;
    ImVec2 s = font->CalcTextSizeA(size, max_width, wrap_width, text, NULL, &remaining);
    printf("size %08x %08x %d\n", bits(s.x), bits(s.y), (int)(remaining - text));
}

static const char* HELLO = "Hello, World! 0123 (){}[] <=> ~^_|";
static const char* LATIN = "Latin-1: \xc3\xa0\xc3\xa9\xc3\xae\xc3\xb5\xc3\xbc \xc3\x84\xc3\x96 \xc2\xa3\xc2\xa5\xc2\xa9\xc2\xae\xc3\x97\xc3\xb7";
static const char* ODD = "missing: \xe4\xb8\xad \xf0\x9f\x98\x80 \x80 \xff \xc3 tab\there\r\nnext\n\nlast \xed\xa0\x80 \xc0\xaf end\xe2\x80";
static const char* PANGRAM = "The quick brown fox jumps over the lazy dog. 0123456789 AV To We \xc3\x80\xc3\x89 \xe2\x80\xa6 \xe2\x82\xac";
static const char* PARAGRAPH = "Word wrapping: aaa bbb, ccc,ddd. eee   fff. ggg! 3.14 and 2,5; \"quoted\"?Yes.\n"
    "Supercalifragilisticexpialidocious_and_more_without_blanks   trailing   \n\n"
    "\tTabbed\tline.\r\nCJK\xe3\x80\x80space\xe3\x80\x81punct\xe3\x80\x82 end\xe3\x80\x8f|.x.1.y";

static void SceneBitmap()
{
    Scene s;
    ImFont* font = s.Atlas.AddFontDefaultBitmap();
    s.Shared.FontSize = 13.0f;
    s.NewFrame();
    s.List.AddText(ImVec2(10, 20), IM_COL32(255, 255, 255, 255), "Hi!");
    DumpList("bitmap-first", s.List);
    DumpAtlas("bitmap-first", s.Atlas);
    DumpFonts(s.Atlas);
    s.List.AddText(ImVec2(10, 40), IM_COL32(255, 255, 0, 255), HELLO);
    s.List.AddText(font, 26.0f, ImVec2(10.7f, 60.3f), IM_COL32(0, 255, 255, 200), LATIN);
    s.List.AddText(font, 13.0f, ImVec2(10.0f, 100.0f), IM_COL32(255, 0, 255, 255), ODD);
    s.List.AddText(font, 0.0f, ImVec2(300.0f, 100.0f), IM_COL32(9, 9, 9, 0), "invisible");
    s.List.AddText(font, 0.0f, ImVec2(300.0f, 120.0f), IM_COL32(9, 9, 9, 255), "");
    s.List.AddText(NULL, 0.0f, ImVec2(300.0f, 140.0f), IM_COL32(9, 9, 9, 255), "default font and size");
    DumpList("bitmap", s.List);
    DumpAtlas("bitmap", s.Atlas);
    DumpFonts(s.Atlas);
    Measure(font, 13.0f, FLT_MAX, 0.0f, HELLO);
    Measure(font, 26.0f, FLT_MAX, 0.0f, LATIN);
    Measure(font, 13.0f, 57.0f, 0.0f, HELLO);
    Measure(font, 13.0f, FLT_MAX, 0.0f, ODD);
    Measure(font, 13.0f, FLT_MAX, 0.0f, "");
    Measure(font, 13.0f, FLT_MAX, 0.0f, "a\n");
    Measure(font, 13.0f, 0.0f, 0.0f, "abc");
    s.Render();

    s.NewFrame();
    ImVec4 clip(12.5f, 22.0f, 40.0f, 31.0f);
    font->RenderChar(&s.List, 13.0f, ImVec2(10.0f, 20.0f), IM_COL32(1, 2, 3, 255), 'W');
    font->RenderChar(&s.List, 26.0f, ImVec2(10.5f, 20.5f), IM_COL32(1, 2, 3, 255), 'g', &clip);
    font->RenderChar(&s.List, 13.0f, ImVec2(100.0f, 20.0f), IM_COL32(1, 2, 3, 255), 'W', &clip);
    font->RenderChar(&s.List, 13.0f, ImVec2(10.0f, 200.0f), IM_COL32(1, 2, 3, 255), 'W', &clip);
    font->RenderChar(&s.List, 13.0f, ImVec2(10.0f, 20.0f), IM_COL32(1, 2, 3, 255), ' ');
    s.List.Flags |= ImDrawFlags_TextNoPixelSnap;
    font->RenderChar(&s.List, 13.0f, ImVec2(10.25f, 20.75f), IM_COL32(1, 2, 3, 255), 'A');
    s.List.AddText(ImVec2(10.25f, 40.75f), IM_COL32(1, 2, 3, 255), "no snap");
    DumpList("bitmap-chars", s.List);
    DumpAtlas("bitmap-frame2", s.Atlas);
    s.Render();
    s.NewFrame();
    DumpAtlas("bitmap-frame3", s.Atlas);
}

static void SceneVector()
{
    Scene s;
    ImFont* font = s.Atlas.AddFontDefault();
    s.Shared.FontSize = 13.0f;
    s.NewFrame();
    const float sizes[] = { 13.0f, 16.0f, 20.4f, 33.0f, 40.0f, 64.0f, 7.0f };
    float y = 4.0f;
    for (float size : sizes)
    {
        s.List.AddText(font, size, ImVec2(5.3f, y), IM_COL32(200, 200, 200, 255), PANGRAM);
        y += size;
        Measure(font, size, FLT_MAX, 0.0f, PANGRAM);
    }
    DumpList("vector", s.List);
    DumpAtlas("vector", s.Atlas);
    DumpFonts(s.Atlas);
}

static void SceneFiles()
{
    Scene s;
    ImFont* roboto = s.Atlas.AddFontFromFileTTF(FONT_ROBOTO, 16.0f);

    static const ImWchar exclude[] = { 'A', 'C', 0x00C0, 0x00FF, 0 };
    ImFontConfig merge;
    merge.MergeMode = true;
    merge.GlyphExcludeRanges = exclude;
    merge.GlyphOffset = ImVec2(1.5f, 2.25f);
    merge.GlyphMinAdvanceX = 9.0f;
    merge.GlyphMaxAdvanceX = 14.0f;
    merge.GlyphExtraAdvanceX = 0.5f;
    merge.PixelSnapH = true;
    s.Atlas.AddFontFromFileTTF(FONT_PROGGY, 13.0f, &merge);

    ImFontConfig cfg;
    cfg.OversampleH = 3;
    cfg.OversampleV = 2;
    cfg.RasterizerMultiply = 1.6f;
    cfg.RasterizerDensity = 2.0f;
    cfg.ExtraSizeScale = 1.2f;
    ImStrncpy(cfg.Name, "big", sizeof(cfg.Name));
    ImFont* big = s.Atlas.AddFontFromFileTTF(FONT_ROBOTO, 32.5f, &cfg);

    // Without a fallback character in the source: the glyph is made.
    static const ImWchar no_fallback[] = { '?', '?', 0xFFFD, 0xFFFD, 0 };
    ImFontConfig bare;
    bare.GlyphExcludeRanges = no_fallback;
    ImFont* plain = s.Atlas.AddFontFromFileTTF(FONT_ROBOTO, 15.0f, &bare);

    s.Shared.FontSize = 16.0f;
    s.NewFrame();
    s.List.AddText(roboto, 16.0f, ImVec2(3, 3), IM_COL32_WHITE, PANGRAM);
    s.List.AddText(roboto, 16.0f, ImVec2(3, 23), IM_COL32_WHITE, "ABCD abcd \xc3\x80\xc3\xa9 \xc2\x85 \xef\xbc\x8e \xe4\xb8\xad?!");
    s.List.AddText(big, 32.5f, ImVec2(3, 43), IM_COL32_WHITE, PANGRAM);
    s.List.AddText(plain, 15.0f, ImVec2(3, 80), IM_COL32_WHITE, "no \xe4\xb8\xad fallback ? here");
    DumpList("files", s.List);
    DumpAtlas("files", s.Atlas);
    DumpFonts(s.Atlas);
    Measure(roboto, 16.0f, FLT_MAX, 0.0f, "ABCD abcd \xc3\x80\xc3\xa9");
    Measure(big, 32.5f, FLT_MAX, 0.0f, PANGRAM);
    Measure(plain, 15.0f, FLT_MAX, 0.0f, "no \xe4\xb8\xad fallback ?");
    s.Render();

    // Remapping, queries, locked sizes and another density.
    s.NewFrame();
    roboto->AddRemapCodepoint('#', '@');
    roboto->AddRemapCodepointToGlyphIndex('$', 0, 40);
    roboto->AddRemapCodepointToGlyphIndex('%', -1, 50);
    roboto->AddRemapCodepoint(0x4E00, 'm');
    printf("in %d %d %d %d %d\n", roboto->IsGlyphInFont('#'), roboto->IsGlyphInFont('$'), roboto->IsGlyphInFont('%'), roboto->IsGlyphInFont(0x4E00), roboto->IsGlyphInFont(0x4E01));
    printf("unused %d %d %d\n", roboto->IsGlyphRangeUnused(0, 255), roboto->IsGlyphRangeUnused(0x8000, 0x9FFF), roboto->IsGlyphRangeUnused(0xE000, 0xFFFF));
    s.List.AddText(roboto, 17.0f, ImVec2(3, 3), IM_COL32_WHITE, "#$% \xe4\xb8\x80 #$%");
    DumpList("remap", s.List);
    ImFontBaked* baked = roboto->GetFontBaked(17.0f);
    printf("loaded %d %d %d\n", baked->IsGlyphLoaded('#'), baked->IsGlyphLoaded('q'), baked->IsGlyphLoaded(0x4E01));
    printf("advance %08x %08x %08x\n", bits(baked->GetCharAdvance('q')), bits(baked->GetCharAdvance(0x4E01)), bits(baked->GetCharAdvance('#')));
    printf("nofallback %d %d\n", baked->FindGlyphNoFallback(0x4E01) != NULL, baked->FindGlyphNoFallback('z') != NULL);
    roboto->Flags |= ImFontFlags_LockBakedSizes;
    const float asked[] = { 8.0f, 16.0f, 16.6f, 25.0f, 90.0f };
    for (float size : asked)
        printf("closest %08x %08x\n", bits(size), bits(roboto->GetFontBaked(size)->Size));
    printf("density %08x\n", bits(roboto->GetFontBaked(16.0f, 2.0f)->RasterizerDensity));
    big->Flags |= ImFontFlags_NoLoadGlyphs;
    s.List.AddText(big, 20.0f, ImVec2(3, 100), IM_COL32_WHITE, "no glyphs");
    DumpList("locked", s.List);
    DumpAtlas("locked", s.Atlas);
    DumpFonts(s.Atlas);
}

static void SceneWrap()
{
    Scene s;
    ImFont* roboto = s.Atlas.AddFontFromFileTTF(FONT_ROBOTO, 18.0f);
    ImFont* proggy = s.Atlas.AddFontDefaultBitmap();
    s.Shared.FontSize = 18.0f;
    s.NewFrame();
    const float widths[] = { 1.0f, 20.0f, 33.0f, 60.0f, 100.0f, 237.5f, 2000.0f };
    const char* end = PARAGRAPH + strlen(PARAGRAPH);
    ImFont* fonts[] = { roboto, proggy };
    for (ImFont* font : fonts)
        for (float width : widths)
        {
            float size = font == roboto ? 18.0f : 13.0f;
            // Every line.
            printf("wrap %08x", bits(width));
            for (const char* p = PARAGRAPH; p < end;)
            {
                const char* eol = font->CalcWordWrapPosition(size, p, end, width);
                printf(" %d", (int)(eol - PARAGRAPH));
                p = ImTextCalcWordWrapNextLineStart(eol, end, 0);
            }
            printf("\nkeep");
            for (const char* p = PARAGRAPH; p < end;)
            {
                const char* eol = ImFontCalcWordWrapPositionEx(font, size, p, end, width, ImDrawTextFlags_WrapKeepBlanks);
                printf(" %d", (int)(eol - PARAGRAPH));
                p = ImTextCalcWordWrapNextLineStart(eol, end, ImDrawTextFlags_WrapKeepBlanks);
            }
            printf("\n");
            Measure(font, size, FLT_MAX, width, PARAGRAPH);
            const ImDrawTextFlags flags[] = { ImDrawTextFlags_WrapKeepBlanks, ImDrawTextFlags_StopOnNewLine };
            for (ImDrawTextFlags f : flags)
            {
                const char* remaining = NULL;
                ImVec2 offset;
                ImVec2 r = ImFontCalcTextSizeEx(font, size, FLT_MAX, width, PARAGRAPH, PARAGRAPH + 90, end, &remaining, &offset, f);
                printf("ex %08x %08x %d %08x %08x\n", bits(r.x), bits(r.y), (int)(remaining - PARAGRAPH), bits(offset.x), bits(offset.y));
            }
        }
    s.List.AddText(roboto, 18.0f, ImVec2(5, 5), IM_COL32_WHITE, PARAGRAPH, NULL, 100.0f);
    s.List.AddText(proggy, 13.0f, ImVec2(205, 5), IM_COL32_WHITE, PARAGRAPH, NULL, 60.0f);
    s.List.AddText(roboto, 27.0f, ImVec2(405, 5), IM_COL32_WHITE, PARAGRAPH, NULL, 237.5f);
    roboto->RenderText(&s.List, 18.0f, ImVec2(5, 400), IM_COL32_WHITE, ImVec4(0, 0, 640, 800), PARAGRAPH, NULL, 120.0f, ImDrawTextFlags_WrapKeepBlanks);
    DumpList("wrap", s.List);
    DumpAtlas("wrap", s.Atlas);
    DumpFonts(s.Atlas);
}

static void SceneClip()
{
    Scene s;
    ImFont* roboto = s.Atlas.AddFontFromFileTTF(FONT_ROBOTO, 14.0f);
    s.Shared.FontSize = 14.0f;
    s.NewFrame();
    static char lines[40000];
    int len = 0;
    for (int i = 0; i < 700; i++)
        len += snprintf(lines + len, sizeof(lines) - len, "line %d of the long text, %d\n", i, i * 7919);

    s.List.PushClipRect(ImVec2(20, 30), ImVec2(120, 75), true);
    s.List.AddText(ImVec2(5, 2), IM_COL32_WHITE, PARAGRAPH);
    s.List.AddText(ImVec2(5, -40), IM_COL32_WHITE, PARAGRAPH);
    s.List.AddText(roboto, 14.0f, ImVec2(5, -100), IM_COL32_WHITE, PARAGRAPH, NULL, 90.0f);
    s.List.AddText(ImVec2(5, 76), IM_COL32_WHITE, "below the clip rectangle");
    s.List.AddText(ImVec2(500, 40), IM_COL32_WHITE, "right of the clip rectangle");
    s.List.AddText(ImVec2(5, -5000), IM_COL32_WHITE, lines);
    s.List.PopClipRect();
    DumpList("clip", s.List);

    const ImVec4 fine[] = { ImVec4(20.5f, 33.25f, 119.0f, 71.5f), ImVec4(0, 0, 40, 20), ImVec4(100, 50, 90, 40) };
    for (const ImVec4& rect : fine)
    {
        s.List.AddText(roboto, 21.0f, ImVec2(12, 27), IM_COL32_WHITE, PARAGRAPH, NULL, 0.0f, &rect);
        s.List.AddText(roboto, 21.0f, ImVec2(12, 27), IM_COL32_WHITE, PARAGRAPH, NULL, 70.0f, &rect);
    }
    DumpList("fine-clip", s.List);

    // Above 10000 bytes the last visible line is found first.
    s.NewFrame();
    s.List.AddText(ImVec2(5, -3000), IM_COL32_WHITE, lines);
    s.List.AddText(ImVec2(5, 700), IM_COL32_WHITE, lines);
    DumpList("long", s.List);
    DumpAtlas("long", s.Atlas);
}

static void SceneGrowth()
{
    Scene s;
    s.Atlas.TexMinWidth = 256;
    ImFont* roboto = s.Atlas.AddFontFromFileTTF(FONT_ROBOTO, 13.0f);
    s.Shared.FontSize = 13.0f;
    DumpAtlas("growth-0", s.Atlas);
    const float sizes[] = { 13.0f, 18.0f, 24.0f, 32.0f, 48.0f, 70.0f, 96.0f, 20.0f, 27.0f };
    char name[32];
    for (int i = 0; i < 9; i++)
    {
        s.NewFrame();
        s.List.AddText(ImVec2(1, 1), IM_COL32_WHITE, "before");
        // The glyphs are not loaded: the texture grows while the text is drawn.
        s.List.AddText(roboto, sizes[i], ImVec2(3, 30), IM_COL32_WHITE, PANGRAM);
        s.List.AddText(ImVec2(1, 500), IM_COL32_WHITE, "after");
        snprintf(name, sizeof(name), "growth-%d", i + 1);
        DumpList(name, s.List);
        DumpAtlas(name, s.Atlas);
        s.Render();
    }
    DumpFonts(s.Atlas);

    // Above 128 pixels the measure loads advances only.
    s.NewFrame();
    Measure(roboto, 200.0f, FLT_MAX, 0.0f, "Measure only: AVgj");
    DumpFonts(s.Atlas);
    DumpAtlas("advance-only", s.Atlas);
    s.List.AddText(roboto, 200.0f, ImVec2(0, 0), IM_COL32_WHITE, "AV");
    roboto->GetFontBaked(30.0f)->LoadNoRenderOnLayout = true;
    Measure(roboto, 30.0f, FLT_MAX, 0.0f, "quiet");
    s.List.AddText(roboto, 30.0f, ImVec2(0, 300), IM_COL32_WHITE, "quiet");
    DumpList("big", s.List);
    DumpAtlas("big", s.Atlas);
    DumpFonts(s.Atlas);
    s.Render();

    // Old sizes are dropped, the rest is packed again.
    for (int i = 0; i < 3; i++)
    {
        s.NewFrame();
        s.List.AddText(roboto, 13.0f, ImVec2(1, 1), IM_COL32_WHITE, "still used");
        s.Render();
    }
    s.Atlas.CompactCache();
    s.List.AddText(roboto, 13.0f, ImVec2(1, 20), IM_COL32_WHITE, "after compact");
    DumpList("compact", s.List);
    DumpAtlas("compact", s.Atlas);
    DumpFonts(s.Atlas);
    s.Render();
    for (int i = 0; i < 2; i++)
    {
        s.NewFrame();
        s.List.AddText(roboto, 13.0f, ImVec2(1, 1), IM_COL32_WHITE, "collected");
        DumpAtlas("compact-next", s.Atlas);
        DumpFonts(s.Atlas);
        s.Render();
    }
    s.Atlas.CompactCache();
    DumpAtlas("compact-again", s.Atlas);
}

static void SceneCustom()
{
    Scene s;
    ImFont* roboto = s.Atlas.AddFontFromFileTTF(FONT_ROBOTO, 15.0f);
    s.Shared.FontSize = 15.0f;
    s.NewFrame();
    s.Render();
    s.NewFrame();
    ImFontAtlasRectId ids[40];
    for (int i = 0; i < 40; i++)
    {
        ImFontAtlasRect r;
        ids[i] = s.Atlas.AddCustomRect(10 + i * 7 % 60, 5 + i * 13 % 40, &r);
        ImFontAtlasTextureBlockFill(s.Atlas.TexData, r.x, r.y, r.w, r.h, IM_COL32(i, 100, 200, 255));
    }
    DumpAtlas("custom", s.Atlas);
    for (int i = 0; i < 40; i += 3)
    {
        ImFontAtlasRect r;
        int found = s.Atlas.GetCustomRect(ids[i], &r);
        printf("rect %d %d %d %d %d %d %08x %08x %08x %08x\n", ids[i], found, r.x, r.y, r.w, r.h, bits(r.uv0.x), bits(r.uv0.y), bits(r.uv1.x), bits(r.uv1.y));
    }
    for (int i = 0; i < 40; i += 2)
        s.Atlas.RemoveCustomRect(ids[i]);
    printf("removed %d %d %d\n", s.Atlas.GetCustomRect(ids[0], NULL), s.Atlas.GetCustomRect(ids[1], NULL), s.Atlas.GetCustomRect(ImFontAtlasRectId_Invalid, NULL));
    for (int i = 0; i < 6; i++)
        printf("reused %d\n", s.Atlas.AddCustomRect(8, 8));
    DumpAtlas("custom-removed", s.Atlas);
    s.Atlas.CompactCache();
    DumpAtlas("custom-compact", s.Atlas);
    for (int i = 1; i < 40; i += 8)
    {
        ImFontAtlasRect r;
        int found = s.Atlas.GetCustomRect(ids[i], &r);
        printf("rect %d %d %d %d %d %d\n", ids[i], found, r.x, r.y, r.w, r.h);
    }
    for (int cursor = -1; cursor <= ImGuiMouseCursor_COUNT; cursor++)
    {
        ImVec2 offset, size, border[2], fill[2];
        int found = ImFontAtlasGetMouseCursorTexData(&s.Atlas, cursor, &offset, &size, border, fill);
        printf("cursor %d %d", cursor, found);
        if (found)
        {
            const ImVec2 values[] = { offset, size, border[0], border[1], fill[0], fill[1] };
            for (const ImVec2& v : values)
                printf(" %08x %08x", bits(v.x), bits(v.y));
        }
        printf("\n");
    }

    // A made ellipsis.
    s.Render();
    s.NewFrame();
    roboto->EllipsisChar = 0x0085;
    roboto->EllipsisAutoBake = true;
    s.List.AddText(roboto, 22.0f, ImVec2(3, 3), IM_COL32_WHITE, "wait\xc2\x85 and\xc2\x85");
    DumpList("ellipsis", s.List);
    DumpAtlas("ellipsis", s.Atlas);
    DumpFonts(s.Atlas);
    s.Render();

    // A repack into a texture that is too small is undone, and the atlas grows instead.
    s.NewFrame();
    ImFontAtlasTextureRepack(&s.Atlas, 128, 64);
    s.List.AddText(ImVec2(3, 3), IM_COL32_WHITE, "undone");
    DumpList("undone", s.List);
    DumpAtlas("undone", s.Atlas);
    DumpFonts(s.Atlas);
    s.Render();

    // With much discarded, room is made by packing again at the same size.
    s.NewFrame();
    ImFontAtlasRectId big_ids[64];
    for (int i = 0; i < 64; i++)
    {
        big_ids[i] = s.Atlas.AddCustomRect(100, 30);
        if (i % 3 != 0)
            s.Atlas.RemoveCustomRect(big_ids[i]);
    }
    printf("big %d %d %d\n", big_ids[0], big_ids[1], big_ids[63]);
    s.List.AddText(ImVec2(3, 3), IM_COL32_WHITE, "packed again");
    DumpList("packed-again", s.List);
    DumpAtlas("packed-again", s.Atlas);
    DumpFonts(s.Atlas);
}

static void SceneFormats()
{
    for (int variant = 0; variant < 3; variant++)
    {
        Scene s;
        if (variant != 1)
            s.Atlas.TexDesiredFormat = ImTextureFormat_Alpha8;
        if (variant != 0)
        {
            s.Atlas.Flags = ImFontAtlasFlags_NoMouseCursors | ImFontAtlasFlags_NoBakedLines | ImFontAtlasFlags_NoBakedRoundCorners;
            s.Atlas.TexGlyphPadding = 0;
        }
        ImFontConfig cfg;
        cfg.RasterizerMultiply = 0.6f;
        ImFont* font = s.Atlas.AddFontFromFileTTF(FONT_ROBOTO, 19.0f, &cfg);
        s.Shared.FontSize = 19.0f;
        s.NewFrame();
        s.List.AddText(ImVec2(3, 3), IM_COL32_WHITE, PANGRAM);
        DumpList("format", s.List);
        DumpAtlas("format", s.Atlas);
        s.Render();
        s.NewFrame();
        ImFontAtlasTextureRepack(&s.Atlas, 512, 256);
        font->EllipsisChar = 0x0085;
        font->EllipsisAutoBake = true;
        s.List.AddText(font, 30.0f, ImVec2(3, 3), IM_COL32_WHITE, "x\xc2\x85y");
        DumpList("format-repacked", s.List);
        DumpAtlas("format-repacked", s.Atlas);
        DumpFonts(s.Atlas);
    }
}

// The encoder of binary_to_compressed_c -base85.
static void Encode85(const unsigned char* data, int size, ImVector<char>& out)
{
    for (int i = 0; i < size; i += 4)
    {
        unsigned char chunk[4] = { 0, 0, 0, 0 };
        memcpy(chunk, data + i, ImMin(4, size - i));
        unsigned int d = chunk[0] | (chunk[1] << 8) | (chunk[2] << 16) | ((unsigned int)chunk[3] << 24);
        for (int n = 0; n < 5; n++, d /= 85)
        {
            unsigned int x = (d % 85) + 35;
            out.push_back((char)(x >= '\\' ? x + 1 : x));
        }
    }
    out.push_back(0);
}

static void SceneLifecycle()
{
    Scene s;
    int size = 0;
    const char* compressed = ImGui_GetDefaultCompressedFontDataProggyClean(&size);
    ImVector<char> base85;
    Encode85((const unsigned char*)compressed, size, base85);
    ImFont* first = s.Atlas.AddFontFromMemoryCompressedBase85TTF(base85.Data, 13.0f);
    ImFont* second = s.Atlas.AddFontFromFileTTF(FONT_ROBOTO, 17.0f);
    s.Shared.FontSize = 13.0f;
    s.NewFrame();
    s.List.AddText(ImVec2(3, 3), IM_COL32_WHITE, "base85");
    s.List.AddText(second, 17.0f, ImVec2(3, 23), IM_COL32_WHITE, "second");
    DumpList("base85", s.List);
    DumpAtlas("base85", s.Atlas);
    DumpFonts(s.Atlas);
    s.Render();

    s.NewFrame();
    s.Atlas.RemoveFont(first);
    printf("current %d\n", s.Shared.Font == second);
    s.List.AddText(ImVec2(3, 3), IM_COL32_WHITE, "removed the first");
    DumpList("removed", s.List);
    DumpAtlas("removed", s.Atlas);
    DumpFonts(s.Atlas);
    s.Render();

    s.NewFrame();
    s.Atlas.ClearFonts();
    printf("cleared %d %d %08x\n", s.Shared.Font == NULL, s.Atlas.Fonts.Size, bits(s.Shared.FontSize));
    DumpAtlas("cleared-fonts", s.Atlas);
    ImFont* third = s.Atlas.AddFontDefaultVector();
    s.Shared.FontSize = 13.0f;
    s.List.AddText(third, 13.0f, ImVec2(3, 3), IM_COL32_WHITE, "added again");
    DumpList("added-again", s.List);
    DumpAtlas("added-again", s.Atlas);
    DumpFonts(s.Atlas);
    s.Render();

    s.Atlas.Clear();
    DumpAtlas("clear", s.Atlas);
    ImFontAtlasBuildMain(&s.Atlas);     // with the default font
    s.NewFrame();
    s.Shared.FontSize = 13.0f;          // ClearFonts() cleared it
    s.List.AddText(ImVec2(3, 3), IM_COL32_WHITE, "rebuilt");
    DumpList("rebuilt", s.List);
    DumpAtlas("rebuilt", s.Atlas);
    DumpFonts(s.Atlas);
    s.Render();

    ImFontAtlasBuildClear(&s.Atlas);
    DumpAtlas("build-clear", s.Atlas);
    DumpFonts(s.Atlas);
}

// A renderer without texture support: everything is loaded at once.
static void SceneLegacy()
{
    Scene s;
    s.Atlas.AddFontDefaultBitmap();
    static const ImWchar ranges[] = { 0x0020, 0x007F, 0x0400, 0x045F, 0 };
    s.Atlas.AddFontFromFileTTF(FONT_ROBOTO, 20.0f, NULL, ranges);
    ImFontAtlasBuildMain(&s.Atlas);
    s.Shared.FontSize = 13.0f;
    DumpAtlas("legacy", s.Atlas);
    DumpFonts(s.Atlas);
    s.Render();
    s.NewFrame(false);
    s.List.AddText(s.Atlas.Fonts[1], 20.0f, ImVec2(3, 3), IM_COL32_WHITE, "\xd0\x9f\xd1\x80\xd0\xb8\xd0\xb2\xd0\xb5\xd1\x82, legacy");
    DumpList("legacy", s.List);
    DumpAtlas("legacy-frame", s.Atlas);
}

static void Ranges(const char* name, const ImWchar* ranges)
{
    Hash h;
    int n = 0;
    for (; ranges[n]; n++)
        h.U32(ranges[n]);
    printf("ranges %s %d %08x\n", name, n, h.h);
}

static void SceneRanges()
{
    ImFontAtlas atlas;
    Ranges("default", atlas.GetGlyphRangesDefault());
    Ranges("greek", atlas.GetGlyphRangesGreek());
    Ranges("korean", atlas.GetGlyphRangesKorean());
    Ranges("japanese", atlas.GetGlyphRangesJapanese());
    Ranges("chinese-full", atlas.GetGlyphRangesChineseFull());
    Ranges("chinese-common", atlas.GetGlyphRangesChineseSimplifiedCommon());
    Ranges("cyrillic", atlas.GetGlyphRangesCyrillic());
    Ranges("thai", atlas.GetGlyphRangesThai());
    Ranges("vietnamese", atlas.GetGlyphRangesVietnamese());

    ImFontGlyphRangesBuilder builder;
    builder.AddText(PANGRAM);
    builder.AddText(ODD);
    builder.AddRanges(atlas.GetGlyphRangesThai());
    builder.AddChar(0xFFFF);
    ImVector<ImWchar> out;
    builder.BuildRanges(&out);
    printf("built");
    for (ImWchar c : out)
        printf(" %u", c);
    printf("\n");
}

int main()
{
    SceneBitmap();
    SceneVector();
    SceneFiles();
    SceneWrap();
    SceneClip();
    SceneGrowth();
    SceneCustom();
    SceneFormats();
    SceneLifecycle();
    SceneLegacy();
    SceneRanges();
    return 0;
}
