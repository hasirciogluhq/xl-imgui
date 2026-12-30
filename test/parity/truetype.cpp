// stb_truetype as Dear ImGui compiles it, on fixed fonts. truetype.xl does the same with this library; the output of
// both must be the same, byte for byte. With paths as arguments, those fonts are dumped instead.

#include "imgui.h"
#include "imgui_internal.h"

#include <stdio.h>
#include <stdlib.h>

// imgui_draw.cpp includes stb_rect_pack first; imstb_truetype.h takes its types from it.
#include "imstb_rectpack.h"

#define STBTT_malloc(x,u)   ((void)(u), IM_ALLOC(x))
#define STBTT_free(x,u)     ((void)(u), IM_FREE(x))
#define STBTT_assert(x)     do { IM_ASSERT(x); } while(0)
#define STBTT_fmod(x,y)     ImFmod(x,y)
#define STBTT_sqrt(x)       ImSqrt(x)
#define STBTT_pow(x,y)      ImPow(x,y)
#define STBTT_fabs(x)       ImFabs(x)
#define STBTT_ifloor(x)     ((int)ImFloor(x))
#define STBTT_iceil(x)      ((int)ImCeil(x))
#define STBTT_strlen(x)     ImStrlen(x)
#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#include "imstb_truetype.h"

static unsigned int bits(float f) { unsigned int u; memcpy(&u, &f, 4); return u; }

static unsigned int fnv(unsigned int h, unsigned int v)
{
    for (int i = 0; i < 4; i++)
        h = (h ^ ((v >> (8 * i)) & 255)) * 16777619u;
    return h;
}

static unsigned int hashBytes(const unsigned char* p, int n)
{
    unsigned int h = 2166136261u;
    for (int i = 0; i < n; i++)
        h = (h ^ p[i]) * 16777619u;
    return h;
}

static const float HEIGHTS[5] = { 8.0f, 13.0f, 16.5f, 40.0f, 100.0f };

struct Variant { int oversampleX, oversampleY; float shiftX, shiftY; };
static const Variant VARIANTS[6] = {
    { 1, 1, 0.0f, 0.0f }, { 2, 1, 0.0f, 0.0f }, { 3, 1, 0.333f, 0.0f },
    { 2, 2, 0.5f, 0.25f }, { 5, 4, -0.3f, 0.7f }, { 8, 8, 0.0f, 0.0f },
};

static const int CODEPOINTS[30] = {
    32, 33, 37, 38, 48, 64, 65, 66, 77, 87, 103, 105, 106, 123, 126,
    160, 197, 199, 233, 241, 252, 937, 1046, 8230, 8364, 9731, 19968, 57344, 65533, 1114111,
};

// Renders as ImGui does: a clear bitmap of the box plus the margin of the filter.
static unsigned int render(const stbtt_fontinfo* info, int glyph, float scale, const Variant& v, bool print)
{
    float scaleX = scale * v.oversampleX;
    float scaleY = scale * v.oversampleY;
    int x0, y0, x1, y1;
    stbtt_GetGlyphBitmapBoxSubpixel(info, glyph, scaleX, scaleY, v.shiftX, v.shiftY, &x0, &y0, &x1, &y1);
    int w = x1 - x0 + v.oversampleX - 1;
    int h = y1 - y0 + v.oversampleY - 1;
    unsigned int hash = 0;
    float subX = 0.0f, subY = 0.0f;
    if (x0 != x1 && y0 != y1)
    {
        unsigned char* pixels = (unsigned char*)calloc((size_t)w * h, 1);
        stbtt_MakeGlyphBitmapSubpixelPrefilter(info, pixels, w, h, w, scaleX, scaleY, v.shiftX, v.shiftY,
            v.oversampleX, v.oversampleY, &subX, &subY, glyph);
        hash = hashBytes(pixels, w * h);
        free(pixels);
    }
    if (print)
        printf(" box %d %d %d %d size %d %d hash %08x sub %08x %08x\n", x0, y0, x1, y1, w, h, hash, bits(subX), bits(subY));
    return fnv(fnv(fnv(fnv(fnv(hash, x0), y0), x1), y1), bits(subX) ^ bits(subY));
}

// A bitmap smaller than the box of the glyph, and one larger, with a stride of its own.
static unsigned int renderClipped(const stbtt_fontinfo* info, int glyph, float scale)
{
    int x0, y0, x1, y1;
    stbtt_GetGlyphBitmapBox(info, glyph, scale, scale, &x0, &y0, &x1, &y1);
    unsigned int hash = 0;
    const int sizes[3][2] = { { (x1 - x0) / 2, (y1 - y0) / 2 }, { x1 - x0 - 1, y1 - y0 - 2 }, { x1 - x0 + 3, y1 - y0 + 2 } };
    for (int i = 0; i < 3; i++)
    {
        int w = sizes[i][0], h = sizes[i][1];
        if (w <= 0 || h <= 0)
            continue;
        int stride = w + 5;
        unsigned char* pixels = (unsigned char*)calloc((size_t)stride * h, 1);
        stbtt_MakeGlyphBitmapSubpixel(info, pixels, w, h, stride, scale, scale, 0.0f, 0.0f, glyph);
        hash = fnv(hash, hashBytes(pixels, stride * h));
        free(pixels);
    }
    return hash;
}

