#include <raylib.h>
#include <raymath.h>
#include <vector>

struct Flower {
    Vector3 color = {0, 0, 0};
};

class Field {
private:
    int w, h;

    std::vector<Flower> flowers;
    std::vector<Color> pixels;
    std::vector<char> isFilled;

    float t = 0;

    Texture2D renderTex;

    static constexpr int DX[8] = {-1, 1, 0, 0, -1, -1, 1, 1};
    static constexpr int DY[8] = { 0, 0,-1, 1, -1,  1,-1, 1};

    float mutationRate = 0.01f;

    inline int idx(int x, int y) const { return y * w + x; }

    void plant(int x, int y, Vector3 color) {
        int i = idx(x, y);
        // if (isFilled[i]) return;

        isFilled[i] = 1;
        flowers[i].color = color;
        pixels[i] = {
            (unsigned char)(color.x * 255),
            (unsigned char)(color.y * 255),
            (unsigned char)(color.z * 255),
            255
        };
    }

    // Vector2 direction_field(Vector2 pos) {
    //     Vector2 center = { 960.0f, 540.0f };
    //     Vector2 p = pos - center;
    //
    //     float r = std::sqrt(std::abs(p.x * p.x + p.y * p.y)) + 0.0001f;
    //
    //     // Base vortex (perpendicular to radius)
    //     Vector2 vortex = { -p.y / r, p.x / r };
    //
    //     // Radial wave modulation
    //     float wave = std::sin(r * 0.02f);
    //
    //     // Blend vortex with outward push
    //     Vector2 radial = { p.x / r, p.y / r };
    //
    //     Vector2 dir = {
    //         vortex.x + radial.x * wave * 0.5f,
    //         vortex.y + radial.y * wave * 0.5f
    //     };
    //
    //     // Normalize
    //     // float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
    //     return { dir.x / 100, dir.y /100 };
    // }

    //Vector2 direction_field(Vector2 pos) {
    //    float scale = 0.005f;
    //
    //    float x = pos.x * scale;
    //    float y = pos.y * scale;
    //
    //    float angle =
    //        std::sin(x + std::sin(y)) +
    //        std::cos(y + std::sin(x));
    //
    //    return {
    //        std::cos(angle),
    //        std::sin(angle)
    //    };
    //}

    //Vector2 direction_field(Vector2 pos) {
    //    float scale = 0.0001f;
    //
    //    float x = pos.x * scale;
    //    float y = pos.y * scale;
    //
    //    float angle =
    //        std::sin(x + t * 0.7f) +
    //        std::cos(y - t * 0.5f) +
    //        std::sin((x + y) * 0.5f + t * 0.3f);
    //
    //    return {
    //        std::cos(angle),
    //        std::sin(angle)
    //    };
    //}

    //Vector2 direction_field(Vector2 pos) {
    //    float scale = 0.0035f;
    //
    //    float x = pos.x * scale;
    //    float y = pos.y * scale;
    //
    //    // Time-warped coordinates
    //    float tx = x + 0.6f * std::sin(t * 0.4f + y);
    //    float ty = y + 0.6f * std::cos(t * 0.3f + x);
    //
    //    // Interfering waves
    //    float a = std::sin(tx * 1.3f + t * 0.8f);
    //    float b = std::cos(ty * 1.7f - t * 0.6f);
    //
    //    // Nonlinear phase coupling
    //    float angle = std::sin(a + b) + std::cos(a - b);
    //
    //    return {
    //        std::cos(angle),
    //        std::sin(angle)
    //    };
    //}

    // Vector2 direction_field(Vector2 pos) {
    //     float scale = 0.006f;
    //
    //     float x = pos.x * scale;
    //     float y = pos.y * scale;
    //
    //     // Phase-shifted oscillators
    //     float a = std::sin(x + t);
    //     float b = std::sin(y - t * 1.1f);
    //     float c = std::sin(x + y + t * 0.7f);
    //     float d = std::cos(x - y - t * 0.9f);
    //
    //     // Symmetric mixing (no dominant axis)
    //     float angle =
    //         a * b +
    //         c * d;
    //
    //     return {
    //         std::cos(angle),
    //         std::sin(angle)
    //     };
    // }

