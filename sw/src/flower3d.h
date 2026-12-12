#ifndef FLOWER3D_H
#define FLOWER3D_H

#include <cstdint>
#include <vector>

namespace FLOWER3D {

constexpr float FPS = 24.0f;
constexpr float SPIN_SPEED = 0.075f;
constexpr float TILT = 0.60f;
constexpr float CAM_DIST = 1.0f;
constexpr float PIVOT_Y = 0.20f;

extern const char MESSAGE[];
extern const char SHADE[];
extern const char PETAL_SHADE[];

extern const float LIGHT_DIR[3];

extern const uint8_t WHITE[];
extern const uint8_t PINK[];
extern const uint8_t RED[];
extern const uint8_t PURPLE[];
extern const uint8_t YELLOW[];
extern const uint8_t ORANGE[];
extern const uint8_t GOLD_CENTER[];
extern const uint8_t DARK_CENTER[];
extern const uint8_t GREENS[];
extern const uint8_t PAPER[];
extern const uint8_t RIBBON[];
extern const uint8_t HEART_COLORS[];
extern const uint8_t MSG_COLORS[];

constexpr int WHITE_COUNT = 6;
constexpr int PINK_COUNT = 7;
constexpr int RED_COUNT = 6;
constexpr int PURPLE_COUNT = 6;
constexpr int YELLOW_COUNT = 6;
constexpr int ORANGE_COUNT = 6;
constexpr int GOLD_CENTER_COUNT = 5;
constexpr int DARK_CENTER_COUNT = 5;
constexpr int GREENS_COUNT = 8;
constexpr int PAPER_COUNT = 6;
constexpr int RIBBON_COUNT = 6;
constexpr int HEART_COLOR_COUNT = 6;
constexpr int MSG_COUNT = 10;

struct DiscType {
    const uint8_t* petals;
    int palette_count;
    const uint8_t* center;
    int center_count;
    int petal_count;
};

extern const DiscType DISC_TYPES[];
constexpr int DISC_TYPE_COUNT = 6;

struct TulipColor {
    const uint8_t* colors;
    int color_count;
};

extern const TulipColor TULIP_COLORS[];
constexpr int TULIP_COLOR_COUNT = 3;

struct Vec3 {
    float x, y, z;
};

struct Basis {
    Vec3 u, v;
};

Vec3 norm(const Vec3& v);
Vec3 cross(const Vec3& a, const Vec3& b);
Basis basis(const Vec3& axis);
Vec3 add(const Vec3& p, const Vec3& d, float k);

struct Point {
    Vec3 position;
    Vec3 normal;
    const uint8_t* palette;
    int palette_count;
    float tone;
    bool two_sided;
    char override_char;
};

struct Flower {
    Vec3 position;
    bool is_tulip;
    const uint8_t* petals;
    int petal_palette_count;
    const uint8_t* center;
    int center_count;
    int petal_count;
    float size;
    float rotation;
};

struct Baby {
    Vec3 position;
    float phase;
};

struct Sparkle {
    Vec3 position;
    float phase;
    float speed;
};

struct Scene {
    std::vector<Point> pts;
    std::vector<Flower> flowers;
    std::vector<Baby> babies;
    std::vector<Sparkle> sparkles;
};

struct Proj2D {
    int x, y;
    float zt;
};

struct Proj2D_f {
    float x, y, zt, f;
};

uint8_t ansi256_to_rgb332(uint8_t index);
uint16_t rgb332_to_rgb444(uint8_t rgb332);

Scene build_scene();
void render(const Scene& scene, float t, int cols, int rows);

Proj2D project(const Vec3& pos, float ca, float sa, float ct, float st,
               float cx, float cy, float scale, float sx_scale);
Proj2D_f project_f(const Vec3& pos, float ca, float sa, float ct, float st,
                   float cx, float cy, float scale, float sx_scale);

void plot(int col, int row, float z, char ch, uint8_t color,
          int view_rows, int cols,
          std::vector<std::vector<uint8_t>>& colors,
          std::vector<std::vector<char>>& chars,
          std::vector<std::vector<float>>& zbuf);

} // namespace FLOWER3D

#endif
