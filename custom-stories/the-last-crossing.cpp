#include <tuple>
#include <numeric>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "studio.hpp"
#include "valley.hpp"

namespace last_crossing {
using namespace culm;

constexpr float FPS = 24.0f;
constexpr float FIRST_ACT_END = 27.0f;
constexpr float FILM_END = 45.0f;

struct CameraKey {
    float time;
    V eye;
    V focus;
    float scale;
    float tilt;
};

constexpr std::array<CameraKey, 9> CAMERA{{
    {0.0f,  {-450, 500, 1750}, {-60, 70, -40}, 0.72f, 0.006f},
    {5.0f,  {-150, 310, 1200}, {0, 55, 0},       0.94f, 0.010f},
    {12.0f, {120, 220, 900},   {38, 25, 0},      1.18f, 0.014f},
    {18.0f, {150, 115, 610},   {50, 5, 0},       1.52f, 0.018f},
    {25.0f, {-210, 255, 900},  {18, 44, -40},    1.16f, 0.012f},
    {29.0f, {25, 365, 1320},   {65, 60, -125},   0.88f, 0.008f},
    {34.0f, {185, 375, 1300},  {205, 45, -205},  0.91f, 0.006f},
    {39.0f, {415, 335, 1190},  {345, 30, -255},  1.05f, 0.005f},
    {45.0f, {470, 500, 1710},  {365, 70, -280},  0.84f, 0.004f}
}};

CameraKey cameraAt(float seconds) {
    std::size_t i = 0;
    while (i + 1 < CAMERA.size() && seconds > CAMERA[i + 1].time) ++i;
    const CameraKey& a = CAMERA[i];
    const CameraKey& b = CAMERA[std::min(i + 1, CAMERA.size() - 1)];
    const float u = (b.time > a.time) ? S(a.time, b.time, seconds) : 0.0f;
    return {
        seconds,
        mix(a.eye, b.eye, u),
        mix(a.focus, b.focus, u),
        mix(a.scale, b.scale, u),
        mix(a.tilt, b.tilt, u)
    };
}

void landingLedge(Stage& s) {
    s.grid(72, 24, STONE, [&](float u, float v) {
        const float x = -80.0f + 1120.0f * u;
        const float z = -720.0f + 740.0f * v;
        const float edge = 25.0f * sn(8.0f * u + 3.0f * v)
                         + 19.0f * sn(17.0f * v - 2.0f * u);
        const float y = -188.0f + edge
                      + 9.0f * grit(x * 0.021f, z * 0.018f);
        const V colour = mix(rgb(0x554d3b), rgb(0x8b7650),
                             0.28f + 0.34f * tex(x * 0.009f, z * 0.011f));
        return Point({x, y, z}, colour, u * 1120.0f, v * 740.0f);
    });

    for (int i = 0; i < 7; ++i) {
        const float x = 15.0f + 145.0f * i;
        s.tube(28, 7, STONE, rgb(0x665944), [&](float u) {
            return V(x + 88.0f * u, -207.0f + 12.0f * sn(pi * u + i),
                     -690.0f + 30.0f * sn(2.0f * pi * u + i * 0.7f));
        }, [&](float u) { return 6.0f + 11.0f * sn(pi * u); });
    }
}

void beacon(Stage& s, float seconds) {
    const V base(640, -94, -585);
    const float lit = S(40.0f, 43.2f, seconds);

    s.egg(base + Y * 16.0f, {65, 27, 58}, rgb(0x66563e), STONE, 28, 16);
    s.tube(64, 12, BRASS, rgb(0xa77b36), [&](float u) {
        return base + Y * (28.0f + 4.0f * sn(tau * u));
    }, 4.2f, Y);

    for (int i = 0; i < 4; ++i) {
        const float a = tau * float(i) / 4.0f + pi * 0.25f;
        const V foot = base + V(34.0f * sn(a), 31.0f, 34.0f * cs(a));
        const V top  = base + V(21.0f * sn(a), 107.0f, 21.0f * cs(a));
        s.tube(24, 9, WOOD, rgb(0x80552b), [&](float u) {
            return cubic(foot, foot + Y * 28.0f, top - Y * 22.0f, top, u);
        }, [&](float u) { return 5.0f - 1.6f * u; });
        s.tube(18, 7, BRASS, gold, [&](float u) {
            return mix(foot, top, u) + V(0, 0, 1.8f * sn(u * pi));
        }, 1.35f);
    }

    s.tube(52, 11, BRASS, pale, [&](float u) {
        return base + V(30.0f * sn(tau * u), 111.0f,
                        30.0f * cs(tau * u));
    }, 3.0f, Y);

    if (lit > 0.001f) {
        s.grid(48, 22, FLAME, [&](float u, float v) {
            const float a = tau * u;
            const float flicker = 1.0f + 0.10f * sn(seconds * 12.0f + 9.0f * a);
            const float radius = lit * (22.0f + 15.0f * sn(pi * v))
                               * (1.0f - 0.68f * v) * flicker;
            const V p = base + V(radius * sn(a), 111.0f + 87.0f * v * lit,
                                 radius * cs(a));
            return Point(p, mix(rgb(0xf04a20), rgb(0xffdf83), v),
                         u * 96.0f, v * 87.0f);
        }, true);
        s.egg(base + Y * (140.0f + 25.0f * lit),
              {11.0f * lit, 28.0f * lit, 11.0f * lit},
              rgb(0xffd477) * lit, LAMP, 20, 13);
    }
}

void scene(Stage& s, float seconds) {
    const bool secondCrossing = seconds >= FIRST_ACT_END;
    const float firstClock = 143.0f * sat(seconds / FIRST_ACT_END);
    s.t = secondCrossing ? 143.0f : firstClock;

    Valley valley(s);

    Reed launch(s, -1, {-226, 6, 22}, 151, 27);
    Reed bridge(s, 0, {51, -2, 0}, 172, 37);
    Reed left(s, 2, {-593, -93, -437}, 141, 24);
    Reed right(s, 1, {436, -131, -337}, 147, 23);
    Reed farBank(s, 3, {340, -35, -240}, 156, 30);

    const CameraKey camera = cameraAt(seconds);
    s.cam = View(s.W, s.H, camera.eye, camera.focus, camera.scale,
                 Y + X * camera.tilt);
    s.shadows(960, {-261, 553, -330}, {-22, 49, 0}, 0.63f);

    s.grid(18, 22, WALL, white, 1, 1, [](float u, float v) {
        // This is an intentionally oversized atmospheric backplate. The
        // original catalogue study used a landscape camera; the portrait
        // story camera travels much farther, so the stock plane left black
        // voids at the top and bottom of the vertical frame.
        return V(160000.0f * u - 80000.0f,
                 160000.0f * v - 80000.0f, -4765.0f);
    });

    valley.peaks();
    valley.temple({1310, -55, -1767});
    valley.flight();

    launch.build();
    bridge.build();
    left.build();
    right.build();
    farBank.build();

    valley.grove();
    landingLedge(s);
    beacon(s, seconds);

    if (!secondCrossing) {
        Dancer mira(s, bridge, launch, true);
        mira.poseDancer();
    } else {
        const float jumpClock = 143.0f * sat(
            (seconds - FIRST_ACT_END) / (FILM_END - FIRST_ACT_END));
        s.t = jumpClock;
        Dancer mira(s, farBank, bridge, true);
        mira.poseDancer();
        s.t = 143.0f;
    }

    s.develop([&](Surface d, int x, int y) -> V {
        const V p = d.p;
        const V n = d.n;
        V c = d.c;
        const V r = refl(n, d.view);
        const V l = unit(s.light.f.p - p);
        const auto m = d.mat;

        if (m == WALL) return valley.clouds(p);
        if (m == GLINT) return pale * 1.24f;
        if (m == LAMP || m == FLAME || m == EMBER) return c;

        const float nd = pos(dot(n, l));
        const float rim = 1.0f - dot(n, d.view);

        if (m == STONE || m == ARCH) {
            const float veins = grit(0.021f * p.x + 0.013f * p.z,
                                     0.0049f * p.y);
            return valley.atmospheric(p, c * (0.83f + 0.22f * veins), nd);
        }

        const float high = pos(n.y);
        const float fill = pos(dot(n, unit({0.49f, 0.45f, 0.67f})));
        const float shadow = soft(s, p + n * 0.81f, 1.28f, 1.35f);
        const float occlusion = 1.0f - 0.61f * contact(s, x, y, 12);
        const float gleam = p16(pos(dot(r, l))) * shadow
                          + 0.34f * p16(pos(r.y));
        float spec = 0.21f;

        if (m == WOOD) {
            if (!s.control) {
                const float q = tex(d.u * 0.281f, d.v * 0.008f)
                              + 0.39f * tex(d.u * 1.31f, d.v * 0.061f);
                const float stripe = S(0.32f, 0.81f, q);
                const float pore = tex(d.u * 0.961f, d.v * 0.33f);
                c = mix(c, leaf, stripe * 0.28f)
                  * (0.94f + 0.28f * q + 0.047f * pore);
                c = mix(c, V(210, 179, 65),
                        0.48f * g(frac(d.v / 172.0f), 0.047f, 0.023f));
                c *= 1.0f - 0.29f * sq(tex(d.u * 0.02f, d.v * 0.036f));
                c = mix(c, V(161, 170, 60),
                        0.28f * sq(tex(d.u * 0.19f, d.v * 0.035f)));
                c *= 0.93f + 0.31f * sn(0.102f * d.u
                                      + 0.28f * tex(0.06f * d.u,
                                                    0.012f * d.v));
            }
            spec = 0.56f;
        }

        if (m == PAPER && !s.control)
            c *= 0.91f + 0.17f * grit(d.u * 0.56f, d.v * 0.028f);

        if (m == CLOTH || m == SILK) {
            const float u = d.u * 0.16f;
            const float v = d.v * 0.146f;
            const float pattern = p8(cs(u + v) * sn(u - v));
            c = mix(c, valley.trimColor(), pattern * 0.42f)
              * (0.98f + 0.073f * tex(3.0f * u, 3.0f * v));
            spec = m == CLOTH ? 0.31f : 0.59f;
        }

        if (m == METAL || m == GEM) spec = 1.08f;
        if (m == HAIR)
            c *= 0.84f + 0.24f * tex(d.u * 0.37f, d.v * 0.051f);

        V base = c * (V(0.35f, 0.34f, 0.44f)
                    + V(1.08f, 0.87f, 0.55f) * nd * shadow
                    + V(0.57f, 0.53f, 0.48f) * fill
                    + V(0.25f, 0.23f, 0.17f) * high);
        base += V(249, 161, 62) * sq(rim) * (0.28f + 0.61f * shadow * nd);
        base += V(244, 191, 98) * spec * gleam;

        if (m == PAPER || m == FUR) base += V(35, 26, 9);
        if (m == LEAF) {
            base += V(76, 63, 19) * pos(-dot(n, l));
            base += V(45, 46, 13) * g(d.u, 5.5f, 0.71f);
        }
        if (m == FACE) base += c * 0.241f;
        if (m == BRASS) base += V(22, 8, 0);

        return mix(base * occlusion, V(105, 151, 149),
                   0.61f * S(11, 646, -p.z));
    });

    finish(s, 0.19f, 181.0f, 0.22f, 0.48f, 0.0f, 0.0f);
}
} // namespace last_crossing

int main(int argc, char** argv) {
    if (argc != 6) return 64;

    const int width = std::atoi(argv[1]);
    const int height = std::atoi(argv[2]);
    const int first = std::atoi(argv[3]);
    const int count = std::atoi(argv[4]);
    const int total = std::atoi(argv[5]);

    if (width < 64 || height < 64 || first < 0 || count < 1
        || total < 1 || first + count > total || total > 24 * 180)
        return 65;
    if (width * 16 != height * 9) return 66;

    for (int i = 0; i < count; ++i) {
        const int frame = first + i;
        const float seconds = float(frame) / last_crossing::FPS;
        const float stageTime = seconds >= last_crossing::FIRST_ACT_END
            ? 143.0f
            : 143.0f * std::clamp(seconds / last_crossing::FIRST_ACT_END,
                                  0.0f, 1.0f);

        Stage stage(width, height, 1, stageTime, 'd');
        last_crossing::scene(stage, seconds);
        stage.emit();
    }
    return 0;
}