    // Vector2 direction_field(Vector2 pos) {
    //     float scale = 0.005f;
    //
    //     float x = pos.x * scale;
    //     float y = pos.y * scale;
    //
    //     // Build a symmetric vector field
    //     float vx =
    //         std::sin(y + t) +
    //         std::cos(x - t * 0.7f) +
    //         std::sin(x + y + t * 0.3f);
    //
    //     float vy =
    //         std::sin(x - t) +
    //         std::cos(y + t * 0.9f) -
    //         std::sin(x - y - t * 0.4f);
    //
    //     // Convert to angle (no directional bias)
    //     float angle = std::atan2(vy, vx);
    //
    //     return {
    //         std::cos(angle),
    //         std::sin(angle)
    //     };
    // }

    //Vector2 direction_field(Vector2 pos) {
    //    float s1 = 0.0025f;
    //    float s2 = 0.006f;
    //    float s3 = 0.013f;
    //
    //    float x1 = pos.x * s1;
    //    float y1 = pos.y * s1;
    //
    //    float x2 = pos.x * s2;
    //    float y2 = pos.y * s2;
    //
    //    float x3 = pos.x * s3;
    //    float y3 = pos.y * s3;
    //
    //    // Time-warped domains
    //    float w1x = x1 + std::sin(t * 0.4f + y1);
    //    float w1y = y1 + std::cos(t * 0.3f + x1);
    //
    //    float w2x = x2 + std::sin(t * 0.7f - y2 * 1.3f);
    //    float w2y = y2 + std::cos(t * 0.6f + x2 * 1.1f);
    //
    //    float w3x = x3 + std::sin(t * 1.1f + y3 * 0.9f);
    //    float w3y = y3 + std::cos(t * 0.9f - x3 * 1.2f);
    //
    //    // Independent chaotic components
    //    float vx =
    //        std::sin(w1y + t) +
    //        std::cos(w2x - t * 1.3f) +
    //        std::sin(w3x + w3y);
    //
    //    float vy =
    //        std::cos(w1x - t) +
    //        std::sin(w2y + t * 1.1f) -
    //        std::cos(w3x - w3y);
    //
    //    // Nonlinear cross-coupling
    //    float cx = std::sin(vx * vy + t * 0.5f);
    //    float cy = std::cos(vy - vx - t * 0.4f);
    //
    //    float angle = std::atan2(vy + cy, vx + cx);
    //
    //    return {
    //        std::cos(angle),
    //        std::sin(angle)
    //    };
    //}
    //
    Vector2 direction_field(Vector2 pos) {
        return {0, 0};
    }


    static inline Vector2 dir_to_vec(int d) {
        return { (float)DX[d], (float)DY[d] };
    }
    int biased_dir(int x, int y) {
        auto field = direction_field({(float)x, (float)y});

        float bestScore = -1e9f;
        int bestDir = 0;

        for (int d = 0; d < 8; d++) {
            auto v = dir_to_vec(d);

            float len = (v.x != 0 && v.y != 0) ? 1.41421356f : 1.0f;
            v.x /= len;
            v.y /= len;

            float score = field.x * v.x + field.y * v.y;

            score += GetRandomValue(0, 1000) * 0.0005f;

            if (score > bestScore) {
                bestScore = score;
                bestDir = d;
            }
        }
        return bestDir;
    }

public:
    Field(int width, int height) : w(width), h(height) {
        int size = width * height;
        flowers.resize(size);
        pixels.resize(size, BLACK);
        isFilled.resize(size, 0);

        auto img = GenImageColor(width, height, BLACK);
        renderTex = LoadTextureFromImage(img);
        UnloadImage(img);
        SetTextureFilter(renderTex, TEXTURE_FILTER_POINT);
    }

