// The reference side of the rect pack parity test: the scenarios of rectpack.xl, packed by imstb_rectpack.h with the
// macros that imgui_draw.cpp defines.

#include <cstdio>
#include <vector>
#include "imgui.h"
#include "imgui_internal.h"

#define STBRP_STATIC
#define STBRP_ASSERT(x)     do { IM_ASSERT(x); } while (0)
#define STBRP_SORT          ImQsort
#define STB_RECT_PACK_IMPLEMENTATION
#include "imstb_rectpack.h"

static unsigned seed = 1;
static int rnd(int n) { seed = seed * 1664525u + 1013904223u; return (int)((seed >> 16) % (unsigned)n); }

struct Target
{
    stbrp_context context;
    std::vector<stbrp_node> nodes;

    Target(int width, int height, int num_nodes) : nodes(num_nodes) { init(width, height); }
    void init(int width, int height) { stbrp_init_target(&context, width, height, nodes.data(), (int)nodes.size()); }

    // The return value, the rects, the skyline and the number of free nodes.
    void pack(std::vector<stbrp_rect>& rects)
    {
        int all = stbrp_pack_rects(&context, rects.data(), (int)rects.size());
        printf("pack %d align %d\n", all, context.align);
        for (const stbrp_rect& r : rects)
            printf("r %d %d %d %d %d %d\n", r.id, r.w, r.h, r.x, r.y, r.was_packed);
        printf("sky");
        for (stbrp_node* n = context.active_head; n; n = n->next)
            printf(" %d,%d", n->x, n->y);
        int free_count = 0;
        for (stbrp_node* n = context.free_head; n; n = n->next)
            free_count++;
        printf(" free %d\n", free_count);
    }
    void one(int id, int w, int h)
    {
        std::vector<stbrp_rect> rects = { { id, w, h, 0, 0, 0 } };
        pack(rects);
    }
};

static std::vector<stbrp_rect> random_rects(int count, int max_w, int max_h)
{
    std::vector<stbrp_rect> rects;
    for (int i = 0; i < count; i++)
    {
        int w = 1 + rnd(max_w);
        int h = 1 + rnd(max_h);
        rects.push_back({ i, w, h, 0, 0, 0 });
    }
    return rects;
}

static std::vector<stbrp_rect> equal_rects(int count, int w, int h)
{
    std::vector<stbrp_rect> rects;
    for (int i = 0; i < count; i++)
        rects.push_back({ i, w, h, 0, 0, 0 });
    return rects;
}

int main()
{
    for (int heuristic = STBRP_HEURISTIC_Skyline_BL_sortHeight; heuristic <= STBRP_HEURISTIC_Skyline_BF_sortHeight; heuristic++)
    {
        printf("heuristic %d\n", heuristic);
        seed = 1;

        printf("batch\n");
        Target a(256, 256, 128);
        a.context.heuristic = heuristic;
        std::vector<stbrp_rect> rects = random_rects(60, 40, 40);
        a.pack(rects);
        rects = random_rects(40, 30, 50);
        a.pack(rects);

        printf("one by one\n");
        Target b(128, 128, 64);
        b.context.heuristic = heuristic;
        for (int i = 0; i < 80; i++)
        {
            int w = 1 + rnd(24);
            int h = 1 + rnd(24);
            b.one(i, w, h);
        }

        printf("equal\n");
        Target c(100, 100, 100);
        c.context.heuristic = heuristic;
        rects = equal_rects(40, 17, 13);
        c.pack(rects);
        rects = equal_rects(12, 8, 8);
        c.pack(rects);

        printf("does not fit\n");
        Target d(64, 64, 64);
        d.context.heuristic = heuristic;
        rects = { { 0, 65, 1, 0, 0, 0 }, { 1, 1, 65, 0, 0, 0 }, { 2, 64, 40, 0, 0, 0 }, { 3, 40, 30, 0, 0, 0 },
                  { 4, 64, 24, 0, 0, 0 }, { 5, 1, 1, 0, 0, 0 } };
        d.pack(rects);
        d.one(6, 1, 1);

        printf("zero sizes\n");
        Target e(32, 32, 16);
        e.context.heuristic = heuristic;
        rects = { { 0, 0, 0, 7, 7, 7 }, { 1, 0, 5, 7, 7, 7 }, { 2, 5, 0, 7, 7, 7 }, { 3, 6, 6, 7, 7, 7 },
                  { 4, 0, 99, 7, 7, 7 }, { 5, 99, 0, 7, 7, 7 }, { 6, 33, 33, 7, 7, 7 } };
        e.pack(rects);
        rects.clear();
        e.pack(rects);

        printf("quantized\n");
        Target f(200, 100, 7);
        f.context.heuristic = heuristic;
        rects = random_rects(30, 45, 20);
        f.pack(rects);

        printf("out of nodes\n");
        Target g(200, 100, 3);
        g.context.heuristic = heuristic;
        stbrp_setup_allow_out_of_mem(&g.context, 1);
        for (int i = 0; i < 12; i++)
            g.one(i, 9 + i, 40 - i * 3);
        stbrp_setup_allow_out_of_mem(&g.context, 0);
        g.one(12, 5, 5);

        printf("init again\n");
        g.init(50, 50);
        rects = random_rects(20, 20, 20);
        g.pack(rects);

        printf("random\n");
        for (int round = 0; round < 40; round++)
        {
            int width = 16 + rnd(300);
            int height = 16 + rnd(300);
            int num_nodes = 1 + rnd(width);
            printf("target %d %d %d\n", width, height, num_nodes);
            Target t(width, height, num_nodes);
            t.context.heuristic = heuristic;
            if (rnd(3) == 0)
                stbrp_setup_allow_out_of_mem(&t.context, 1);
            for (int call = 0; call < 3; call++)
            {
                int count = 1 + rnd(12);
                int max_w = 1 + rnd(width / 2);
                int max_h = 1 + rnd(height / 2);
                rects = random_rects(count, max_w, max_h);
                t.pack(rects);
            }
        }
    }
    return 0;
}
