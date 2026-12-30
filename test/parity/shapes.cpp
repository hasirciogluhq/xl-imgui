// The reference side of the shapes parity test: the scenes of shapes.xl, drawn by Dear ImGui itself, without a context.
// One line per scene, set of flags and pixel density: the counts and hashes of the commands, vertices and indices.
// With the name of a scene as argument it prints everything of that scene, to find a difference.

#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstring>
#include "imgui.h"
#include "imgui_internal.h"

static unsigned bits(float f) { unsigned u; memcpy(&u, &f, 4); return u; }

struct Hash
{
    unsigned h = 2166136261u;
    void Bytes(const void* data, size_t n) { const unsigned char* p = (const unsigned char*)data; for (size_t i = 0; i < n; i++) h = (h ^ p[i]) * 16777619u; }
    void U32(unsigned v) { Bytes(&v, 4); }
    void F32(float v) { U32(bits(v)); }
};

static void Callback(const ImDrawList*, const ImDrawCmd*) {}

static const ImU32 RED = IM_COL32(230, 60, 40, 255);
static const ImU32 GREEN = IM_COL32(40, 200, 90, 128);
static const ImU32 BLUE = IM_COL32(50, 100, 240, 255);
static const ImU32 FAINT = IM_COL32(9, 9, 9, 3);
static const ImU32 NONE = IM_COL32(9, 9, 9, 0);

static const float THICKNESS[] = { 1.0f, 0.5f, 0.001f, 0.006f, 1.3f, 2.0f, 3.0f, 4.0f, 4.5f, 7.25f, 30.6f, 31.0f, 40.0f };
static const ImDrawFlags LINE_FLAGS[] = {
    0, ImDrawFlags_CapSquare, ImDrawFlags_StrokeInside, ImDrawFlags_StrokeCenter, ImDrawFlags_StrokeCenterBiased,
    ImDrawFlags_StrokeOutside, ImDrawFlags_StrokeLegacy, ImDrawFlags_AALineEnds, ImDrawFlags_JoinMiter,
    ImDrawFlags_CapSquare | ImDrawFlags_AALineEnds,
};

//-----------------------------------------------------------------------------

static void Lines(ImDrawList& l)
{
    const ImVec2 ends[] = { ImVec2(90.0f, 63.5f), ImVec2(120.0f, 20.0f), ImVec2(20.0f, 130.0f), ImVec2(20.0f, 20.0f), ImVec2(3.25f, 1.75f) };
    for (ImDrawFlags f : LINE_FLAGS)
        for (float t : THICKNESS)
            for (int e = 0; e < 5; e++)
                l.AddLine(ImVec2(20.0f, 20.0f), ends[e], (e & 1) ? GREEN : RED, t, f);
    l.AddLine(ImVec2(1, 1), ImVec2(9, 9), NONE, 3.0f);
}

static void LinesHV(ImDrawList& l)
{
    const float coords[] = { 10.0f, 10.5f, 33.0f, 7.25f };
    for (ImDrawFlags f : LINE_FLAGS)
        for (float t : THICKNESS)
            for (int i = 0; i < 4; i++)
            {
                l.AddLineH(coords[i], coords[i] + 64.0f, coords[(i + 1) & 3], RED, t, f);
                l.AddLineV(coords[i], coords[(i + 1) & 3], coords[(i + 1) & 3] + 48.0f, GREEN, t, f);
            }
    l.AddLineH(1, 9, 1, NONE, 3.0f);
    l.AddLineV(1, 1, 9, NONE, 3.0f);
}

static const ImVec2 ZIGZAG[] = { ImVec2(10, 10), ImVec2(60, 12), ImVec2(14, 20), ImVec2(80, 90), ImVec2(81, 30), ImVec2(200.5f, 40.25f) };
static const ImVec2 STAR[] = { ImVec2(100, 10), ImVec2(108, 90), ImVec2(190, 100), ImVec2(108, 110), ImVec2(100, 190), ImVec2(92, 110), ImVec2(10, 100), ImVec2(92, 90) };
static const ImVec2 ODD[] = { ImVec2(10, 10), ImVec2(10, 10), ImVec2(40, 10), ImVec2(70, 10), ImVec2(50, 10), ImVec2(50, 10.001f), ImVec2(50, 40) };

static void Polylines(ImDrawList& l)
{
    const ImDrawFlags flags[] = {
        0, ImDrawFlags_Closed, ImDrawFlags_Closed | ImDrawFlags_JoinMiter, ImDrawFlags_JoinMiter, ImDrawFlags_CapSquare,
        ImDrawFlags_Closed | ImDrawFlags_StrokeInside, ImDrawFlags_Closed | ImDrawFlags_StrokeOutside,
        ImDrawFlags_StrokeCenterBiased, ImDrawFlags_Closed | ImDrawFlags_StrokeLegacy, ImDrawFlags_AALineEnds,
    };
    const float thickness[] = { 1.0f, 0.4f, 2.0f, 5.5f, 24.0f, 36.0f };
    for (ImDrawFlags f : flags)
        for (float t : thickness)
        {
            l.AddPolyline(ZIGZAG, 6, RED, t, f);
            l.AddPolyline(STAR, 8, GREEN, t, f);
            l.AddPolyline(ODD, 7, BLUE, t, f);
            l.AddPolyline(STAR, 3, RED, t, f);
            l.AddPolyline(STAR, 2, RED, t, f);
        }
    l.AddPolyline(STAR, 1, RED, 1.0f);
    l.AddPolyline(STAR, 8, NONE, 1.0f);
}

