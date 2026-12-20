#include "GameModules.h"
#include <cstdlib>
#include <GL/glut.h>

namespace {
    // اول map
    int gActiveMap = 1;
//3d function
    void DrawBlock3D(int gx, int gy, float height, float r, float g, float b, float size = 1.0f) {
        glColor3f(r, g, b);
        glPushMatrix();
        glTranslatef(  gx + 0.5f , height * 0.5f, -(gy + 0.5f)); //لمكعب في نص المربع مش على الحرف -قاعدة المكعب تبقى على الأرض
        glScalef(size, height, size);
        glutSolidCube(1.0);
        glPopMatrix();
    }

    void DrawRim3D(int w, int h) { //هناخد عرض الخريطه وطولها عشان نعمل الفريم حواليها
        for (int x = -1; x <= w; ++x) { // عشان الفريم يغطي كل المساحه
            DrawBlock3D(x, -1, 0.35f, 0.20f, 0.22f, 0.28f);
            DrawBlock3D(x, h, 0.35f, 0.20f, 0.22f, 0.28f);
        }
        for (int y = 0; y < h; ++y) {
            DrawBlock3D(-1, y, 0.35f, 0.20f, 0.22f, 0.28f);
            DrawBlock3D(w, y, 0.35f, 0.20f, 0.22f, 0.28f);
        }
    }
}

void SetActiveMap(int mapId) {
    if (mapId >= 1 && mapId <= 3) gActiveMap = mapId;
}

int GetActiveMap() {
    return gActiveMap;
}

bool IsMapObstacle(const GameWorld& world, int x, int y) {
    int w = world.gridWidth;
    int h = world.gridHeight;
    // الخروج عن حدود الخريطه
    if (x < 0 || x >= w || y < 0 || y >= h) return true;  

    if (gActiveMap == 1) {
        return (x == 0 || x == w - 1 || y == 0 || y == h - 1); // إطار خارجي مغلق
    }
    else if (gActiveMap == 2) {
        int leftWallStart = w / 5;
        int leftWallEnd = (w / 2) - 2;

        int rightWallStart = (w / 2) + 3;
        int rightWallEnd = w - (w / 5);

        int topY = (h * 2) / 3;
        int bottomY = h / 3;

        bool onTopWall = (y == topY && x >= leftWallStart && x <= leftWallEnd);
        bool onBottomWall = (y == bottomY && x >= rightWallStart && x <= rightWallEnd);
        return onTopWall || onBottomWall;
    }
    else if (gActiveMap == 3) {
        int blockW = 3, blockH = 3;
        int xLeft = w / 4 - 1;
        int xRight = (w * 3) / 4 - 1;
        int yBottom = h / 4 - 1;
        int yTop = (h * 3) / 4 - 1;

        int startsX[2] = { xLeft, xRight };
        int startsY[2] = { yBottom, yTop };

        for (int bx = 0; bx < 2; ++bx) {
            for (int by = 0; by < 2; ++by) {
                if (x >= startsX[bx] && x < startsX[bx] + blockW &&
                    y >= startsY[by] && y < startsY[by] + blockH) {
                    return true;
                }
            }
        }
    }
    return false;
}
// المكان متاح وفاضي ولا لا
bool IsOccupied(const GameWorld& world, int x, int y) {
    if (IsMapObstacle(world, x, y)) return true;

    if (world.p1.alive) {
        for (const auto& s : world.p1.body) {
            if (s.x == x && s.y == y) return true;
        }
    }
    if (world.p2.alive) {
        for (const auto& s : world.p2.body) {
            if (s.x == x && s.y == y) return true;
        }
    }
    for (const auto& a : world.apples) {
        if (a.x == x && a.y == y) return true;
    }
    if (world.star.active && world.star.pos.x == x && world.star.pos.y == y) return true;
    if (world.powerUp.active && world.powerUp.pos.x == x && world.powerUp.pos.y == y) return true;
    return false;
}

Vec2i FindFreeCell(const GameWorld& world) {
    for (int attempt = 0; attempt < 800; ++attempt) {
        int fx = std::rand() % world.gridWidth;
        int fy = std::rand() % world.gridHeight;
        if (!IsOccupied(world, fx, fy)) return { fx, fy }; // المكان فاضي
    }
    return { -1, -1 }; //مش فاضي
}

