#include "flower3d.h"

#include "xparameters.h"
#include "xil_io.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <random>
#include <vector>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#ifndef BRAM_BASE
#define BRAM_BASE XPAR_AXI_BRAM_CTRL_0_BASEADDR
#endif

namespace FLOWER3D {

// -----------------------------------------------------------------------------
// Configuration and palettes
// -----------------------------------------------------------------------------

const char MESSAGE[] = "for you <3";
const char SHADE[] = ".:-=+*%@";
const char PETAL_SHADE[] = "+*#%";

const uint8_t WHITE[]       = {244, 248, 251, 254, 255, 231};
const uint8_t PINK[]        = {125, 162, 168, 205, 211, 218, 225};
const uint8_t RED[]         = {52, 88, 124, 160, 196, 203};
const uint8_t PURPLE[]      = {54, 91, 97, 134, 140, 183};
const uint8_t YELLOW[]      = {136, 178, 214, 220, 226, 229};
const uint8_t ORANGE[]      = {130, 166, 202, 208, 214, 216};
const uint8_t GOLD_CENTER[] = {94, 136, 178, 214, 220};
const uint8_t DARK_CENTER[] = {52, 58, 94, 130, 136};
const uint8_t GREENS[]      = {22, 28, 28, 34, 35, 71, 77, 114};
const uint8_t PAPER[]       = {101, 144, 187, 223, 230, 231};
const uint8_t RIBBON[]      = {88, 125, 161, 197, 204, 211};
const uint8_t HEART_COLORS[]= {161, 197, 204, 205, 211, 218};
const uint8_t MSG_COLORS[]  = {161, 168, 205, 211, 218, 225, 218, 211, 205, 168};

const DiscType DISC_TYPES[] = {
    {WHITE,  WHITE_COUNT,  GOLD_CENTER, GOLD_CENTER_COUNT, 13},
    {PINK,   PINK_COUNT,   GOLD_CENTER, GOLD_CENTER_COUNT, 8},
    {RED,    RED_COUNT,    DARK_CENTER, DARK_CENTER_COUNT, 6},
    {PURPLE, PURPLE_COUNT, GOLD_CENTER, GOLD_CENTER_COUNT, 7},
    {YELLOW, YELLOW_COUNT, DARK_CENTER, DARK_CENTER_COUNT, 12},
    {ORANGE, ORANGE_COUNT, DARK_CENTER, DARK_CENTER_COUNT, 9}
};

const TulipColor TULIP_COLORS[] = {
    {RED, RED_COUNT},
    {PINK, PINK_COUNT},
    {YELLOW, YELLOW_COUNT}
};

const float LIGHT_DIR[3] = {
    -0.45f / std::sqrt(0.45f*0.45f + 0.60f*0.60f + 0.66f*0.66f),
     0.60f / std::sqrt(0.45f*0.45f + 0.60f*0.60f + 0.66f*0.66f),
     0.66f / std::sqrt(0.45f*0.45f + 0.60f*0.60f + 0.66f*0.66f)
};

// -----------------------------------------------------------------------------
// Small helpers
// -----------------------------------------------------------------------------

static float clamp01(float value) {
    return std::max(0.0f, std::min(0.999f, value));
}

static int palette_index(float brightness, int count) {
    if (count <= 0) return 0;
    int index = static_cast<int>(clamp01(brightness) * count);
    return std::max(0, std::min(count - 1, index));
}

static void add_point(std::vector<Point>& points,
                      const Vec3& position,
                      const Vec3& normal,
                      const uint8_t* palette,
                      int palette_count,
                      float tone,
                      bool two_sided,
                      char override_char = '\0') {
    Point p;
    p.position = position;
    p.normal = normal;
    p.palette = palette;
    p.palette_count = palette_count;
    p.tone = tone;
    p.two_sided = two_sided;
    p.override_char = override_char;
    points.push_back(p);
}


// Convert an xterm 256-color palette index to RGB332.
uint8_t ansi256_to_rgb332(uint8_t index) {
    int r, g, b;

    // Standard 16-color ANSI palette.
    // The flower palettes currently use indices >= 16.
    static const uint8_t ansi16[16][3] = {
        {  0,   0,   0}, {205,   0,   0},
        {  0, 205,   0}, {205, 205,   0},
        {  0,   0, 238}, {205,   0, 205},
        {  0, 205, 205}, {229, 229, 229},
        {127, 127, 127}, {255,   0,   0},
        {  0, 255,   0}, {255, 255,   0},
        { 92,  92, 255}, {255,   0, 255},
        {  0, 255, 255}, {255, 255, 255}
    };

    if (index < 16) {
        r = ansi16[index][0];
        g = ansi16[index][1];
        b = ansi16[index][2];
    }
    else if (index < 232) {
        // 6x6x6 RGB color cube.
        static const int levels[6] = {
            0, 95, 135, 175, 215, 255
        };

        const int i = index - 16;

        r = levels[i / 36];
        g = levels[(i / 6) % 6];
        b = levels[i % 6];
    }
    else {
        // 24 grayscale values.
        const int gray = 8 + (index - 232) * 10;

        r = gray;
        g = gray;
        b = gray;
    }

    // Quantize RGB888 into RGB332.
    const uint8_t r3 = (r * 7 + 127) / 255;
    const uint8_t g3 = (g * 7 + 127) / 255;
    const uint8_t b2 = (b * 3 + 127) / 255;

    return static_cast<uint8_t>(
        (r3 << 5) | (g3 << 2) | b2
    );
}


uint16_t rgb332_to_rgb444(uint8_t rgb332) {
    const uint16_t r3 = (rgb332 >> 5) & 0x07;
    const uint16_t g3 = (rgb332 >> 2) & 0x07;
    const uint16_t b2 = rgb332 & 0x03;

    const uint16_t r4 = (r3 << 1) | (r3 >> 2);
    const uint16_t g4 = (g3 << 1) | (g3 >> 2);
    const uint16_t b4 = (b2 << 2) | b2;

    return static_cast<uint16_t>((r4 << 8) | (g4 << 4) | b4);
}

Vec3 norm(const Vec3& v) {
    const float magnitude = std::sqrt(v.x*v.x + v.y*v.y + v.z*v.z);
    if (magnitude <= 1.0e-8f) return {0.0f, 0.0f, 0.0f};
    return {v.x/magnitude, v.y/magnitude, v.z/magnitude};
}

Vec3 cross(const Vec3& a, const Vec3& b) {
    return {
        a.y*b.z - a.z*b.y,
        a.z*b.x - a.x*b.z,
        a.x*b.y - a.y*b.x
    };
}

Basis basis(const Vec3& axis) {
    const Vec3 helper = (std::fabs(axis.y) < 0.9f)
        ? Vec3{0.0f, 1.0f, 0.0f}
        : Vec3{1.0f, 0.0f, 0.0f};

    const Vec3 u = norm(cross(helper, axis));
    const Vec3 v = cross(axis, u);
    return {u, v};
}

Vec3 add(const Vec3& p, const Vec3& d, float k) {
    return {p.x + d.x*k, p.y + d.y*k, p.z + d.z*k};
}

// -----------------------------------------------------------------------------
// Scene construction -- port of the original Python build_scene()
// -----------------------------------------------------------------------------

Scene build_scene() {
    // Fixed seed makes the scene repeatable between boots.
    std::mt19937 rng(21);
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);