// Every glyph, in chunks of 64.
static void sweep(const stbtt_fontinfo* info)
{
    int count = info->numGlyphs == 0xffff ? 20 : info->numGlyphs;
    float small = stbtt_ScaleForPixelHeight(info, 13.0f);
    float large = stbtt_ScaleForPixelHeight(info, 71.0f);
    for (int first = 0; first < count; first += 64)
    {
        unsigned int metrics = 0, shape = 0, box = 0, bitmap = 0, clipped = 0;
        for (int g = first; g < first + 64 && g < count; g++)
        {
            int advance, lsb;
            stbtt_GetGlyphHMetrics(info, g, &advance, &lsb);
            metrics = fnv(fnv(metrics, advance), lsb);

            stbtt_vertex* vertices = NULL;
            int n = stbtt_GetGlyphShape(info, g, &vertices);
            shape = fnv(shape, n);
            for (int i = 0; i < n; i++)
            {
                const stbtt_vertex& v = vertices[i];
                shape = fnv(fnv(fnv(fnv(fnv(shape, v.type), v.x), v.y), v.cx), v.cy);
                if (v.type == STBTT_vcubic)
                    shape = fnv(fnv(shape, v.cx1), v.cy1);
            }
            stbtt_FreeShape(info, vertices);

            int x0, y0, x1, y1;
            stbtt_GetGlyphBitmapBox(info, g, small, small, &x0, &y0, &x1, &y1);
            box = fnv(fnv(fnv(fnv(box, x0), y0), x1), y1);
            stbtt_GetGlyphBitmapBoxSubpixel(info, g, large, small, -0.7f, 0.45f, &x0, &y0, &x1, &y1);
            box = fnv(fnv(fnv(fnv(box, x0), y0), x1), y1);

            bitmap = fnv(bitmap, render(info, g, small, VARIANTS[0], false));
            bitmap = fnv(bitmap, render(info, g, large, VARIANTS[1], false));
            clipped = fnv(clipped, renderClipped(info, g, large));
        }
        printf("glyphs %d metrics %08x shape %08x box %08x bitmap %08x clipped %08x\n", first, metrics, shape, box, bitmap, clipped);
    }
}

static void characterMap(const stbtt_fontinfo* info)
{
    unsigned int hash = 0;
    int mapped = 0;
    for (int c = 0; c < 0x30000; c++)
    {
        int g = stbtt_FindGlyphIndex(info, c);
        hash = fnv(hash, g);
        mapped += g != 0;
    }
    printf("cmap mapped %d hash %08x\n", mapped, hash);
}

static bool dump(const char* path, const char* name, bool samples)
{
    FILE* f = fopen(path, "rb");
    if (!f)
        return false;
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    unsigned char* data = (unsigned char*)malloc(size);
    if (fread(data, 1, size, f) != (size_t)size)
        return false;
    fclose(f);

    for (int index = 0; ; index++)
    {
        int offset = stbtt_GetFontOffsetForIndex(data, index);
        printf("font %s %d offset %d\n", name, index, offset);
        if (offset < 0)
            break;
        stbtt_fontinfo info;
        memset(&info, 0, sizeof(info));
        if (!stbtt_InitFont(&info, data, offset))
        {
            printf("refused\n");
            continue;
        }
        int ascent, descent, lineGap;
        stbtt_GetFontVMetrics(&info, &ascent, &descent, &lineGap);
        printf("glyphs %d vmetrics %d %d %d\n", info.numGlyphs, ascent, descent, lineGap);
        for (int i = 0; i < 5; i++)
            printf("scale %08x\n", bits(stbtt_ScaleForPixelHeight(&info, HEIGHTS[i])));
        characterMap(&info);
        sweep(&info);
        if (!samples)
            continue;
        for (int c = 0; c < 30; c++)
        {
            int g = stbtt_FindGlyphIndex(&info, CODEPOINTS[c]);
            int advance, lsb;
            stbtt_GetGlyphHMetrics(&info, g, &advance, &lsb);
            printf("char %d glyph %d advance %d lsb %d\n", CODEPOINTS[c], g, advance, lsb);
            for (int h = 0; h < 5; h++)
                for (int v = 0; v < 6; v++)
                {
                    printf("%d %d %d", CODEPOINTS[c], h, v);
                    render(&info, g, stbtt_ScaleForPixelHeight(&info, HEIGHTS[h]), VARIANTS[v], true);
                }
        }
    }
    free(data);
    return true;
}

int main(int argc, char** argv)
{
    if (argc > 1)
    {
        for (int i = 1; i < argc; i++)
            if (!dump(argv[i], argv[i], true))
                return 1;
        return 0;
    }
    if (!dump("test/parity/fonts/ProggyClean.ttf", "ProggyClean", true))
        return 1;
    if (!dump("test/parity/fonts/Roboto-Medium.ttf", "Roboto-Medium", true))
        return 1;
    if (!dump("test/parity/fonts/synthetic.ttc", "synthetic", false))
        return 1;
    return 0;
}