static const float ROUNDING[] = { 0.0f, 0.2f, 0.5f, 1.0f, 2.0f, 3.0f, 4.5f, 8.0f, 15.0f, 16.0f, 17.0f, 40.0f, 1000.0f };
static const ImDrawFlags CORNERS[] = {
    0, ImDrawFlags_RoundNone, ImDrawFlags_RoundTopLeft, ImDrawFlags_RoundTop, ImDrawFlags_RoundBottom,
    ImDrawFlags_RoundLeft, ImDrawFlags_RoundRight, ImDrawFlags_RoundTopLeft | ImDrawFlags_RoundBottomRight,
    ImDrawFlags_RoundTopRight | ImDrawFlags_RoundBottomLeft | ImDrawFlags_RoundBottomRight,
};
static const ImVec2 SIZES[] = { ImVec2(100, 60), ImVec2(33.5f, 20.25f), ImVec2(18, 18), ImVec2(5, 40), ImVec2(3, 2), ImVec2(0.5f, 30), ImVec2(30, 0.25f), ImVec2(0.001f, 5) };

static void RectRounding(ImDrawList& l)
{
    for (float r : ROUNDING)
        for (const ImVec2& s : SIZES)
        {
            l.AddRect(ImVec2(10, 10), ImVec2(10 + s.x, 10 + s.y), RED, r, 1.0f);
            l.AddRect(ImVec2(10.3f, 10.6f), ImVec2(10.3f + s.x, 10.6f + s.y), GREEN, r, 2.0f);
        }
}

static void RectThickness(ImDrawList& l)
{
    const ImDrawFlags stroke[] = { 0, ImDrawFlags_StrokeCenter, ImDrawFlags_StrokeCenterBiased, ImDrawFlags_StrokeOutside, ImDrawFlags_StrokeLegacy };
    const float rounding[] = { 0.0f, 2.0f, 6.0f, 12.0f };
    for (ImDrawFlags f : stroke)
        for (float t : THICKNESS)
            for (float r : rounding)
            {
                l.AddRect(ImVec2(20, 30), ImVec2(120, 90), RED, r, t, f);
                l.AddRect(ImVec2(20.5f, 30.25f), ImVec2(52.0f, 61.5f), BLUE, r, t, f);
            }
    l.AddRect(ImVec2(1, 1), ImVec2(9, 9), NONE);
    l.AddRect(ImVec2(9, 9), ImVec2(1, 1), RED);
}

static void RectCorners(ImDrawList& l)
{
    const float thickness[] = { 1.0f, 3.0f, 5.0f };
    const float rounding[] = { 2.0f, 7.0f, 16.0f };
    for (ImDrawFlags f : CORNERS)
        for (float r : rounding)
        {
            for (float t : thickness)
            {
                l.AddRect(ImVec2(20, 30), ImVec2(120, 90), RED, r, t, f);
                l.AddRect(ImVec2(20.5f, 30.25f), ImVec2(52.0f, 61.5f), BLUE, r, t, f);
                l.AddRect(ImVec2(20, 30), ImVec2(120, 90), GREEN, r, t, f | ImDrawFlags_StrokeLegacy);
            }
            l.AddRectFilled(ImVec2(20, 30), ImVec2(120, 90), RED, r, f);
            l.AddRectFilled(ImVec2(20.5f, 30.25f), ImVec2(52.0f, 61.5f), BLUE, r, f);
        }
}

static void RectFilled(ImDrawList& l)
{
    for (float r : ROUNDING)
        for (const ImVec2& s : SIZES)
        {
            l.AddRectFilled(ImVec2(10, 10), ImVec2(10 + s.x, 10 + s.y), RED, r);
            l.AddRectFilled(ImVec2(10.3f, 10.6f), ImVec2(10.3f + s.x, 10.6f + s.y), GREEN, r);
            l.AddRectFilled(ImVec2(10, 10), ImVec2(10 + s.x, 10 + s.y), BLUE, r, ImDrawFlags_StrokeLegacy);
        }
    l.AddRectFilled(ImVec2(9, 9), ImVec2(1, 1), RED);
    l.AddRectFilled(ImVec2(1, 1), ImVec2(9, 9), NONE, 3.0f);
    l.AddRectFilled(ImVec2(1, 1), ImVec2(9, 9), FAINT, 3.0f);
    l.AddRectFilledMultiColor(ImVec2(1, 1), ImVec2(90, 90), RED, GREEN, BLUE, NONE);
    l.AddRectFilledMultiColor(ImVec2(1, 1), ImVec2(90, 90), NONE, NONE, NONE, NONE);
}

static void Triangles(ImDrawList& l)
{
    const ImDrawFlags flags[] = { 0, ImDrawFlags_StrokeCenter, ImDrawFlags_StrokeCenterBiased, ImDrawFlags_StrokeOutside, ImDrawFlags_StrokeLegacy, ImDrawFlags_JoinMiter };
    const float thickness[] = { 1.0f, 0.25f, 4.0f, 9.5f };
    for (ImDrawFlags f : flags)
        for (float t : thickness)
        {
            l.AddQuad(ImVec2(10, 10), ImVec2(90.5f, 14), ImVec2(80, 77), ImVec2(3, 60.25f), RED, t, f);
            l.AddTriangle(ImVec2(10, 10), ImVec2(300, 12), ImVec2(10, 15), GREEN, t, f);
        }
    l.AddQuadFilled(ImVec2(10, 10), ImVec2(90.5f, 14), ImVec2(80, 77), ImVec2(3, 60.25f), BLUE);
    l.AddTriangleFilled(ImVec2(10, 10), ImVec2(300, 12), ImVec2(10, 15), GREEN);
    l.AddTriangleFilled(ImVec2(5, 5), ImVec2(5, 5), ImVec2(5, 5), RED);
    l.AddQuad(ImVec2(1, 1), ImVec2(2, 1), ImVec2(2, 2), ImVec2(1, 2), NONE);
    l.AddTriangle(ImVec2(1, 1), ImVec2(2, 1), ImVec2(2, 2), NONE);
    l.AddQuadFilled(ImVec2(1, 1), ImVec2(2, 1), ImVec2(2, 2), ImVec2(1, 2), NONE);
}