    const auto uniform = [&rng, &unit](float lo, float hi) -> float {
        return lo + (hi - lo) * unit(rng);
    };

    Scene scene;
    scene.pts.reserve(12000);
    scene.flowers.reserve(10);
    scene.babies.reserve(90);
    scene.sparkles.reserve(30);

    const Vec3 neck = {0.0f, -0.12f, 0.0f};
    const Vec3 center = {0.0f, 0.12f, 0.0f};
    const float radius = 0.64f;
    const int flower_count = 10;
    const float golden_angle = static_cast<float>(M_PI * (3.0 - std::sqrt(5.0)));

    struct Head {
        Vec3 position;
        Vec3 axis;
    };
    std::vector<Head> heads;
    heads.reserve(flower_count);

    // Flower head positions distributed using the golden angle.
    for (int i = 0; i < flower_count; ++i) {
        const float fraction = static_cast<float>(i) / (flower_count - 1);
        const float elevation = static_cast<float>(M_PI / 180.0) *
            (88.0f - 60.0f * std::sqrt(fraction));
        const float azimuth = i * golden_angle;

        const Vec3 direction = {
            std::cos(elevation) * std::cos(azimuth),
            std::sin(elevation),
            std::cos(elevation) * std::sin(azimuth)
        };

        Head head;
        head.position = add(center, direction, radius * uniform(0.92f, 1.05f));
        head.axis = norm(direction);
        heads.push_back(head);
    }

