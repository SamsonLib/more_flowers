#include <cstdint>
#include <raylib.h>
#include <raymath.h>
#include <vector>
#include <unordered_set>
#include <algorithm>

struct Flower {
    Vector3 color = {0, 0, 0};
};

class FastRNG {
private:
    uint64_t state;
public:
    FastRNG(uint64_t seed = GetRandomValue(0, 999999999)) : state(seed) {}

    uint32_t next() {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        return state;
    }

    int range(int max) {
        return next() % (max + 1);
    }

    float randf() {
        return (next() & 0xFFFFFF) / 16777216.0f;
    }
};

class Field {
private:
    int w, h;

    std::vector<Flower> flowers;
    std::vector<Color> pixels;
    std::vector<char> isFilled;

    std::unordered_set<int> frontier;
    FastRNG rng;

    Texture2D renderTex;

    int dirtyMinX, dirtyMinY, dirtyMaxX, dirtyMaxY;
    bool hasDirtyRegion;

    static constexpr int DX[8] = {-1, 1, 0, 0, -1, -1, 1, 1};
    static constexpr int DY[8] = { 0, 0,-1, 1, -1,  1,-1, 1};


    float mutationRate = rng.randf() / 10;

    inline int idxf(int x, int y) const { return y * w + x; }

    inline void getXY(int i, int& x, int& y) const {
        y = i / w;
        x = i % w;
    }

    bool hasEmptyNeighbor(int x, int y) const {
        for (int d = 0; d < 8; ++d) {
            int nx = x + DX[d];
            int ny = y + DY[d];
            if (nx < 0 || nx >= w || ny < 0 || ny >= h) continue;
            if (!isFilled[idxf(nx, ny)]) return true;
        }
        return false;
    }

    void markDirty(int x, int y) {
        if (!hasDirtyRegion) {
            dirtyMinX = dirtyMaxX = x;
            dirtyMinY = dirtyMaxY = y;
            hasDirtyRegion = true;
        } else {
            dirtyMinX = std::min(dirtyMinX, x);
            dirtyMinY = std::min(dirtyMinY, y);
            dirtyMaxX = std::max(dirtyMaxX, x);
            dirtyMaxY = std::max(dirtyMaxY, y);
        }
    }

    void plant(int x, int y, Vector3 color) {
        int i = idxf(x, y);
        if (isFilled[i]) return;

        isFilled[i] = 1;
        flowers[i].color = color;
        pixels[i] = {
            (unsigned char)(color.x * 255),
            (unsigned char)(color.y * 255),
            (unsigned char)(color.z * 255),
            255
        };

        markDirty(x, y);

        if (hasEmptyNeighbor(x, y)) {
            frontier.insert(i);
        }

        for (int d = 0; d < 8; ++d) {
            int nx = x + DX[d];
            int ny = y + DY[d];
            if (nx < 0 || nx >= w || ny < 0 || ny >= h) continue;

            int nidx = idxf(nx, ny);
            if (!isFilled[nidx]) continue;

            if (hasEmptyNeighbor(nx, ny)) {
                frontier.insert(nidx);
            } else {
                frontier.erase(nidx);
            }
        }
    }

public:
    Field(int width, int height) : w(width), h(height), hasDirtyRegion(false) {
        int size = width * height;
        flowers.resize(size);
        pixels.resize(size, BLACK);
        isFilled.resize(size, 0);

        frontier.reserve(10000);

        auto img = GenImageColor(width, height, BLACK);
        renderTex = LoadTextureFromImage(img);
        UnloadImage(img);
        SetTextureFilter(renderTex, TEXTURE_FILTER_POINT);
    }

    ~Field() { UnloadTexture(renderTex); }

    void init() {
        for (int i = 0; i < 19; ++i) {
            plant(rng.range(w-1), rng.range(h-1), {
                rng.randf(),
                rng.randf(),
                rng.randf()
            });
        }
    }

    void reset() {
        std::fill(isFilled.begin(), isFilled.end(), 0);
        std::fill(pixels.begin(), pixels.end(), BLACK);
        frontier.clear();
        hasDirtyRegion = false;

        // Re-seed RNG for variety
        rng = FastRNG(GetRandomValue(0, 999999999));
        mutationRate = rng.randf() / 10;

        // Mark entire texture as dirty
        dirtyMinX = dirtyMinY = 0;
        dirtyMaxX = w - 1;
        dirtyMaxY = h - 1;
        hasDirtyRegion = true;

        init();
    }