static const float RADIUS[] = { 0.0f, 0.001f, 0.3f, 0.7f, 1.0f, 2.0f, 5.0f, 12.5f, 30.0f, 62.9f, 64.0f, 100.0f, 160.0f, 300.0f };

static void Circles(ImDrawList& l)
{
    const int segments[] = { 0, 1, 7, 12, 64, 600 };
    const float thickness[] = { 1.0f, 3.5f };
    for (float r : RADIUS)
        for (int n : segments)
            for (float t : thickness)
                l.AddCircle(ImVec2(320.5f, 200.25f), r, RED, n, t);
}

static void CircleStrokes(ImDrawList& l)
{
    const ImDrawFlags flags[] = { 0, ImDrawFlags_StrokeCenter, ImDrawFlags_StrokeCenterBiased, ImDrawFlags_StrokeOutside, ImDrawFlags_StrokeLegacy };
    const float radius[] = { 0.4f, 3.0f, 9.0f, 45.0f, 200.0f };
    for (ImDrawFlags f : flags)
        for (float r : radius)
            for (float t : THICKNESS)
                l.AddCircle(ImVec2(100.0f, 100.0f), r, GREEN, 0, t, f);
    l.AddCircle(ImVec2(1, 1), 9, NONE);
}

static void CirclesFilled(ImDrawList& l)
{
    const int segments[] = { 0, 1, 7, 12, 64, 600 };
    for (float r : RADIUS)
        for (int n : segments)
            l.AddCircleFilled(ImVec2(320.5f, 200.25f), r, BLUE, n);
    l.AddCircleFilled(ImVec2(1, 1), 9, NONE);
}

static void Ngons(ImDrawList& l)
{
    const ImDrawFlags flags[] = { 0, ImDrawFlags_StrokeCenter, ImDrawFlags_StrokeCenterBiased, ImDrawFlags_StrokeOutside, ImDrawFlags_StrokeLegacy };
    const int segments[] = { 2, 3, 5, 8, 23 };
    const float radius[] = { 0.0f, 0.3f, 2.0f, 17.5f, 90.0f };
    const float thickness[] = { 1.0f, 3.0f, 12.0f };
    for (int n : segments)
        for (float r : radius)
        {
            for (ImDrawFlags f : flags)
                for (float t : thickness)
                    l.AddNgon(ImVec2(100.25f, 100.0f), r, RED, n, t, f);
            l.AddNgonFilled(ImVec2(100.25f, 100.0f), r, GREEN, n);
        }
}

static void Ellipses(ImDrawList& l)
{
    const ImVec2 radius[] = { ImVec2(40, 20), ImVec2(3, 90), ImVec2(0.2f, 30), ImVec2(30, 0.3f), ImVec2(0.001f, 0.5f), ImVec2(150, 150) };
    const float rot[] = { 0.0f, 0.3f, -2.2f, 7.0f };
    const int segments[] = { 0, 1, 2, 9, 40 };
    for (const ImVec2& r : radius)
        for (float a : rot)
            for (int n : segments)
            {
                l.AddEllipse(ImVec2(200.5f, 150.0f), r, RED, a, n, 1.0f);
                l.AddEllipse(ImVec2(200.5f, 150.0f), r, GREEN, a, n, 5.0f, ImDrawFlags_StrokeCenter);
                l.AddEllipse(ImVec2(200.5f, 150.0f), r, GREEN, a, n, 2.0f, ImDrawFlags_StrokeLegacy);
                l.AddEllipseFilled(ImVec2(200.5f, 150.0f), r, BLUE, a, n);
            }
}

static void Beziers(ImDrawList& l)
{
    const int segments[] = { 0, 1, 5, 24 };
    const float thickness[] = { 1.0f, 6.0f };
    for (int n : segments)
        for (float t : thickness)
        {
            for (int i = 0; i < 4; i++)
            {
                const float k = (float)i * 37.3f;
                l.AddBezierCubic(ImVec2(10, 10), ImVec2(200 - k, 15), ImVec2(k, 190), ImVec2(180, 180.5f + k), RED, t, n);
                l.AddBezierQuadratic(ImVec2(10, 10), ImVec2(200 - k, 15 + k), ImVec2(180, 180.5f), GREEN, t, n);
            }
            l.AddBezierCubic(ImVec2(5, 5), ImVec2(5, 5), ImVec2(5, 5), ImVec2(5, 5), BLUE, t, n);
            l.AddBezierCubic(ImVec2(0, 0), ImVec2(4000, -3000), ImVec2(-4000, 3000), ImVec2(10, 10), BLUE, t, n, ImDrawFlags_Closed);
        }
    l.AddBezierCubic(ImVec2(1, 1), ImVec2(2, 1), ImVec2(2, 2), ImVec2(1, 2), NONE, 1.0f);
    l.AddBezierQuadratic(ImVec2(1, 1), ImVec2(2, 1), ImVec2(2, 2), NONE, 1.0f);
}

// The points of the path themselves, as vertices, so that their bits are compared.
static void EmitPath(ImDrawList& l)
{
    if (l._Path.Size == 0)
        return;
    l.PrimReserve(0, l._Path.Size);
    for (int i = 0; i < l._Path.Size; i++)
        l.PrimWriteVtx(l._Path[i], ImVec2(0, 0), RED);
}