    const int tulip_slots[2] = {3, 8};
    int disc_index = 0;

    for (int idx = 0; idx < flower_count; ++idx) {
        const Vec3 pos = heads[idx].position;
        const Vec3 axis = heads[idx].axis;
        const Vec3 base = add(pos, axis, -0.03f);

        // Stem from the flower head to the wrapping neck.
        const Vec3 stem_normal = {axis.x, 0.0f, axis.z};
        for (int j = 0; j < 70; ++j) {
            const float t = static_cast<float>(j) / 69.0f;
            const Vec3 p = {
                base.x + (neck.x - base.x)*t,
                base.y + (neck.y - base.y)*t,
                base.z + (neck.z - base.z)*t
            };
            add_point(scene.pts, p, stem_normal, GREENS, GREENS_COUNT,
                      -0.15f, true);
        }

        const bool is_tulip = (idx == tulip_slots[0] || idx == tulip_slots[1]);
        Flower flower = {};
        flower.position = pos;
        flower.is_tulip = is_tulip;

        if (is_tulip) {
            const int tulip_index = (idx == tulip_slots[0]) ? 0 : 1;
            const TulipColor& tulip = TULIP_COLORS[tulip_index % TULIP_COLOR_COUNT];
            flower.petals = tulip.colors;
            flower.petal_palette_count = tulip.color_count;
            flower.center = nullptr;
            flower.center_count = 0;
            flower.petal_count = 0;
            flower.size = 0.11f;
            flower.rotation = uniform(0.0f, 6.28f);
        } else {
            const DiscType& disc = DISC_TYPES[disc_index % DISC_TYPE_COUNT];
            ++disc_index;
            flower.petals = disc.petals;
            flower.petal_palette_count = disc.palette_count;
            flower.center = disc.center;
            flower.center_count = disc.center_count;
            flower.petal_count = disc.petal_count;
            flower.size = uniform(0.12f, 0.14f);
            flower.rotation = uniform(0.0f, 6.28f);
        }
        scene.flowers.push_back(flower);
    }

    // Eight leaves, each represented by a grid of surface points.
    for (int i = 0; i < 8; ++i) {
        const float a = (i + 0.4f) / 8.0f * 2.0f * static_cast<float>(M_PI);
        const float c = std::cos(a);
        const float s = std::sin(a);
        const Vec3 base = {0.26f*c, 0.30f, 0.26f*s};
        const Vec3 d = norm({c, 0.15f, s});
        const Vec3 side = {-s, 0.0f, c};
        const Vec3 n = norm(cross(side, d));
        const float length = 0.30f;
        const float width = 0.07f;

        for (int ti = 0; ti < 32; ++ti) {
            const float t = static_cast<float>(ti) / 31.0f;
            for (int wi = -5; wi <= 5; ++wi) {
                const float w = static_cast<float>(wi) / 5.0f;
                const float curl = 0.025f*w*w;
                const Vec3 p = {
                    base.x + d.x*length*t + side.x*width*std::sin(static_cast<float>(M_PI)*t)*w + n.x*curl,
                    base.y + d.y*length*t - 0.10f*t*t + n.y*curl,
                    base.z + d.z*length*t + side.z*width*std::sin(static_cast<float>(M_PI)*t)*w + n.z*curl
                };
                add_point(scene.pts, p, n, GREENS, GREENS_COUNT,
                          (wi == 0) ? -0.25f : 0.0f, true);
            }
        }
    }