    ~Field() { UnloadTexture(renderTex); }

    void init() {
        int rows = 3;
        int cols = 6;

        float marginX = w / (cols + 1); // width of each cell
        float marginY = h / (rows + 1); // height of each cell
        int i = 0;
        Vector3 colors[] = {
            {0,   0,   0.5},
            {0,   0,   1},
            {0,   0.5, 0},
            {0,   0.5, 0.5},
            {0,   0.5, 1},
            {0,   1,   0},
            {0,   1,   0.5},
            {0,   1,   1},
            {0.5, 0,   0},
            {0.5, 0,   0.5},
            {0.5, 0,   1},
            {0.5, 0.5, 0},
            {0.5, 0.5, 0.5},
            {0.5, 0.5, 1},
            {0.5, 1,   0},
            {0.5, 1,   0.5},
            {0.5, 1,   1},
            {1,   0,   0.5}
        };

        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                // normalized grid position [0, 1]
                float nx = (float)c / (cols - 1);
                float ny = (float)r / (rows - 1);

                // push outer points to edges, expand middle
                float fx = 0.5f - 0.5f * cos(nx * 3.1415926f); // sin-ease
                float fy = 0.5f - 0.5f * cos(ny * 3.1415926f);

                float cx = fx * w;
                float cy = fy * h;

                // random offset within smaller cell
                float offsetX = ((float)GetRandomValue(0, 10000) / 10000 - 0.5f) * (w / (cols + 1)) * 0.5f;
                float offsetY = ((float)GetRandomValue(0, 10000) / 10000 - 0.5f) * (h / (rows + 1)) * 0.5f;

                float x = Clamp(cx + offsetX, 0, w - 1);
                float y = Clamp(cy + offsetY, 0, h - 1);

                plant(x, y, colors[i]); // cycle through 18 colors
                i++;
            }
        }

    }



    void step(float dt) {
        t += dt;
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                int i = idx(x, y);
                if (!isFilled[i]) continue;

                //int dir = biased_dir(x, y);
                int dir = GetRandomValue(0, 7);
                int nx = x + DX[dir];
                int ny = y + DY[dir];

                if (nx < 0 || nx >= w || ny < 0 || ny >= h) continue;
                int nidx = idx(nx, ny);
                if (isFilled[nidx]) continue;

                Vector3 c = flowers[i].color;
                Vector3 nc = {
                    Clamp(c.x + (GetRandomValue(0, 2000) / 1000.0f - 1.0f) * mutationRate, 0.0f, 1.0f),
                    Clamp(c.y + (GetRandomValue(0, 2000) / 1000.0f - 1.0f) * mutationRate, 0.0f, 1.0f),
                    Clamp(c.z + (GetRandomValue(0, 2000) / 1000.0f - 1.0f) * mutationRate, 0.0f, 1.0f)
                };
                //auto mutValue = (GetRandomValue(0, 2000) / 1000.0f - 1.0f);
                //Vector3 nc = {
                //    Clamp(c.x + mutValue * mutationRate, 0.0f, 1.0f),
                //    Clamp(c.y + mutValue * mutationRate, 0.0f, 1.0f),
                //    Clamp(c.z + mutValue * mutationRate, 0.0f, 1.0f)
                //};
                plant(nx, ny, nc);
            }
        }

    }

    void draw() {
        UpdateTexture(renderTex, pixels.data());
        DrawTexture(renderTex, 0, 0, WHITE);
    }
};

int main() {
    constexpr int width = 1920;
    constexpr int height = 1080;

    SetConfigFlags(FLAG_FULLSCREEN_MODE);
    InitWindow(width, height, "Flowers");

    auto field = Field(width, height);
    field.init();

    while (!WindowShouldClose()) {
        auto dt = GetFrameTime();
        field.step(dt);
        BeginDrawing();
        ClearBackground(BLACK);
        field.draw();
        EndDrawing();
    }

    CloseWindow();
}