static void Arcs(ImDrawList& l)
{
    const float angles[] = { 0.0f, 0.1f, 1.0f, IM_PI * 0.5f, IM_PI, 4.0f, IM_PI * 2.0f, 9.0f, -1.3f, -IM_PI, -7.5f };
    const float radius[] = { 0.1f, 1.0f, 6.0f, 25.0f, 90.0f, 500.0f };
    const int segments[] = { 0, 9 };
    for (float r : radius)
        for (float a0 : angles)
            for (float a1 : angles)
                for (int n : segments)
                {
                    l.PathArcTo(ImVec2(300.25f, 200.5f), r, a0, a1, n);
                    EmitPath(l);
                    l.PathClear();
                }
}

static void ArcsFast(ImDrawList& l)
{
    const float radius[] = { 0.1f, 1.0f, 6.0f, 25.0f, 90.0f, 500.0f };
    const int samples[] = { -97, -48, -13, -1, 0, 1, 5, 12, 47, 48, 61, 100 };
    const int steps[] = { 0, 1, 5, 7, 30 };
    for (float r : radius)
    {
        for (int a0 = -3; a0 <= 15; a0 += 2)
            for (int a1 = -2; a1 <= 14; a1 += 3)
            {
                l.PathArcToFast(ImVec2(50, 50), r, a0, a1);
                EmitPath(l);
                l.PathClear();
            }
        for (int a0 : samples)
            for (int a1 : samples)
                for (int s : steps)
                {
                    l._PathArcToFastEx(ImVec2(50.5f, 50), r, a0, a1, s);
                    EmitPath(l);
                    l.PathClear();
                }
    }
    for (float r : radius)
        for (float rot : radius)
        {
            l.PathEllipticalArcTo(ImVec2(10, 20), ImVec2(r, r * 0.5f), rot, -1.0f, 2.5f);
            l.PathEllipticalArcTo(ImVec2(10, 20), ImVec2(r, r * 0.5f), rot, 2.5f, -1.0f, 6);
            EmitPath(l);
            l.PathClear();
        }
}

static void Paths(ImDrawList& l)
{
    for (float r : ROUNDING)
        for (ImDrawFlags f : CORNERS)
        {
            l.PathRect(ImVec2(10, 10), ImVec2(80, 50), r, f);
            EmitPath(l);
            l.PathStroke(GREEN, 2.0f, ImDrawFlags_Closed);
            l.PathRect(ImVec2(80, 50), ImVec2(10, 10), r, f);
            l.PathFillConvex(RED);
        }
    for (int i = 0; i < 4; i++)
    {
        l.PathLineTo(ImVec2(10, 10));
        l.PathLineToMergeDuplicate(ImVec2(10, 10));
        l.PathLineToMergeDuplicate(ImVec2(60, 10));
        l.PathLineToMergeDuplicate(ImVec2(60, 10));
        l.PathLineTo(ImVec2(60, 10));
        l.PathArcTo(ImVec2(60, 40), 30, -IM_PI * 0.5f, IM_PI * 0.5f);
        l.PathBezierCubicCurveTo(ImVec2(40, 90), ImVec2(20, 40), ImVec2(10, 70), i * 3);
        l.PathBezierQuadraticCurveTo(ImVec2(-10, 40), ImVec2(0, 20), i * 2);
        EmitPath(l);
        if (i == 0) l.PathStroke(RED);
        else if (i == 1) l.PathFillConvex(BLUE);
        else if (i == 2) l.PathFillConcave(GREEN);
        else l.PathStroke(BLUE, 8.0f, ImDrawFlags_Closed | ImDrawFlags_JoinMiter);
    }
}

static void Convex(ImDrawList& l)
{
    const ImVec2 sharp[] = { ImVec2(0, 0), ImVec2(300, 1), ImVec2(0, 2) };
    const ImVec2 needle[] = { ImVec2(10, 10), ImVec2(10.001f, 10), ImVec2(400, 12), ImVec2(400, 12.5f), ImVec2(10, 12) };
    const ImVec2 dup[] = { ImVec2(10, 10), ImVec2(10, 10), ImVec2(90, 10), ImVec2(90, 90), ImVec2(90, 90) };
    const ImVec2 fan[] = { ImVec2(0, 50), ImVec2(100, 0), ImVec2(101, 0), ImVec2(200, 50), ImVec2(101, 51), ImVec2(100, 51) };
    const ImDrawFlags flags[] = { 0, ImDrawFlags_JoinMiter };
    for (ImDrawFlags f : flags)
    {
        l.AddConvexPolyFilled(sharp, 3, RED, f);
        l.AddConvexPolyFilled(needle, 5, GREEN, f);
        l.AddConvexPolyFilled(dup, 5, BLUE, f);
        l.AddConvexPolyFilled(fan, 6, RED, f);
        l.AddConvexPolyFilled(STAR, 8, GREEN, f);
        l.AddConvexPolyFilled(STAR, 2, GREEN, f);
        l.AddConvexPolyFilled(STAR, 8, NONE, f);
    }
}

