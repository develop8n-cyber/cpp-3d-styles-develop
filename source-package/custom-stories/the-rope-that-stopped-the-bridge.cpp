#include <tuple>
#include <numeric>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "studio.hpp"
#include "valley.hpp"

namespace rope_bridge {
using namespace culm;

constexpr float FPS = 24.0f;
constexpr float DURATION = 45.0f;
constexpr float ANIM_END = 143.0f;

struct CameraKey {
    float time;
    V eye;
    V focus;
    float scale;
};

constexpr std::array<CameraKey, 9> CAMERA{{
    {0.0f,  {-520, 440, 1660}, {20, -10, 0},      0.79f},
    {5.0f,  {-50, 250, 1080},  {230, -35, 0},     1.02f},
    {10.0f, {-350, 160, 820},  {35, -45, 0},      1.22f},
    {16.0f, {35, 120, 700},    {95, -35, 0},      1.31f},
    {23.0f, {115, 80, 520},    {80, -15, 0},      1.55f},
    {29.0f, {-30, 290, 980},   {80, -35, -5},     1.07f},
    {35.0f, {470, 250, 860},   {465, -25, 0},     1.18f},
    {41.0f, {635, 180, 680},   {620, 32, 0},      1.36f},
    {45.0f, {280, 500, 1750},  {120, -20, -35},   0.82f}
}};

float ease(float a, float b, float t) { return S(a, b, t); }
float arch(float u) { return 4.0f * u * (1.0f - u); }

float animationAt(float seconds) {
    constexpr std::array<std::array<float, 2>, 8> keys{{
        {{0.0f, 0.0f}}, {{5.0f, 3.0f}}, {{10.0f, 23.0f}}, {{20.0f, 53.0f}},
        {{25.0f, 72.0f}}, {{30.0f, 87.0f}}, {{35.0f, 105.0f}}, {{45.0f, 143.0f}}
    }};
    std::size_t i = 0;
    while (i + 1 < keys.size() && seconds > keys[i + 1][0]) ++i;
    const auto& a = keys[i];
    const auto& b = keys[std::min(i + 1, keys.size() - 1)];
    const float u = b[0] > a[0] ? S(a[0], b[0], seconds) : 0.0f;
    return mix(a[1], b[1], u);
}

CameraKey cameraAt(float seconds) {
    std::size_t i = 0;
    while (i + 1 < CAMERA.size() && seconds > CAMERA[i + 1].time) ++i;
    const CameraKey& a = CAMERA[i];
    const CameraKey& b = CAMERA[std::min(i + 1, CAMERA.size() - 1)];
    const float u = b.time > a.time ? S(a.time, b.time, seconds) : 0.0f;
    return {seconds, mix(a.eye, b.eye, u), mix(a.focus, b.focus, u),
            mix(a.scale, b.scale, u)};
}

float deckY(float u, float seconds, float tight) {
    const float x = -680.0f + 1360.0f * u;
    const float slackSag = 22.0f * arch(u) * (1.0f - tight);
    const float wave = (17.0f * (1.0f - tight) + 2.2f)
        * sn(seconds * 2.65f - x * 0.0105f);
    return -61.0f - slackSag + wave;
}

float cableY(float u, float seconds, float tight) {
    const float sag = 105.0f * arch(u) * (1.0f - tight);
    const float wave = 8.0f * (1.0f - tight)
        * sn(seconds * 2.2f - u * 8.0f);
    return 128.0f - sag + wave;
}

V cablePoint(float u, float side, float seconds, float tight) {
    return V(-680.0f + 1360.0f * u,
             cableY(u, seconds, tight), side * 67.0f);
}

void bridgeDeck(Stage& s, float seconds, float tight) {
    // The rope-and-bamboo span remains visible from bank to bank.
    for (int i = 0; i < 31; ++i) {
        const float u = float(i) / 30.0f;
        const float x = -665.0f + 1330.0f * u;
        const float y = deckY(u, seconds, tight);
        const float roll = 0.035f * sn(seconds * 2.65f - x * 0.0105f)
                         * (1.0f - tight);
        Local plank(s, pose({x, y, 0}, 0, roll, 0));
        s.box({}, {19.0f, 5.6f, 59.0f},
              i % 3 ? rgb(0x9a642d) : rgb(0xb77b3e), WOOD, 2);
        for (float z : {-48.0f, 48.0f})
            s.egg({-9.0f, 5.7f, z}, {2.5f, 1.5f, 2.5f},
                  rgb(0x4b3425), METAL, 9, 6);
    }

    for (float side : {-1.0f, 1.0f}) {
        s.tube(112, 10, FUR, rgb(0x75502f),
            [&](float u) {
                return V(-680.0f + 1360.0f * u,
                         cableY(u, seconds, tight), side * 67.0f);
            }, [&](float u) { return 5.4f + 0.8f * sn(pi * u); });

        // Lower handrail, carried by the vertical rope hangers.
        s.tube(100, 9, WOOD, rgb(0x986638),
            [&](float u) {
                return V(-680.0f + 1360.0f * u,
                         deckY(u, seconds, tight) + 75.0f, side * 67.0f);
            }, 3.8f);

        for (int i = 1; i < 22; ++i) {
            const float u = float(i) / 22.0f;
            const V low(-680.0f + 1360.0f * u,
                        deckY(u, seconds, tight) + 7.0f, side * 67.0f);
            const V high = cablePoint(u, side, seconds, tight);
            s.tube(12, 6, FUR, rgb(0x80603b),
                [&](float v) {
                    return cubic(low, low + Y * 30.0f,
                                 high - Y * 35.0f, high, v);
                }, 1.8f);
        }

        // Bank anchors and the diagonal stay-rope that takes the bridge load.
        for (float x : {-680.0f, 680.0f}) {
            const float y = x < 0 ? deckY(0.0f, seconds, tight)
                                  : deckY(1.0f, seconds, tight);
            s.stick({x, y - 8.0f, side * 67.0f},
                    {x, 225.0f, side * 67.0f}, 9.0f,
                    rgb(0x79512c), WOOD, 13);
            s.egg({x, 224.0f, side * 67.0f},
                  {14.0f, 9.0f, 14.0f}, gold, BRASS, 17, 9);
        }
    }

    // Cross-braces underneath the deck stop the bamboo boards twisting.
    for (int i = 0; i < 12; ++i) {
        const float u = (i + 0.5f) / 12.0f;
        const float x = -650.0f + 1300.0f * u;
        const float y = deckY(u, seconds, tight) - 12.0f;
        s.stick({x - 18.0f, y, -54.0f}, {x + 18.0f, y - 10.0f, 54.0f},
                3.2f, rgb(0x714b29), WOOD, 8);
    }
}

void winch(Stage& s, float seconds, float tight) {
    const float x = 122.0f;
    const float y = deckY((x + 680.0f) / 1360.0f, seconds, tight);
    const float turn = -0.55f + 2.05f * ease(18.0f, 28.0f, seconds);
    const float lock = ease(39.4f, 42.4f, seconds);
    const V centre(x, y + 46.0f, 0.0f);

    s.box({x, y + 8.0f, 0}, {69.0f, 10.0f, 48.0f},
          rgb(0x604128), WOOD, 2);
    for (float z : {-28.0f, 28.0f}) {
        s.stick({x - 36.0f, y + 12.0f, z},
                {x - 29.0f, y + 84.0f, z}, 7.0f,
                rgb(0x8f5a2c), WOOD, 12);
        s.stick({x + 36.0f, y + 12.0f, z},
                {x + 29.0f, y + 84.0f, z}, 7.0f,
                rgb(0x8f5a2c), WOOD, 12);
    }

    // A horizontal bamboo drum with metal collars and a rope wound around it.
    s.tube(54, 17, WOOD, rgb(0xa96b31),
        [&](float u) { return V(x - 38.0f + 76.0f * u, centre.y, 0); },
        21.0f, Y);
    for (float dx : {-34.0f, 34.0f}) {
        s.tube(48, 9, BRASS, gold,
            [&](float u) {
                const float a = tau * u;
                return V(x + dx, centre.y + 21.0f * cs(a),
                         21.0f * sn(a));
            }, 3.1f, X);
    }

    const float coilCount = 2.0f + 5.0f * ease(18.0f, 29.0f, seconds);
    s.tube(160, 7, FUR, pale,
        [&](float u) {
            const float a = tau * coilCount * u + turn;
            return V(x - 33.0f + 66.0f * u,
                     centre.y + 21.9f * cs(a),
                     21.9f * sn(a));
        }, 2.1f, X);

    // The lever rotates the drum; the final locking pin drops into the ratchet.
    const V leverEnd = centre + V(0, 86.0f * cs(turn), 86.0f * sn(turn));
    s.stick(centre, leverEnd, 7.2f, rgb(0x6f492b), WOOD, 13);
    s.egg(leverEnd, {9.0f, 9.0f, 9.0f}, gold, BRASS, 15, 10);
    s.tube(48, 8, BRASS, rgb(0xd9a64f),
        [&](float u) {
            const float a = tau * u;
            return V(x - 40.0f, centre.y + 29.0f * cs(a),
                     29.0f * sn(a));
        }, 2.4f, X);

    const V ratchet(x + 42.0f, centre.y, 0);
    s.egg(ratchet, {10.0f, 10.0f, 10.0f}, rgb(0x8a5b2f), METAL, 17, 11);
    s.stick(ratchet + V(0, 0, -26.0f),
            ratchet + V(0, 0, 26.0f), 4.0f, gold, BRASS, 11);
    const V pinStart(x + 70.0f, centre.y + 58.0f, 0);
    const V pinEnd(x + 42.0f, centre.y + 3.0f, 0);
    s.stick(mix(pinStart, pinEnd, lock), mix(pinStart, pinEnd, lock) + Z * 34.0f,
            4.9f, rgb(0xe7bc69), BRASS, 12);

    // The live rope enters the drum from the slack bridge support cable.
    const V ropeStart(320.0f, cableY(0.73f, seconds, tight), 67.0f);
    const V ropeEnd(x + 32.0f, centre.y + 19.0f, 0.0f);
    const float sag = 66.0f * (1.0f - tight);
    s.tube(78, 8, FUR, pale,
        [&](float u) {
            return cubic(ropeStart,
                         ropeStart + V(-65.0f, -sag, -24.0f),
                         ropeEnd + V(75.0f, -sag * 0.25f, 15.0f),
                         ropeEnd, u);
        }, 3.5f);
}

void cart(Stage& s, float seconds, float tight) {
    const float retreat = ease(7.0f, 12.0f, seconds);
    const float escape = ease(29.0f, 41.0f, seconds);
    const float x = 305.0f - 145.0f * retreat + 470.0f * escape;
    const float u = std::clamp((x + 680.0f) / 1360.0f, 0.0f, 1.0f);
    const float y = deckY(u, seconds, tight) + 24.0f;
    const float z = 0.0f;
    const float wheelTurn = seconds * (0.7f + 2.5f * escape);
    Local frame(s, pose({x, y, z}, 0.0f,
                        0.035f * sn(seconds * 2.3f) * (1.0f - tight), 0));

    s.box({}, {48.0f, 10.0f, 36.0f}, rgb(0x83532c), WOOD, 2);
    s.box({0, 25.0f, 0}, {40.0f, 17.0f, 28.0f},
          rgb(0x9c6738), WOOD, 2);
    for (float side : {-1.0f, 1.0f}) {
        s.box({0, 47.0f, side * 21.0f}, {34.0f, 4.0f, 4.0f},
              rgb(0x714526), WOOD);
        for (int i = 0; i < 4; ++i) {
            s.box({-23.0f + i * 15.0f, 70.0f, side * 18.0f},
                  {7.0f, 21.0f, 7.0f}, i % 2 ? rgb(0xa56d36) : rgb(0x80502b), WOOD);
        }
    }

    for (float axle : {-31.0f, 31.0f}) {
        for (float side : {-1.0f, 1.0f}) {
            const V wheel(axle, -19.0f, side * 35.0f);
            s.egg(wheel, {15.0f, 16.0f, 5.7f},
                  rgb(0x30251e), WOOD, 23, 15);
            s.egg(wheel + V(0, 0, side * 5.4f),
                  {5.0f, 5.0f, 2.0f}, gold, BRASS, 13, 8);
            for (int spoke = 0; spoke < 4; ++spoke) {
                const float a = wheelTurn + spoke * pi * 0.5f;
                const V p1 = wheel + V(4.0f * sn(a), 4.0f * cs(a), side * 5.2f);
                const V p2 = wheel + V(11.0f * sn(a), 12.0f * cs(a), side * 5.2f);
                s.stick(p1, p2, 1.8f, rgb(0x8b6a43), WOOD, 7);
            }
        }
    }
}

void farAnchor(Stage& s, float seconds, float tight) {
    const float failure = ease(34.5f, 40.0f, seconds);
    const float lock = ease(39.4f, 42.4f, seconds);
    const float y = deckY(1.0f, seconds, tight);

    for (float side : {-1.0f, 1.0f}) {
        const V base(675.0f, y + 8.0f, side * 67.0f);
        const V top(675.0f, 227.0f - 42.0f * failure, side * 67.0f);
        s.tube(30, 11, WOOD, rgb(0x956131),
            [&](float u) { return mix(base, top, u); }, 11.0f);
        s.egg(top, {15.0f, 11.0f, 15.0f}, gold, BRASS, 15, 9);

        // A visible split line opens at the far anchor before the lock catches.
        if (failure > 0.01f) {
            s.tube(7, 5, FUR, rgb(0x30251d),
                [&](float u) {
                    return mix(top + V(-5, -9, side * 8),
                               base + V(4, 13, side * 8), u)
                         + V(3.0f * sn(u * pi * 3.0f), 0, 0);
                }, 1.65f);
        }
    }

    // The final locking line runs from the far anchor back toward the drum.
    const V anchor(675.0f, 205.0f - 42.0f * failure, 0);
    const V lockPoint = mix(anchor + V(-46, 38, 0),
                            anchor + V(-2, -4, 0), lock);
    s.stick(lockPoint + Z * -34.0f, lockPoint + Z * 34.0f,
            5.0f, rgb(0xe0b365), BRASS, 12);
    s.tube(66, 8, FUR, pale,
        [&](float u) {
            return cubic({350.0f, 75.0f, 0},
                         {445.0f, 120.0f, 0},
                         {560.0f, 90.0f, 0}, anchor, u);
        }, 3.0f);
}

void scene(Stage& s, float seconds) {
    const float tight = ease(18.0f, 29.0f, seconds);
    const float anim = animationAt(seconds);
    s.t = anim;

    Valley valley(s);
    Reed entry(s, -1, {-226.0f, -55.0f, 18.0f}, 151.0f, 27.0f);
    Reed centre(s, 0, {51.0f, -61.0f, 0.0f}, 172.0f, 37.0f);
    Reed leftBamboo(s, 2, {-593.0f, -93.0f, -437.0f}, 141.0f, 24.0f);
    Reed rightBamboo(s, 1, {436.0f, -131.0f, -337.0f}, 147.0f, 23.0f);

    const CameraKey camera = cameraAt(seconds);
    s.cam = View(s.W, s.H, camera.eye, camera.focus, camera.scale, Y);
    s.shadows(960, {-261, 553, -330}, {-22, 49, 0}, 0.63f);

    // Oversized atmospheric sky plane prevents blank borders in the portrait frame.
    s.grid(18, 22, WALL, white, 1, 1, [](float u, float v) {
        return V(160000.0f * u - 80000.0f,
                 160000.0f * v - 80000.0f, -4765.0f);
    });

    valley.peaks();
    valley.temple({1310, -55, -1767});
    valley.flight();

    entry.build();
    centre.build();
    leftBamboo.build();
    rightBamboo.build();

    bridgeDeck(s, seconds, tight);
    winch(s, seconds, tight);
    cart(s, seconds, tight);
    farAnchor(s, seconds, tight);
    valley.grove();

    Dancer mira(s, centre, entry, true);
    mira.poseDancer();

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
            c = mix(c, pale, pattern * 0.25f)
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

    finish(s, 0.20f, 181.0f, 0.24f, 0.55f, 0.0f, 0.0f);
}
} // namespace rope_bridge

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
        const float seconds = float(frame) / rope_bridge::FPS;
        const float stageTime = rope_bridge::animationAt(seconds);
        Stage stage(width, height, 1, stageTime, 'd');
        rope_bridge::scene(stage, seconds);
        stage.emit();
    }
    return 0;
}