    // Conical wrapping paper.
    const float y0 = -0.20f;
    const float y1 = 0.30f;
    const float r0 = 0.06f;
    const float r1 = 0.36f;
    const float slope = (r1-r0)/(y1-y0);
    const int rings = 50;

    for (int i = 0; i < rings; ++i) {
        const float t = static_cast<float>(i)/(rings-1);
        const float r = r0 + (r1-r0)*t;
        const int count = std::max(8, static_cast<int>(170.0f*r));

        for (int j = 0; j < count; ++j) {
            const float ph = (static_cast<float>(j) + unit(rng)) /
                             static_cast<float>(count) * 2.0f*static_cast<float>(M_PI);
            const float c = std::cos(ph);
            const float s = std::sin(ph);
            float y = y0 + (y1-y0)*t;
            if (t > 0.9f) y += 0.03f*std::sin(9.0f*ph);
            const float fold = 0.3f*(std::fabs(std::sin(5.0f*ph))-0.6f);
            const Vec3 normal = norm({c, -slope, s});
            add_point(scene.pts, {r*c, y, r*s}, normal,
                      PAPER, PAPER_COUNT, fold, false);
        }
    }

    // Small stems visible below the wrapping.
    for (int i = 0; i < 7; ++i) {
        const float a = static_cast<float>(i)/7.0f*2.0f*static_cast<float>(M_PI);
        const float sx = 0.025f*std::cos(a);
        const float sz = 0.025f*std::sin(a);
        for (int j = 0; j < 40; ++j) {
            const float t = static_cast<float>(j)/39.0f;
            add_point(scene.pts,
                      {sx*(1.0f+1.2f*t), -0.20f-0.30f*t, sz*(1.0f+1.2f*t)},
                      {std::cos(a), 0.0f, std::sin(a)},
                      GREENS, GREENS_COUNT, -0.1f, true);
        }
    }

    // Ribbon around the wrapping.
    const float by = -0.12f;
    const float br = r0 + slope*(by-y0) + 0.01f;

    for (int j = 0; j < 90; ++j) {
        const float ph = static_cast<float>(j)/90.0f*2.0f*static_cast<float>(M_PI);
        for (int layer = -1; layer <= 1; ++layer) {
            const float dy = static_cast<float>(layer)*0.012f;
            add_point(scene.pts,
                      {br*std::cos(ph), by+dy, br*std::sin(ph)},
                      {std::cos(ph), 0.0f, std::sin(ph)},
                      RIBBON, RIBBON_COUNT, 0.0f, false);
        }
    }

    const Vec3 knot = {0.0f, by, br+0.01f};
    for (int side : {-1, 1}) {
        for (int j = 0; j < 70; ++j) {
            const float a = static_cast<float>(j)/70.0f*2.0f*static_cast<float>(M_PI);
            const float lx = static_cast<float>(side)*(0.07f+0.07f*std::cos(a));
            const float ly = 0.04f*std::sin(a) +
                0.02f*(0.07f+0.07f*std::cos(a))/0.14f;
            for (float fill : {1.0f, 0.7f}) {
                add_point(scene.pts,
                          {knot.x+lx*fill, knot.y+ly*fill, knot.z+0.01f},
                          {side*0.3f, 0.2f, 0.93f},
                          RIBBON, RIBBON_COUNT, 0.1f, true);
            }
        }

        for (int j = 0; j < 30; ++j) {
            const float t = static_cast<float>(j)/29.0f;
            add_point(scene.pts,
                      {knot.x+side*0.06f*t, knot.y-0.15f*t, knot.z-0.015f},
                      {side*0.2f, 0.0f, 0.98f},
                      RIBBON, RIBBON_COUNT,
                      -0.05f+0.05f*std::sin(t*9.0f), true);
        }
    }