void EnsureTwoApples(GameWorld& world) {
    while (static_cast<int>(world.apples.size()) < 2) {
        Vec2i cell = FindFreeCell(world);   //بتجيب خلية فاضية  وتضيف تفاحة، 
        if (cell.x == -1) break;   //وبتوقف لو مفيش مكان متاح
        world.apples.push_back(cell);  //ضيف التفاحة الجديدة في المربع الفاضي
    }
}

void UpdateStar(GameWorld& world) {
    if (world.star.active) {
        world.star.ttlTicks--;
        if (world.star.ttlTicks <= 0) {
            world.star.active = false;   //اختفت
            world.star.pos = { -1, -1 };
        }
        return;
    }

    if ((std::rand() % 100) < 3) {
        Vec2i cell = FindFreeCell(world);
        if (cell.x != -1) {
            world.star.active = true;
            world.star.pos = cell;
            world.star.ttlTicks = 70;
        }
    }
}

void UpdatePowerUpSpawn(GameWorld& world) {
    if (world.powerUp.active) {
        world.powerUp.ttlTicks--;
        if (world.powerUp.ttlTicks <= 0) {
            world.powerUp.active = false;
            world.powerUp.type = PowerUpType::None;
            world.powerUp.pos = { -1, -1 };
        }
        return;
    }

    if ((std::rand() % 100) < 2) {
        Vec2i cell = FindFreeCell(world);
        if (cell.x != -1) {
            int pick = std::rand() % 3;
            PowerUpType chosen = PowerUpType::SpeedBoost;
            if (pick == 1) chosen = PowerUpType::Shield;
            else if (pick == 2) chosen = PowerUpType::ReverseOpponent;

            world.powerUp.active = true;
            world.powerUp.type = chosen;
            world.powerUp.pos = cell;
            world.powerUp.ttlTicks = 90;
        }
    }
}

void DrawMapObstacles3D(const GameWorld& world, int mapId) {
    int w = world.gridWidth;
    int h = world.gridHeight;

    if (mapId == 1) {
        for (int x = 0; x < w; ++x) {
            DrawBlock3D(x, 0, 1.0f, 0.35f, 0.42f, 0.50f);
            DrawBlock3D(x, h - 1, 1.0f, 0.35f, 0.42f, 0.50f);
        }
        for (int y = 1; y < h - 1; ++y) {
            DrawBlock3D(0, y, 1.0f, 0.35f, 0.42f, 0.50f);
            DrawBlock3D(w - 1, y, 1.0f, 0.35f, 0.42f, 0.50f);
        }
        return;
    }

    DrawRim3D(w, h);

    if (mapId == 2) {
        int leftWallStart = w / 5;
        int leftWallEnd = (w / 2) - 2;
        int rightWallStart = (w / 2) + 3;
        int rightWallEnd = w - (w / 5);

        int topY = (h * 2) / 3;
        int bottomY = h / 3;

        for (int x = leftWallStart; x <= leftWallEnd; ++x)
            DrawBlock3D(x, topY, 1.1f, 0.85f, 0.50f, 0.18f);
        for (int x = rightWallStart; x <= rightWallEnd; ++x)
            DrawBlock3D(x, bottomY, 1.1f, 0.85f, 0.50f, 0.18f);
    }
    else if (mapId == 3) {
        int blockW = 3, blockH = 3;
        int xLeft = w / 4 - 1;
        int xRight = (w * 3) / 4 - 1;
        int yBottom = h / 4 - 1;
        int yTop = (h * 3) / 4 - 1;

        int startsX[2] = { xLeft, xRight };
        int startsY[2] = { yBottom, yTop };

        for (int bx = 0; bx < 2; ++bx)
            for (int by = 0; by < 2; ++by)
                for (int dx = 0; dx < blockW; ++dx)
                    for (int dy = 0; dy < blockH; ++dy)
                        DrawBlock3D(startsX[bx] + dx, startsY[by] + dy, 1.4f, 0.70f, 0.30f, 0.80f);
    }
}