    void plantAtMouse(int x, int y) {
        if (x >= 0 && x < w && y >= 0 && y < h) {
            plant(x, y, {
                rng.randf(),
                rng.randf(),
                rng.randf()
            });
        }
    }

    void step(int iterations = 500) {
        for (int iter = 0; iter < iterations; ++iter) {
            std::vector<int> frontierCopy(frontier.begin(), frontier.end());

            int samplesToProcess = std::max(1, (int)(frontierCopy.size() * 0.7f));

            for (int idx = 0; idx < samplesToProcess; ++idx) {
                if (frontierCopy.empty()) break;

                int i = frontierCopy[rng.range(frontierCopy.size() - 1)];

                if (frontier.find(i) == frontier.end()) continue;

                int x, y;
                getXY(i, x, y);

                int dir = rng.range(7);
                int nx = x + DX[dir];
                int ny = y + DY[dir];

                if (nx < 0 || nx >= w || ny < 0 || ny >= h) continue;
                int nidx = idxf(nx, ny);
                if (isFilled[nidx]) continue;

                Vector3 c = flowers[i].color;

                if (rng.randf()) {
                    auto mf = (rng.randf() * 2.0f - 1.0f);
                    Vector3 nc = {
                        Clamp(c.x + mf * (mutationRate * rng.randf()), 0.0f, 1.0f),
                        Clamp(c.y + mf * (mutationRate * rng.randf()), 0.0f, 1.0f),
                        Clamp(c.z + mf * (mutationRate * rng.randf()), 0.0f, 1.0f)
                    };
                    plant(nx, ny, nc);
                } else {
                    Vector3 nc = {
                        Clamp(c.x + (rng.randf() * 2.0f - 1.0f) * (mutationRate * rng.randf()), 0.0f, 1.0f),
                        Clamp(c.y + (rng.randf() * 2.0f - 1.0f) * (mutationRate * rng.randf()), 0.0f, 1.0f),
                        Clamp(c.z + (rng.randf() * 2.0f - 1.0f) * (mutationRate * rng.randf()), 0.0f, 1.0f)
                    };
                    plant(nx, ny, nc);
                }
            }
        }
    }

    void draw() {
        if (hasDirtyRegion) {
            int padding = 2;
            int x = Clamp(dirtyMinX - padding, 0, w - 1);
            int y = Clamp(dirtyMinY - padding, 0, h - 1);
            int rw = Clamp(dirtyMaxX - dirtyMinX + 1 + padding * 2, 1, w - x);
            int rh = Clamp(dirtyMaxY - dirtyMinY + 1 + padding * 2, 1, h - y);

            Rectangle rec = {(float)x, (float)y, (float)rw, (float)rh};

            std::vector<Color> dirtyPixels(rw * rh);
            for (int dy = 0; dy < rh; ++dy) {
                for (int dx = 0; dx < rw; ++dx) {
                    dirtyPixels[dy * rw + dx] = pixels[idxf(x + dx, y + dy)];
                }
            }

            UpdateTextureRec(renderTex, rec, dirtyPixels.data());
            hasDirtyRegion = false;
        }

        DrawTexture(renderTex, 0, 0, WHITE);
    }

    int getFrontierSize() const { return frontier.size(); }
};

int main() {
    constexpr int width = 1920;
    constexpr int height = 1080;

    SetConfigFlags(FLAG_FULLSCREEN_MODE);
    InitWindow(width, height, "Flowers - Interactive");

    auto field = Field(width, height);
    field.init();

    while (!WindowShouldClose()) {
        // Handle R key for reset
        if (IsKeyPressed(KEY_R)) {
            field.reset();
        }

        // Handle mouse dragging to plant seeds
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            Vector2 mousePos = GetMousePosition();
            field.plantAtMouse((int)mousePos.x, (int)mousePos.y);
        }

        field.step();

        BeginDrawing();
        ClearBackground(BLACK);
        field.draw();
        EndDrawing();
    }

    CloseWindow();
}