static void Concave(ImDrawList& l)
{
    const ImVec2 ell[] = { ImVec2(0, 0), ImVec2(40, 0), ImVec2(40, 100), ImVec2(120, 100), ImVec2(120, 140), ImVec2(0, 140) };
    const ImVec2 comb[] = { ImVec2(0, 0), ImVec2(100, 0), ImVec2(100, 80), ImVec2(80, 80), ImVec2(80, 20), ImVec2(60, 20), ImVec2(60, 80), ImVec2(40, 80), ImVec2(40, 20), ImVec2(20, 20), ImVec2(20, 80), ImVec2(0, 80) };
    const ImVec2 bow[] = { ImVec2(0, 0), ImVec2(50, 50), ImVec2(50, 0), ImVec2(0, 50) };
    const ImVec2 line[] = { ImVec2(0, 0), ImVec2(10, 0), ImVec2(20, 0), ImVec2(30, 0), ImVec2(40, 0) };
    ImVec2 reversed[12];
    for (int i = 0; i < 12; i++)
        reversed[i] = comb[11 - i];
    ImVec2 spiky[40];
    for (int i = 0; i < 40; i++)
    {
        const float a = (float)i * IM_PI * 2.0f / 40.0f;
        const float r = (i & 1) ? 30.0f : 100.0f + (float)(i % 7);
        spiky[i] = ImVec2(200.0f + cosf(a) * r, 200.0f + sinf(a) * r);
    }
    l.AddConcavePolyFilled(ell, 6, RED);
    l.AddConcavePolyFilled(comb, 12, GREEN);
    l.AddConcavePolyFilled(reversed, 12, GREEN);
    l.AddConcavePolyFilled(bow, 4, BLUE);
    l.AddConcavePolyFilled(line, 5, BLUE);
    l.AddConcavePolyFilled(spiky, 40, RED);
    l.AddConcavePolyFilled(STAR, 8, GREEN);
    l.AddConcavePolyFilled(STAR, 3, GREEN);
    l.AddConcavePolyFilled(ODD, 7, GREEN);
    l.AddConcavePolyFilled(STAR, 2, GREEN);
    l.AddConcavePolyFilled(STAR, 8, NONE);
}

static void Images(ImDrawList& l)
{
    const ImTextureRef a((ImTextureID)7), b((ImTextureID)9);
    l.AddImage(a, ImVec2(1, 2), ImVec2(30, 40));
    l.AddImage(b, ImVec2(1, 2), ImVec2(30, 40), ImVec2(0.25f, 0.5f), ImVec2(0.75f, 1), GREEN);
    l.AddImage(b, ImVec2(1, 2), ImVec2(30, 40), ImVec2(0, 0), ImVec2(1, 1), NONE);
    l.AddImageQuad(a, ImVec2(1, 1), ImVec2(20, 3), ImVec2(25, 30), ImVec2(0, 22));
    l.AddImageQuad(b, ImVec2(1, 1), ImVec2(20, 3), ImVec2(25, 30), ImVec2(0, 22), ImVec2(0.1f, 0.2f), ImVec2(0.9f, 0.1f), ImVec2(1, 1), ImVec2(0, 0.5f), BLUE);
    l.AddImageQuad(b, ImVec2(1, 1), ImVec2(20, 3), ImVec2(25, 30), ImVec2(0, 22), ImVec2(0, 0), ImVec2(1, 0), ImVec2(1, 1), ImVec2(0, 1), NONE);
    for (float r : ROUNDING)
        for (ImDrawFlags f : CORNERS)
        {
            l.AddImageRounded(a, ImVec2(10, 10), ImVec2(90, 70), ImVec2(0, 0), ImVec2(1, 1), IM_COL32_WHITE, r, f);
            l.AddImageRounded(b, ImVec2(10.5f, 10), ImVec2(40, 70.25f), ImVec2(0.8f, 0.9f), ImVec2(0.2f, 0.1f), GREEN, r, f);
        }
    l.AddImageRounded(a, ImVec2(10, 10), ImVec2(10, 10), ImVec2(0, 0), ImVec2(1, 1), RED, 5.0f);
    l.AddImageRounded(a, ImVec2(10, 10), ImVec2(90, 70), ImVec2(0, 0), ImVec2(1, 1), NONE, 5.0f);
}

static void Shading(ImDrawList& l)
{
    int start = l.VtxBuffer.Size;
    l.AddRectFilled(ImVec2(10, 10), ImVec2(110, 60), GREEN, 12.0f);
    int end = l.VtxBuffer.Size;
    ImGui::ShadeVertsLinearColorGradientKeepAlpha(&l, start, end, ImVec2(10, 10), ImVec2(110, 37.5f), RED, BLUE);

    start = l.VtxBuffer.Size;
    l.AddCircleFilled(ImVec2(100, 100), 40.0f, RED);
    end = l.VtxBuffer.Size;
    ImGui::ShadeVertsLinearColorGradientKeepAlpha(&l, start, end, ImVec2(90, 100), ImVec2(110, 100), IM_COL32(250, 3, 200, 0), IM_COL32(1, 240, 7, 255));
    ImGui::ShadeVertsLinearUV(&l, start, end, ImVec2(70, 70), ImVec2(130, 130), ImVec2(0.1f, 0.9f), ImVec2(0.7f, 0.3f), true);

    start = l.VtxBuffer.Size;
    l.AddCircleFilled(ImVec2(200, 100), 40.0f, RED);
    end = l.VtxBuffer.Size;
    ImGui::ShadeVertsLinearUV(&l, start, end, ImVec2(190, 90), ImVec2(210, 90), ImVec2(0.1f, 0.9f), ImVec2(0.7f, 0.3f), false);
    ImGui::ShadeVertsTransformPos(&l, start, end, ImVec2(200, 100), cosf(0.7f), sinf(0.7f), ImVec2(60.5f, 40));
}