    for (float dx : {-0.01f, 0.0f, 0.01f}) {
        add_point(scene.pts, {dx, by, knot.z+0.02f},
                  {0.0f, 0.0f, 1.0f}, RIBBON, RIBBON_COUNT,
                  0.2f, true, '@');
    }

    // Floating particles.
    for (int i = 0; i < 90; ++i) {
        const float a = uniform(0.0f, 2.0f*static_cast<float>(M_PI));
        const float el = uniform(0.3f, 1.4f);
        const float rr = uniform(0.40f, 0.58f);
        Baby baby;
        baby.position = {
            rr*std::cos(a)*std::cos(el),
            center.y + rr*std::sin(el),
            rr*std::sin(a)*std::cos(el)
        };
        baby.phase = uniform(0.0f, 6.28f);
        scene.babies.push_back(baby);
    }

    // Sparkles.
    for (int i = 0; i < 30; ++i) {
        const float a = uniform(0.0f, 2.0f*static_cast<float>(M_PI));
        const float rr = uniform(0.75f, 0.95f);
        Sparkle sparkle;
        sparkle.position = {
            rr*std::cos(a),
            uniform(-0.3f, 1.0f),
            rr*std::sin(a)
        };
        sparkle.phase = uniform(0.0f, 6.28f);
        sparkle.speed = uniform(1.5f, 4.0f);
        scene.sparkles.push_back(sparkle);
    }

    return scene;
}

// -----------------------------------------------------------------------------
// Projection and depth-buffer plotting
// -----------------------------------------------------------------------------

Proj2D project(const Vec3& pos, float ca, float sa, float ct, float st,
               float cx, float cy, float scale, float sx_scale) {
    const float xr = pos.x*ca - pos.z*sa;
    const float zr = pos.x*sa + pos.z*ca;
    const float yp = pos.y - PIVOT_Y;
    const float yt = yp*ct - zr*st;
    const float zt = yp*st + zr*ct;

    const float denominator = CAM_DIST - zt;
    const float f = (std::fabs(denominator) > 1.0e-6f)
        ? CAM_DIST/denominator : 1.0f;

    return {
        static_cast<int>(cx + xr*f*sx_scale),
        static_cast<int>(cy - yt*f*scale),
        zt
    };
}

Proj2D_f project_f(const Vec3& pos, float ca, float sa, float ct, float st,
                   float cx, float cy, float scale, float sx_scale) {
    const float xr = pos.x*ca - pos.z*sa;
    const float zr = pos.x*sa + pos.z*ca;
    const float yp = pos.y - PIVOT_Y;
    const float yt = yp*ct - zr*st;
    const float zt = yp*st + zr*ct;

    const float denominator = CAM_DIST - zt;
    const float f = (std::fabs(denominator) > 1.0e-6f)
        ? CAM_DIST/denominator : 1.0f;

    return {cx+xr*f*sx_scale, cy-yt*f*scale, zt, f};
}

void plot(int col, int row, float z, char ch, uint8_t color,
          int view_rows, int cols,
          std::vector<std::vector<uint8_t>>& colors,
          std::vector<std::vector<char>>& chars,
          std::vector<std::vector<float>>& zbuf) {
    // Check both coordinates before indexing. The old chained comparison
    // (0 <= col < cols) is not a valid C++ range check.
    if (row < 0 || row >= view_rows || col < 0 || col >= cols) return;
    if (z <= zbuf[row][col]) return;

    zbuf[row][col] = z;
    chars[row][col] = ch;
    colors[row][col] = color;
}

// -----------------------------------------------------------------------------
// Frame rendering
// -----------------------------------------------------------------------------