static void Splitter(ImDrawList& l)
{
    l.ChannelsSplit(3);
    l.ChannelsSetCurrent(2);
    l.AddRectFilled(ImVec2(1, 1), ImVec2(9, 9), RED);
    l.ChannelsSetCurrent(1);
    l.PushClipRect(ImVec2(2, 2), ImVec2(50, 50), false);
    l.AddRectFilled(ImVec2(3, 3), ImVec2(30, 30), GREEN);
    l.PopClipRect();
    l.ChannelsSetCurrent(0);
    l.AddRectFilled(ImVec2(4, 4), ImVec2(20, 20), BLUE);
    l.ChannelsSetCurrent(0);
    l.ChannelsSetCurrent(2);
    l.PushTexture(ImTextureRef((ImTextureID)7));
    l.AddRectFilled(ImVec2(1, 1), ImVec2(9, 9), RED);
    l.PopTexture();
    l.ChannelsSetCurrent(1);
    l.AddCallback(Callback, NULL);
    l.AddRectFilled(ImVec2(1, 1), ImVec2(9, 9), RED);
    l.ChannelsMerge();

    // Headers that match are joined; empty channels vanish.
    l.ChannelsSplit(5);
    for (int i = 4; i >= 0; i -= 2)
    {
        l.ChannelsSetCurrent(i);
        l.AddRectFilled(ImVec2((float)i, 1), ImVec2(9, 9), RED);
    }
    l.ChannelsMerge();
    l.ChannelsSplit(2);
    l.ChannelsMerge();
    l.ChannelsSplit(1);
    l.AddRectFilled(ImVec2(2, 1), ImVec2(9, 9), RED);
    l.ChannelsMerge();

    // A splitter of one's own, with the one of the list inside it.
    ImDrawListSplitter s;
    s.Split(&l, 4);
    s.SetCurrentChannel(&l, 3);
    l.ChannelsSplit(2);
    l.ChannelsSetCurrent(1);
    l.AddTriangleFilled(ImVec2(1, 1), ImVec2(9, 1), ImVec2(1, 9), BLUE);
    l.ChannelsSetCurrent(0);
    l.AddTriangleFilled(ImVec2(2, 2), ImVec2(9, 2), ImVec2(2, 9), GREEN);
    l.ChannelsMerge();
    l.PushClipRect(ImVec2(0, 0), ImVec2(11, 11), true);
    s.SetCurrentChannel(&l, 1);
    l.AddCircleFilled(ImVec2(30, 30), 8, RED);
    l.PopClipRect();
    s.SetCurrentChannel(&l, 2);
    l.AddCallback(Callback, NULL);
    s.Merge(&l);
    s.Merge(&l);

    // Again, with the buffers of before and fewer channels; the last command is a callback.
    s.Split(&l, 2);
    s.SetCurrentChannel(&l, 1);
    l.AddRectFilled(ImVec2(6, 1), ImVec2(9, 9), RED);
    l.AddCallback(Callback, NULL);
    s.Merge(&l);
    s.ClearFreeMemory();
    s.Split(&l, 3);
    s.SetCurrentChannel(&l, 2);
    l.AddRectFilled(ImVec2(7, 1), ImVec2(9, 9), RED);
    s.Merge(&l);
}

static void Commands(ImDrawList& l)
{
    int payload[3] = { 1, 2, 3 };
    l.AddRectFilled(ImVec2(1, 1), ImVec2(9, 9), RED);
    l.AddDrawCmd();
    l._TryMergeDrawCmds();
    l.AddDrawCmd();
    l.AddRectFilled(ImVec2(2, 1), ImVec2(9, 9), RED);
    l._TryMergeDrawCmds();
    l.AddCallback(Callback, payload, sizeof(payload));
    l.AddCallback(Callback, payload, 4);
    l._TryMergeDrawCmds();

    // -0 and 0 differ in the bytes, which are what is compared.
    l.PushClipRect(ImVec2(0, 0), ImVec2(100, 100));
    l.AddRectFilled(ImVec2(3, 1), ImVec2(9, 9), RED);
    l.PushClipRect(ImVec2(-0.0f, 0), ImVec2(100, 100));
    l.AddRectFilled(ImVec2(4, 1), ImVec2(9, 9), RED);
    l.PopClipRect();
    l.PopClipRect();
    l.PushClipRect(ImVec2(50, 50), ImVec2(10, 10), true);
    l.AddRectFilled(ImVec2(4, 1), ImVec2(9, 9), RED);
    l.PopClipRect();
    l.PushClipRectFullScreen();
    ImVec2 lo = l.GetClipRectMin(), hi = l.GetClipRectMax();
    l.AddRectFilled(lo, ImVec2(hi.x - 8000.0f, hi.y - 8000.0f), RED);
    l.PopClipRect();

    l.PushDrawFlag(ImDrawFlags_AAFill | ImDrawFlags_AALines, false);
    l.AddCircleFilled(ImVec2(30, 30), 9, RED);
    l.PushDrawFlag(ImDrawFlags_AALines | ImDrawFlags_AALineEnds, true);
    l.AddLine(ImVec2(1, 1), ImVec2(40, 9), RED, 5.0f);
    l.PushDrawFlag(ImDrawFlags_StrokeLegacy, true);
    l.AddLine(ImVec2(1, 1), ImVec2(40, 9), RED, 5.0f);
    l.PopDrawFlag();
    l.PopDrawFlag();
    l.PopDrawFlag();
    l.AddCircleFilled(ImVec2(30, 30), 9, RED);

    l.PrimReserve(9, 7);
    l.PrimWriteVtx(ImVec2(1, 1), ImVec2(0, 0), RED);
    l.PrimWriteVtx(ImVec2(2, 1), ImVec2(1, 0), RED);
    l.PrimWriteVtx(ImVec2(2, 2), ImVec2(1, 1), RED);
    l.PrimWriteIdx((ImDrawIdx)(l._VtxCurrentIdx - 3));
    l.PrimWriteIdx((ImDrawIdx)(l._VtxCurrentIdx - 2));
    l.PrimWriteIdx((ImDrawIdx)(l._VtxCurrentIdx - 1));
    l.PrimVtx(ImVec2(3, 3), ImVec2(0, 1), GREEN);
    l.PrimVtx(ImVec2(4, 3), ImVec2(0, 1), GREEN);
    l.PrimVtx(ImVec2(4, 4), ImVec2(0, 1), GREEN);
    l.PrimUnreserve(3, 1);
    l.PrimReserve(6, 4);
    l.PrimRect(ImVec2(1, 1), ImVec2(5, 5), BLUE);
    l.PrimReserve(6, 4);
    l.PrimRectUV(ImVec2(1, 1), ImVec2(5, 5), ImVec2(0.1f, 0.2f), ImVec2(0.3f, 0.4f), BLUE);
    l.PrimReserve(6, 4);
    l.PrimQuadUV(ImVec2(1, 1), ImVec2(5, 1), ImVec2(6, 5), ImVec2(2, 5), ImVec2(0.1f, 0.2f), ImVec2(0.3f, 0.2f), ImVec2(0.3f, 0.4f), ImVec2(0.1f, 0.4f), BLUE);
}

// More than 64K vertices, with channels around the change of the vertex offset.
static void LargeMesh(ImDrawList& l)
{
    l.Flags |= ImDrawFlags_UseVtxOffset;
    l.ChannelsSplit(2);
    for (int i = 0; i < 700; i++)
    {
        l.ChannelsSetCurrent(i % 37 == 0 ? 1 : 0);
        l.AddCircleFilled(ImVec2(100.0f + (float)i, 100.0f), 40.0f, RED);
        l.AddRect(ImVec2(1, 1), ImVec2(60, 40), GREEN, 5.0f, 2.0f);
    }
    l.ChannelsMerge();
    for (int i = 0; i < 1400; i++)
        l.AddCircle(ImVec2(100.0f + (float)i, 100.0f), 20.0f, BLUE);
}

//-----------------------------------------------------------------------------

struct Scene { const char* name; void (*draw)(ImDrawList&); };
static const Scene SCENES[] = {
    { "lines", Lines }, { "linesHV", LinesHV }, { "polylines", Polylines }, { "rectRounding", RectRounding },
    { "rectThickness", RectThickness }, { "rectCorners", RectCorners }, { "rectFilled", RectFilled },
    { "triangles", Triangles }, { "circles", Circles }, { "circleStrokes", CircleStrokes },
    { "circlesFilled", CirclesFilled }, { "ngons", Ngons }, { "ellipses", Ellipses }, { "beziers", Beziers },
    { "arcs", Arcs }, { "arcsFast", ArcsFast }, { "paths", Paths }, { "convex", Convex }, { "concave", Concave },
    { "images", Images }, { "shading", Shading }, { "splitter", Splitter }, { "commands", Commands },
    { "largeMesh", LargeMesh },
};

static void Dump(const char* name, int flags_n, int density_n, ImDrawList& list, bool full)
{
    Hash cmds, vtx, idx;
    for (const ImDrawCmd& c : list.CmdBuffer)
    {
        cmds.F32(c.ClipRect.x); cmds.F32(c.ClipRect.y); cmds.F32(c.ClipRect.z); cmds.F32(c.ClipRect.w);
        cmds.U32(c.VtxOffset); cmds.U32(c.IdxOffset); cmds.U32(c.ElemCount);
        cmds.U32(c.TexRef._TexData ? 1000000u + c.TexRef._TexData->UniqueID : (unsigned)c.TexRef._TexID);
        cmds.U32(c.UserCallback != NULL);
        cmds.U32((unsigned)c.UserCallbackDataSize);
    }
    vtx.Bytes(list.VtxBuffer.Data, list.VtxBuffer.Size * sizeof(ImDrawVert));
    idx.Bytes(list.IdxBuffer.Data, list.IdxBuffer.Size * sizeof(ImDrawIdx));
    printf("%s %d %d: cmds %d %08x vtx %d %08x idx %d %08x\n", name, flags_n, density_n, list.CmdBuffer.Size, cmds.h, list.VtxBuffer.Size, vtx.h, list.IdxBuffer.Size, idx.h);
    if (!full)
        return;
    for (const ImDrawCmd& c : list.CmdBuffer)
        printf("cmd %08x %08x %08x %08x %u %u %u %d %d\n", bits(c.ClipRect.x), bits(c.ClipRect.y), bits(c.ClipRect.z), bits(c.ClipRect.w), c.VtxOffset, c.IdxOffset, c.ElemCount, c.UserCallback != NULL, c.UserCallbackDataSize);
    for (const ImDrawVert& v : list.VtxBuffer)
        printf("vtx %08x %08x %08x %08x %08x\n", bits(v.pos.x), bits(v.pos.y), bits(v.uv.x), bits(v.uv.y), v.col);
    for (ImDrawIdx i : list.IdxBuffer)
        printf("idx %u\n", i);
}