void render(const Scene& scene, float t, int cols, int rows) {
    if (cols <= 0 || rows < 3) return;

    std::vector<std::vector<char>> chars(
        rows, std::vector<char>(cols, ' '));
    std::vector<std::vector<uint8_t>> colors(
        rows, std::vector<uint8_t>(cols, 0));
    std::vector<std::vector<float>> zbuf(
        rows, std::vector<float>(cols, -1.0e9f));

    const int view_rows = rows - 2;
    const float scale = std::max(
        1.0f,
        std::min((view_rows-2)/1.45f, (cols-2)/2.7f));
    const float sx_scale = scale*2.0f;
    const float cx = cols/2.0f;
    const float cy = 1.0f+0.78f*scale;

    const float angle = t*SPIN_SPEED;
    const float ca = std::cos(angle);
    const float sa = std::sin(angle);
    const float ct = std::cos(TILT);
    const float st = std::sin(TILT);

    // General 3D geometry.
    for (const Point& point : scene.pts) {
        const Proj2D p = project(point.position, ca, sa, ct, st,
                                 cx, cy, scale, sx_scale);

        const float nxr = point.normal.x*ca - point.normal.z*sa;
        const float nzr = point.normal.x*sa + point.normal.z*ca;
        const float nyt = point.normal.y*ct - nzr*st;
        const float nzt = point.normal.y*st + nzr*ct;

        float dot = nxr*LIGHT_DIR[0] + nyt*LIGHT_DIR[1] + nzt*LIGHT_DIR[2];
        if (point.two_sided && dot < 0.0f) dot = -dot*0.55f;

        const float brightness = clamp01(
            0.25f + 0.75f*std::max(0.0f, dot) + point.tone);

        const char ch = (point.override_char != '\0')
            ? point.override_char
            : SHADE[palette_index(brightness,
                                  static_cast<int>(sizeof(SHADE)-1))];

        const uint8_t color = point.palette[
            palette_index(brightness, point.palette_count)];

        plot(p.x, p.y, p.zt, ch, color, view_rows, cols,
             colors, chars, zbuf);
    }

    // Flower heads.
    for (const Flower& flower : scene.flowers) {
        const Proj2D_f fp = project_f(
            flower.position, ca, sa, ct, st, cx, cy, scale, sx_scale);

        const float rx = flower.size*fp.f*sx_scale;
        const float ry = flower.size*fp.f*scale;
        if (rx <= 0.0f || ry <= 0.0f) continue;

        const float dim = -0.4f*(1.0f-std::min(
            1.0f, std::max(0.0f, (fp.zt+0.6f)/1.2f)));
        const float rotation = flower.rotation + angle*0.7f;
        

        const int row_start = static_cast<int>(fp.y-ry)-1;
        const int row_end = static_cast<int>(fp.y+ry)+1;
        const int col_start = static_cast<int>(fp.x-rx)-1;
        const int col_end = static_cast<int>(fp.x+rx)+1;

        for (int row = row_start; row <= row_end; ++row) {
            const float dy = (row+0.5f-fp.y)/ry;

            for (int col = col_start; col <= col_end; ++col) {
                const float dx = (col+0.5f-fp.x)/rx;

                if (!flower.is_tulip) {
                    const float s = std::sqrt(dx*dx+dy*dy);
                    if (s > 1.0f) continue;

                    if (s < 0.3f) {
                        const float b = clamp01(
                            0.55f-0.35f*dx-0.35f*dy+dim);
                        const char ch = (s < 0.17f) ? '@' : 'o';
                        const uint8_t color = flower.center[
                            palette_index(b, flower.center_count)];
                        plot(col, row, fp.zt+0.06f, ch, color,
                             view_rows, cols, colors, chars, zbuf);
                        continue;
                    }

                    const float ph = std::atan2(dy, dx);
                    const float reach = 0.32f + 0.68f*std::pow(
                        std::fabs(std::cos(
                            flower.petal_count*(ph+rotation)/2.0f)), 0.7f);
                    if (s > reach) continue;

                    const float edge = (s > reach-0.14f) ? -0.22f : 0.0f;
                    const float b = clamp01(
                        0.62f-0.22f*dx-0.28f*dy+0.12f*s+edge+dim);

                    const char ch = PETAL_SHADE[
                        palette_index(b, static_cast<int>(sizeof(PETAL_SHADE)-1))];
                    const uint8_t color = flower.petals[
                        palette_index(b, flower.petal_palette_count)];

                    plot(col, row, fp.zt+0.04f*(1.0f-s), ch, color,
                         view_rows, cols, colors, chars, zbuf);
                } else {
                    const float v = (1.0f-dy)/2.0f;
                    if (v < 0.0f || v > 1.0f) continue;

                    const float hw = 0.62f*std::sin(
                        static_cast<float>(M_PI)*0.5f*
                        std::min(1.0f, v*1.5f+0.05f));
                    if (hw <= 0.0f || std::fabs(dx) > hw) continue;

                    const float xn = dx/hw;
                    if (v > 0.72f+0.28f*std::pow(
                            std::cos(1.5f*static_cast<float>(M_PI)*xn), 2.0f))
                        continue;

                    const float seam =
                        (std::fabs(std::fabs(xn)-0.33f) < 0.12f && v > 0.3f)
                        ? -0.25f : 0.0f;
                    const float b = clamp01(0.55f-0.3f*xn+0.1f*v+seam+dim);

                    const char ch = PETAL_SHADE[
                        palette_index(b, static_cast<int>(sizeof(PETAL_SHADE)-1))];
                    const uint8_t color = flower.petals[
                        palette_index(b, flower.petal_palette_count)];

                    plot(col, row, fp.zt+0.03f, ch, color,
                         view_rows, cols, colors, chars, zbuf);
                }
            }
        }
    }

    // Floating particles.
    for (const Baby& baby : scene.babies) {
        const Proj2D p = project(
            baby.position, ca, sa, ct, st, cx, cy, scale, sx_scale);
        const bool star = std::sin(t*2.0f+baby.phase) > 0.6f;
        plot(p.x, p.y, p.zt+0.02f, star ? '*' : '`',
             star ? 231 : 255, view_rows, cols,
             colors, chars, zbuf);
    }

    // Sparkles.
    for (const Sparkle& sparkle : scene.sparkles) {
        const Proj2D p = project(
            sparkle.position, ca, sa, ct, st, cx, cy, scale, sx_scale);
        const float twinkle = std::sin(t*sparkle.speed+sparkle.phase);

        if (twinkle > 0.85f)
            plot(p.x, p.y, p.zt, '*', 231, view_rows, cols, colors, chars, zbuf);
        else if (twinkle > 0.4f)
            plot(p.x, p.y, p.zt, '+', 225, view_rows, cols, colors, chars, zbuf);
        else if (twinkle > 0.0f)
            plot(p.x, p.y, p.zt, '`', 218, view_rows, cols, colors, chars, zbuf);
    }

    // Animated message on the bottom row of the display.
    const int message_row = rows-2;
    const int message_length = static_cast<int>(sizeof(MESSAGE)-1);
    const int start = std::max(0, (cols-message_length)/2);
    const int shift = static_cast<int>(t*6.0f);

    for (int i = 0; i < message_length && start+i < cols; ++i) {
        chars[message_row][start+i] = MESSAGE[i];
        colors[message_row][start+i] = MSG_COLORS[(i+shift) % MSG_COUNT];
    }

    // Convert each RGB332 palette value to RGB444 immediately before packing
    // the 32-bit character cell written to the PL's BRAM.
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < cols; ++col) {
            const uint8_t rgb332 = ansi256_to_rgb332(colors[row][col]);
            const uint16_t foreground = rgb332_to_rgb444(rgb332);
            const uint16_t background = 0x000;
            const uint32_t cell =
                (static_cast<uint32_t>(background) << 20) |
                (static_cast<uint32_t>(foreground) << 8) |
                static_cast<uint8_t>(chars[row][col]);

            const uint32_t word_index = static_cast<uint32_t>(row*cols+col);
            Xil_Out32(static_cast<uint32_t>(BRAM_BASE) + 4U*word_index, cell);
        }
    }
}

} // namespace FLOWER3D