// The tables of the shared data, the counts of circle segments and the math functions everything rests on.
static void Tables(ImDrawListSharedData& shared, ImDrawList& list)
{
    Hash arc;
    for (const ImVec2& v : shared.ArcFastVtx) { arc.F32(v.x); arc.F32(v.y); }
    printf("arcFastVtx %08x\n", arc.h);
    const float errors[] = { 0.30f, 0.05f, 0.001f, 1.0f, 7.5f, 100.0f };
    const float densities[] = { 1.0f, 2.0f, 1.5f };
    for (float e : errors)
    {
        shared.SetCircleTessellationMaxError(e);
        Hash counts;
        counts.Bytes(shared.CircleSegmentCounts, sizeof(shared.CircleSegmentCounts));
        printf("circle %08x cutoff %08x counts %08x", bits(e), bits(shared.ArcFastRadiusCutoff), counts.h);
        for (float d : densities)
        {
            list._SetPixelDensity(d);
            Hash h;
            for (int i = -8; i < 4000; i++)
                h.U32((unsigned)list._CalcCircleAutoSegmentCount((float)i * 0.173f));
            h.U32((unsigned)list._CalcCircleAutoSegmentCount(1.0e9f));
            printf(" %08x", h.h);
        }
        printf("\n");
    }
    shared.SetCircleTessellationMaxError(0.30f);

    Hash c, s, a, q;
    for (int i = -100000; i <= 100000; i++)
    {
        const float x = (float)i * 0.000713f;
        c.F32(cosf(x));
        s.F32(sinf(x));
        a.F32(acosf((float)i / 100000.0f));
        q.F32(sqrtf((float)(i + 100000) * 0.37f));
    }
    s.F32(sinf(-0.0f));
    q.F32(sqrtf(0.0f));
    q.F32(sqrtf(-0.0f));
    q.F32(sqrtf(FLT_MAX));
    q.F32(sqrtf(1.0e-42f));
    q.F32(sqrtf(HUGE_VALF));
    printf("math cos %08x sin %08x acos %08x sqrt %08x\n", c.h, s.h, a.h, q.h);

    const ImVec2 p1(10, 10), p2(70.5f, -20), p3(33, 99), p4(100, 40.25f);
    Hash b;
    for (int i = 0; i <= 100; i++)
    {
        ImVec2 u = ImBezierCubicCalc(p1, p2, p3, p4, (float)i * 0.01f);
        ImVec2 v = ImBezierQuadraticCalc(p1, p2, p3, (float)i * 0.01f);
        b.F32(u.x); b.F32(u.y); b.F32(v.x); b.F32(v.y);
    }
    printf("bezier %08x\n", b.h);
}

// ImDrawData: adding lists, scaling and de-indexing.
static void DrawData(ImDrawListSharedData& shared, ImFontAtlas& atlas)
{
    ImDrawList a(&shared), b(&shared), c(&shared);
    ImDrawList* lists[] = { &a, &b, &c };
    for (ImDrawList* l : lists)
    {
        l->_SetPixelDensity(1.0f);
        l->_ResetForNewFrame();
        l->PushTexture(atlas.TexRef);
        l->PushClipRect(ImVec2(1, 2), ImVec2(300, 200));
    }
    a.AddRectFilled(ImVec2(10, 10), ImVec2(90, 70), RED, 8.0f);
    a.AddCallback(Callback, NULL);
    b.AddCircle(ImVec2(50, 50), 20, GREEN);

    ImDrawData data;
    data.AddDrawList(&a);
    data.AddDrawList(&c);
    data.AddDrawList(&b);
    printf("data %d %d %d\n", data.CmdLists.Size, data.TotalVtxCount, data.TotalIdxCount);
    data.ScaleClipRects(ImVec2(2.0f, 1.5f));
    Dump("scaled", 0, 0, a, false);
    data.DeIndexAllBuffers();
    printf("data %d %d %d\n", data.CmdLists.Size, data.TotalVtxCount, data.TotalIdxCount);
    Dump("deindexed", 0, 0, a, false);
    Dump("deindexed", 0, 1, b, false);
    ImDrawList* clone = b.CloneOutput();
    Dump("clone", 0, 0, *clone, false);
    IM_DELETE(clone);
    data.Clear();
    printf("data %d %d %d\n", data.CmdLists.Size, data.TotalVtxCount, data.TotalIdxCount);
}

int main(int argc, char** argv)
{
    const char* full = argc > 1 ? argv[1] : "";
    ImDrawListSharedData shared;
    ImFontAtlas atlas;
    shared.ClipRectFullscreen = ImVec4(-8192.0f, -8192.0f, 8192.0f, 8192.0f);
    shared.CurveTessellationMaxError = 1.12f;
    shared.SetCircleTessellationMaxError(0.30f);
    ImFontAtlasAddDrawListSharedData(&atlas, &shared);
    shared.FontAtlas = &atlas;
    atlas.AddFontDefaultBitmap();
    ImFontAtlasUpdateNewFrame(&atlas, 1, true);
    {
        ImDrawList list(&shared);
        const ImDrawFlags base = ImDrawFlags_AAFill | ImDrawFlags_AALines;
        const ImDrawFlags tex = ImDrawFlags_UseTexForRoundCorners | ImDrawFlags_AllowTexForRoundCorners_;
        const ImDrawFlags flags[] = { base, 0, base | ImDrawFlags_AALineEnds, base | tex, base | ImDrawFlags_StrokeLegacy, ImDrawFlags_AAFill | tex };
        const float densities[] = { 1.0f, 2.0f, 1.5f };

        Tables(shared, list);
        for (const Scene& scene : SCENES)
            for (int f = 0; f < 6; f++)
                for (int d = 0; d < 3; d++)
                {
                    shared.InitialDrawFlags = flags[f];
                    list._SetPixelDensity(densities[d]);
                    list._ResetForNewFrame();
                    list.PushTexture(atlas.TexRef);
                    list.PushClipRect(ImVec2(0, 0), ImVec2(1280, 800));
                    scene.draw(list);
                    list._PopUnusedDrawCmd();
                    Dump(scene.name, f, d, list, strcmp(full, scene.name) == 0);
                }

        // A new frame merges the channels that were left split.
        list._ResetForNewFrame();
        list.ChannelsSplit(3);
        list.ChannelsSetCurrent(2);
        list._ResetForNewFrame();
        Dump("unmerged", 0, 0, list, false);

        shared.InitialDrawFlags = base;
        DrawData(shared, atlas);
    }
    ImFontAtlasRemoveDrawListSharedData(&atlas, &shared);
    return 0;
}
