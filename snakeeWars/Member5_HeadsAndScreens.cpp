// NOTE: The 3D graphics layer (camera, lighting, floor, items, and rendering pipeline)
// in this file was built collaboratively by the whole team.

#include "GameModules.h"
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <GL/glut.h>
#include <GL/glu.h>

namespace {
    const float PI = 3.14159265f;

    GameWorld gWorld;
    int gWinW = 900;
    int gWinH = 700;

    int gSelectedMap = 1;
    int gMenuStep = 0;
    GameMode gPendingMode = GameMode::VsAI;

    int gCamMode = 0;
    bool gChaseInit = false;

    const char* GetMapName(int mapId) {
        switch (mapId) {
        case 1: return "Map 1: Classic Arena";
        case 2: return "Map 2: Twin Walls";
        case 3: return "Map 3: Four Pillars";
        default: return "Map 1: Classic Arena";
        }
    }

    float TimeSec() {
        return glutGet(GLUT_ELAPSED_TIME) * 0.001f;
    }

    void DirToWorld(Direction d, float& dx, float& dz) {
        dx = 0.0f; dz = 0.0f;
        switch (d) {
        case Direction::Up:    dz = -1.0f; break;
        case Direction::Down:  dz = 1.0f;  break;
        case Direction::Left:  dx = -1.0f; break;
        case Direction::Right: dx = 1.0f;  break;
        }
    }

    // [Team 3D Layer] Floor & items
    void DrawFloor3D() {
        glNormal3f(0.0f, 1.0f, 0.0f);
        glBegin(GL_QUADS);
        for (int x = 0; x < gWorld.gridWidth; ++x) {
            for (int y = 0; y < gWorld.gridHeight; ++y) {
                float c = ((x + y) & 1) ? 0.12f : 0.16f;
                glColor3f(c, c, c + 0.04f);
                glVertex3f(static_cast<float>(x), 0.0f, -static_cast<float>(y));
                glVertex3f(static_cast<float>(x), 0.0f, -static_cast<float>(y + 1));
                glVertex3f(static_cast<float>(x + 1), 0.0f, -static_cast<float>(y + 1));
                glVertex3f(static_cast<float>(x + 1), 0.0f, -static_cast<float>(y));
            }
        }
        glEnd();
    }

    void DrawApple3D(int gx, int gy, float t) {
        float pulse = 1.0f + 0.06f * std::sin(t * 4.0f + gx);
        glPushMatrix();
        glTranslatef(gx + 0.5f, 0.42f, -(gy + 0.5f));
        glScalef(pulse, pulse, pulse);

        glColor3f(0.95f, 0.15f, 0.15f);
        glutSolidSphere(0.38, 20, 20);

        glColor3f(0.35f, 0.22f, 0.10f);
        glPushMatrix();
        glTranslatef(0.0f, 0.42f, 0.0f);
        glScalef(0.07f, 0.20f, 0.07f);
        glutSolidCube(1.0);
        glPopMatrix();

        glPopMatrix();
    }

    void DrawStar3D(int gx, int gy, float t) {
        const float outer = 0.50f, inner = 0.22f, th = 0.12f;
        float px[10], py[10];
        for (int i = 0; i < 10; ++i) {
            float a = i * PI / 5.0f + PI / 2.0f;
            float r = (i % 2 == 0) ? outer : inner;
            px[i] = std::cos(a) * r;
            py[i] = std::sin(a) * r;
        }

        glPushMatrix();
        glTranslatef(gx + 0.5f, 0.65f + 0.10f * std::sin(t * 3.0f), -(gy + 0.5f));
        glRotatef(t * 90.0f, 0.0f, 1.0f, 0.0f);
        glColor3f(1.0f, 0.88f, 0.1f);

        glNormal3f(0.0f, 0.0f, 1.0f);
        glBegin(GL_TRIANGLE_FAN);
        glVertex3f(0.0f, 0.0f, th);
        for (int i = 0; i <= 10; ++i) glVertex3f(px[i % 10], py[i % 10], th);
        glEnd();

        glNormal3f(0.0f, 0.0f, -1.0f);
        glBegin(GL_TRIANGLE_FAN);
        glVertex3f(0.0f, 0.0f, -th);
        for (int i = 10; i >= 0; --i) glVertex3f(px[i % 10], py[i % 10], -th);
        glEnd();

        glBegin(GL_QUADS);
        for (int i = 0; i < 10; ++i) {
            int j = (i + 1) % 10;
            float ex = px[j] - px[i], ey = py[j] - py[i];
            float len = std::sqrt(ex * ex + ey * ey);
            glNormal3f(ey / len, -ex / len, 0.0f);
            glVertex3f(px[i], py[i], th);
            glVertex3f(px[j], py[j], th);
            glVertex3f(px[j], py[j], -th);
            glVertex3f(px[i], py[i], -th);
        }
        glEnd();
        glPopMatrix();
    }

    void DrawPowerUp3D(const PowerUpItem& item, float t) {
        if (!item.active) return;

        float r = 1.0f, g = 1.0f, b = 1.0f;
        if (item.type == PowerUpType::SpeedBoost) { r = 0.15f; g = 0.95f; b = 0.95f; }
        else if (item.type == PowerUpType::Shield) { r = 0.95f; g = 0.85f; b = 0.20f; }
        else if (item.type == PowerUpType::ReverseOpponent) { r = 0.95f; g = 0.25f; b = 0.75f; }

        glPushMatrix();
        glTranslatef(item.pos.x + 0.5f, 0.58f + 0.12f * std::sin(t * 5.0f), -(item.pos.y + 0.5f));
        glRotatef(t * 120.0f, 0.0f, 1.0f, 0.0f);
        glColor3f(r, g, b);
        glutSolidOctahedron();
        glPopMatrix();
    }

    // Member 5: Snake body + directional eyes + shield aura + sad face on death
    void DrawSnake3D(const Snake& s,
        float headR, float headG, float headB,
        float bodyR, float bodyG, float bodyB)
    {
        if (s.body.empty()) return;

        float k = s.alive ? 1.0f : 0.40f;
        size_t n = s.body.size();

        for (size_t i = 1; i < n; ++i) {
            float shade = 1.0f - 0.35f * static_cast<float>(i) / static_cast<float>(n);
            glColor3f(bodyR * shade * k, bodyG * shade * k, bodyB * shade * k);
            glPushMatrix();
            glTranslatef(s.body[i].x + 0.5f, 0.35f, -(s.body[i].y + 0.5f));
            glScalef(0.88f, 0.70f, 0.88f);
            glutSolidCube(1.0);
            glPopMatrix();
        }

        float hx = s.body[0].x + 0.5f;
        float hz = -(s.body[0].y + 0.5f);
        float dx, dz;
        DirToWorld(s.dir, dx, dz);
        float sx = -dz, sz = dx;

        glPushMatrix();
        glTranslatef(hx, 0.42f, hz);

        glColor3f(headR * k, headG * k, headB * k);
        glutSolidSphere(0.52, 24, 24);

        if (s.alive && s.shieldTicks > 0) {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glColor4f(0.95f, 0.85f, 0.20f, 0.35f);
            glutWireSphere(0.72, 14, 14);
            glDisable(GL_BLEND);
        }

        for (int side = -1; side <= 1; side += 2) {
            float ex = dx * 0.28f + sx * 0.26f * side;
            float ez = dz * 0.28f + sz * 0.26f * side;

            glPushMatrix();
            glTranslatef(ex, 0.22f, ez);
            glColor3f(1.0f, 1.0f, 1.0f);
            glutSolidSphere(0.17, 14, 14);
            glTranslatef(dx * 0.11f, 0.0f, dz * 0.11f);
            glColor3f(0.0f, 0.0f, 0.0f);
            glutSolidSphere(0.085, 10, 10);
            glPopMatrix();

            if (!s.alive) {
                glPushMatrix();
                glTranslatef(ex, 0.40f, ez);
                glRotatef(side * 25.0f, 0.0f, 1.0f, 0.0f);
                glScalef(0.20f, 0.05f, 0.05f);
                glColor3f(0.15f, 0.15f, 0.15f);
                glutSolidCube(1.0);
                glPopMatrix();
            }
        }

        if (!s.alive) {
            glPushMatrix();
            glTranslatef(dx * 0.42f, -0.04f, dz * 0.42f);
            glScalef(0.26f, 0.07f, 0.26f);
            glColor3f(0.10f, 0.10f, 0.10f);
            glutSolidCube(1.0);
            glPopMatrix();
        }

        glPopMatrix();
    }

    // [Team 3D Layer] Camera & light
    void SetupCamera3D() {
        float aspect = static_cast<float>(gWinW) / static_cast<float>(gWinH);
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        gluPerspective(50.0, aspect, 0.1, 300.0);

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        float cx = gWorld.gridWidth * 0.5f;
        float cz = -gWorld.gridHeight * 0.5f;
        float t = TimeSec();

        if (gWorld.state == GameState::Menu) {
            float a = t * 0.25f;
            gluLookAt(cx + std::sin(a) * 36.0f, 28.0f, cz + std::cos(a) * 36.0f,
                cx, 0.0, cz, 0.0, 1.0, 0.0);
        }
        else if (gCamMode == 1) {
            gluLookAt(cx, 46.0, cz, cx, 0.0, cz, 0.0, 0.0, -1.0);
        }
        else if (gCamMode == 2 && !gWorld.p1.body.empty()) {
            static float ex = 0, ey = 0, ez = 0, tx = 0, ty = 0, tz = 0;
            float hx = gWorld.p1.body.front().x + 0.5f;
            float hz = -(gWorld.p1.body.front().y + 0.5f);
            float fx, fz;
            DirToWorld(gWorld.p1.dir, fx, fz);

            float dEx = hx - fx * 7.0f, dEy = 6.5f, dEz = hz - fz * 7.0f;
            float dTx = hx + fx * 5.0f, dTy = 0.5f, dTz = hz + fz * 5.0f;

            if (!gChaseInit) {
                ex = dEx; ey = dEy; ez = dEz; tx = dTx; ty = dTy; tz = dTz;
                gChaseInit = true;
            }
            const float k = 0.12f;
            ex += (dEx - ex) * k; ey += (dEy - ey) * k; ez += (dEz - ez) * k;
            tx += (dTx - tx) * k; ty += (dTy - ty) * k; tz += (dTz - tz) * k;
            gluLookAt(ex, ey, ez, tx, ty, tz, 0.0, 1.0, 0.0);
        }
        else {
            gluLookAt(cx, 34.0, cz + 24.0, cx, 0.0, cz + 2.0, 0.0, 1.0, 0.0);
        }

        GLfloat lightPos[] = { 0.3f, 1.0f, 0.5f, 0.0f };
        glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
    }

    void BeginOverlay() {
        glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity();
        gluOrtho2D(0.0, gWinW, 0.0, gWinH);
        glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
        glDisable(GL_LIGHTING); glDisable(GL_DEPTH_TEST);
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }

    void EndOverlay() {
        glDisable(GL_BLEND); glEnable(GL_DEPTH_TEST); glEnable(GL_LIGHTING);
        glMatrixMode(GL_PROJECTION); glPopMatrix();
        glMatrixMode(GL_MODELVIEW); glPopMatrix();
    }

    void DrawPanel(float x0, float y0, float x1, float y1, float alpha) {
        glColor4f(0.0f, 0.0f, 0.0f, alpha);
        glBegin(GL_QUADS);
        glVertex2f(x0, y0); glVertex2f(x1, y0); glVertex2f(x1, y1); glVertex2f(x0, y1);
        glEnd();
    }

    void DrawText(float x, float y, const char* text) {
        glRasterPos2f(x, y);
        for (const char* c = text; *c != '\0'; ++c)
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
    }

    void DrawCentered(float y, const char* text) {
        int w = glutBitmapLength(GLUT_BITMAP_HELVETICA_18, reinterpret_cast<const unsigned char*>(text));
        DrawText((gWinW - w) * 0.5f, y, text);
    }

    void BuildActiveBuffsText(const Snake& s, char* out, size_t outSize) {
        out[0] = '\0';
        bool any = false;
        if (s.speedBoostTicks > 0) { std::snprintf(out + std::strlen(out), outSize - std::strlen(out), "SPD"); any = true; }
        if (s.shieldTicks > 0) { std::snprintf(out + std::strlen(out), outSize - std::strlen(out), "%sSHD", any ? "+" : ""); any = true; }
        if (s.reverseControlsTicks > 0) { std::snprintf(out + std::strlen(out), outSize - std::strlen(out), "%sREV", any ? "+" : ""); any = true; }
        if (!any) std::snprintf(out, outSize, "None");
    }

    void DrawStartMenu() {
        float W = static_cast<float>(gWinW), H = static_cast<float>(gWinH);
        DrawPanel(W * 0.2f, H * 0.12f, W * 0.8f, H * 0.84f, 0.65f);
        glColor3f(0.2f, 0.95f, 0.45f); DrawCentered(H * 0.76f, "SNAKE WARS 3D");
        glColor3f(0.85f, 0.85f, 0.85f); DrawCentered(H * 0.69f, "First to 5 Rounds Wins");

        if (gMenuStep == 0) {
            glColor3f(1.0f, 0.85f, 0.2f); DrawCentered(H * 0.55f, "Step 1: Choose Who to Play With");
            glColor3f(1.0f, 1.0f, 1.0f);
            DrawCentered(H * 0.44f, "Press [1] : Play vs AI");
            DrawCentered(H * 0.36f, "Press [2] : 2 Players (Arrows vs WASD)");
        }
        else {
            char modeLine[120];
            std::snprintf(modeLine, sizeof(modeLine), "Mode: %s", (gPendingMode == GameMode::VsAI ? "Play vs AI" : "2 Players"));
            glColor3f(0.4f, 0.85f, 1.0f); DrawCentered(H * 0.58f, modeLine);
            glColor3f(1.0f, 0.85f, 0.2f); DrawCentered(H * 0.50f, "Step 2: Choose Map & Start");
            glColor3f(1.0f, 1.0f, 1.0f);
            DrawCentered(H * 0.41f, "Press [1] : Map 1 (Classic Arena)");
            DrawCentered(H * 0.34f, "Press [2] : Map 2 (Twin Walls)");
            DrawCentered(H * 0.27f, "Press [3] : Map 3 (Four Pillars)");
            glColor3f(0.3f, 0.95f, 0.5f); DrawCentered(H * 0.18f, "[B] Back to Mode Selection");
        }
    }

    void DrawRoundSummary() {
        float W = static_cast<float>(gWinW), H = static_cast<float>(gWinH);
        DrawPanel(W * 0.06f, H * 0.26f, W * 0.94f, H * 0.74f, 0.65f);

        char line1[120];
        if (gWorld.lastWinner == 0) std::snprintf(line1, sizeof(line1), "Round %d Result: Draw!", gWorld.currentRound);
        else if (gWorld.lastWinner == 1) std::snprintf(line1, sizeof(line1), "Round %d Winner: Player 1", gWorld.currentRound);
        else std::snprintf(line1, sizeof(line1), "Round %d Winner: %s", gWorld.currentRound, (gWorld.mode == GameMode::VsAI ? "AI" : "Player 2"));

        char p1Line[180], p2Line[180];
        std::snprintf(p1Line, sizeof(p1Line), "P1 -> R:%d | Score:%d | Len:%d | Apples:%d | Stars:%d | PUs:%d",
            gWorld.p1.roundsWon, gWorld.p1.score, gWorld.p1.stats.maxLength,
            gWorld.p1.stats.applesEaten, gWorld.p1.stats.starsEaten, gWorld.p1.stats.powerUpsUsed);
        std::snprintf(p2Line, sizeof(p2Line), "%s -> R:%d | Score:%d | Len:%d | Apples:%d | Stars:%d | PUs:%d",
            (gWorld.mode == GameMode::VsAI ? "AI" : "P2"),
            gWorld.p2.roundsWon, gWorld.p2.score, gWorld.p2.stats.maxLength,
            gWorld.p2.stats.applesEaten, gWorld.p2.stats.starsEaten, gWorld.p2.stats.powerUpsUsed);

        glColor3f(1.0f, 0.85f, 0.2f); DrawCentered(H * 0.64f, line1);
        glColor3f(1.0f, 1.0f, 1.0f);
        DrawCentered(H * 0.54f, p1Line);
        DrawCentered(H * 0.47f, p2Line);
        glColor3f(0.3f, 0.95f, 0.5f); DrawCentered(H * 0.34f, "[N] / [Enter] Next Round   |   [R] Restart   |   [M] Menu");
    }

    void DrawMatchOver() {
        float W = static_cast<float>(gWinW), H = static_cast<float>(gWinH);
        DrawPanel(W * 0.12f, H * 0.34f, W * 0.88f, H * 0.68f, 0.65f);

        char winText[120];
        if (gWorld.matchWinner == 1) std::snprintf(winText, sizeof(winText), "MATCH WINNER: Player 1 (%d - %d)", gWorld.p1.roundsWon, gWorld.p2.roundsWon);
        else std::snprintf(winText, sizeof(winText), "MATCH WINNER: %s (%d - %d)", (gWorld.mode == GameMode::VsAI ? "AI" : "Player 2"), gWorld.p2.roundsWon, gWorld.p1.roundsWon);

        glColor3f(1.0f, 0.85f, 0.2f); DrawCentered(H * 0.56f, winText);
        glColor3f(1.0f, 1.0f, 1.0f); DrawCentered(H * 0.44f, "[R] Play Match Again   |   [M] Main Menu");
    }

    void DrawPauseScreen() {
        float W = static_cast<float>(gWinW), H = static_cast<float>(gWinH);
        DrawPanel(0.0f, 0.0f, W, H, 0.6f);
        glColor3f(1.0f, 0.85f, 0.2f); DrawCentered(H * 0.55f, "GAME PAUSED");
        glColor3f(1.0f, 1.0f, 1.0f); DrawCentered(H * 0.45f, "Press [P] to Resume");
    }

    void DrawHUD() {
        float H = static_cast<float>(gWinH);
        const char* camNames[] = { "Angled", "Top-down", "Chase P1" };
        char p1Buff[64], p2Buff[64];
        BuildActiveBuffsText(gWorld.p1, p1Buff, sizeof(p1Buff));
        BuildActiveBuffsText(gWorld.p2, p2Buff, sizeof(p2Buff));

        char line1[240], line2[240];
        std::snprintf(line1, sizeof(line1), "Round %d/%d | %s | Best: %d | Camera: %s",
            gWorld.currentRound, gWorld.targetRoundsToWin, GetMapName(gSelectedMap), gWorld.bestScore, camNames[gCamMode]);
        std::snprintf(line2, sizeof(line2), "P1: %d (R:%d) [%s]   |   %s: %d (R:%d) [%s]",
            gWorld.p1.score, gWorld.p1.roundsWon, p1Buff,
            (gWorld.mode == GameMode::VsAI ? "AI" : "P2"), gWorld.p2.score, gWorld.p2.roundsWon, p2Buff);

        DrawPanel(0.0f, H - 56.0f, static_cast<float>(gWinW), H, 0.45f);
        glColor3f(1.0f, 1.0f, 0.3f); DrawText(10.0f, H - 22.0f, line1);
        glColor3f(1.0f, 1.0f, 1.0f); DrawText(10.0f, H - 46.0f, line2);
        glColor3f(0.7f, 0.7f, 0.7f); DrawText(10.0f, 10.0f, "[C] Camera   [P] Pause   [R] Restart   [M] Menu");
    }

    void DisplayCallback() {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        SetupCamera3D();

        float t = TimeSec();
        DrawFloor3D();
        DrawMapObstacles3D(gWorld, gSelectedMap);

        for (const auto& apple : gWorld.apples) DrawApple3D(apple.x, apple.y, t);
        if (gWorld.star.active) DrawStar3D(gWorld.star.pos.x, gWorld.star.pos.y, t);
        DrawPowerUp3D(gWorld.powerUp, t);

        DrawSnake3D(gWorld.p1, 0.2f, 0.95f, 0.35f, 0.1f, 0.65f, 0.2f);
        DrawSnake3D(gWorld.p2, 0.25f, 0.7f, 1.0f, 0.1f, 0.4f, 0.8f);

        BeginOverlay();
        switch (gWorld.state) {
        case GameState::Menu:         DrawStartMenu(); break;
        case GameState::RoundSummary: DrawHUD(); DrawRoundSummary(); break;
        case GameState::MatchOver:    DrawHUD(); DrawMatchOver(); break;
        case GameState::Playing:      DrawHUD(); if (gWorld.isPaused) DrawPauseScreen(); break;
        }
        EndOverlay();
        glutSwapBuffers();
    }

    void TimerCallback(int value) {
        (void)value;
        if (!gWorld.isPaused) UpdateGame(gWorld);
        glutPostRedisplay();
        glutTimerFunc(GetGameSpeed(gWorld), TimerCallback, 0);
    }

    void AnimCallback(int value) {
        (void)value;
        glutPostRedisplay();
        glutTimerFunc(16, AnimCallback, 0);
    }

    void KeyboardCallback(unsigned char key, int x, int y) {
        (void)x; (void)y;
        if (gWorld.state == GameState::Menu) {
            if (gMenuStep == 0) {
                if (key == '1') { gPendingMode = GameMode::VsAI; gMenuStep = 1; }
                else if (key == '2') { gPendingMode = GameMode::TwoPlayers; gMenuStep = 1; }
                else if (key == 27) std::exit(0);
            }
            else {
                if (key == '1' || key == '2' || key == '3') {
                    gSelectedMap = key - '0';
                    SetActiveMap(gSelectedMap);
                    StartMatch(gWorld, gPendingMode);
                    gChaseInit = false;
                }
                else if (key == 'b' || key == 'B' || key == 8 || key == 27) gMenuStep = 0;
            }
            return;
        }

        if (key == 'c' || key == 'C') { gCamMode = (gCamMode + 1) % 3; gChaseInit = false; return; }

        if (gWorld.state == GameState::RoundSummary) {
            if (key == 'n' || key == 'N' || key == 13 || key == ' ') StartNextRound(gWorld);
            else if (key == 'r' || key == 'R') { SetActiveMap(gSelectedMap); RestartMatch(gWorld); }
            else if (key == 'm' || key == 'M') { gMenuStep = 0; ReturnToMenu(gWorld); }
            return;
        }

        if (gWorld.state == GameState::MatchOver) {
            if (key == 'r' || key == 'R') { SetActiveMap(gSelectedMap); RestartMatch(gWorld); }
            else if (key == 'm' || key == 'M') { gMenuStep = 0; ReturnToMenu(gWorld); }
            return;
        }

        if (key == 'p' || key == 'P') { gWorld.isPaused = !gWorld.isPaused; return; }
        if (gWorld.isPaused) return;

        switch (key) {
        case 'w': case 'W': QueueDirectionP2(gWorld, Direction::Up); break;
        case 's': case 'S': QueueDirectionP2(gWorld, Direction::Down); break;
        case 'a': case 'A': QueueDirectionP2(gWorld, Direction::Left); break;
        case 'd': case 'D': QueueDirectionP2(gWorld, Direction::Right); break;
        case 'r': case 'R': SetActiveMap(gSelectedMap); RestartMatch(gWorld); break;
        case 'm': case 'M': gMenuStep = 0; ReturnToMenu(gWorld); break;
        case 27: std::exit(0); break;
        default: break;
        }
    }

    void SpecialKeyCallback(int key, int x, int y) {
        (void)x; (void)y;
        if (gWorld.state != GameState::Playing || gWorld.isPaused) return;
        switch (key) {
        case GLUT_KEY_UP:    QueueDirectionP1(gWorld, Direction::Up); break;
        case GLUT_KEY_DOWN:  QueueDirectionP1(gWorld, Direction::Down); break;
        case GLUT_KEY_LEFT:  QueueDirectionP1(gWorld, Direction::Left); break;
        case GLUT_KEY_RIGHT: QueueDirectionP1(gWorld, Direction::Right); break;
        default: break;
        }
    }

    void ReshapeCallback(int w, int h) {
        if (h == 0) h = 1;
        gWinW = w; gWinH = h;
        glViewport(0, 0, w, h);
    }

    void InitOpenGL() {
        glClearColor(0.05f, 0.06f, 0.09f, 1.0f);
        glEnable(GL_DEPTH_TEST); glEnable(GL_NORMALIZE); glShadeModel(GL_SMOOTH);
        glEnable(GL_LIGHTING); glEnable(GL_LIGHT0);
        GLfloat ambient[] = { 0.38f, 0.38f, 0.42f, 1.0f };
        GLfloat diffuse[] = { 0.85f, 0.85f, 0.80f, 1.0f };
        GLfloat specular[] = { 0.25f, 0.25f, 0.25f, 1.0f };
        glLightfv(GL_LIGHT0, GL_AMBIENT, ambient);
        glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse);
        glLightfv(GL_LIGHT0, GL_SPECULAR, specular);
        glEnable(GL_COLOR_MATERIAL);
        glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    }
}

void RunSnakeWars3D(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);

    InitGame(gWorld);
    SetActiveMap(gSelectedMap);

    glutInitWindowSize(gWinW, gWinH);
    glutCreateWindow("Snake Wars 3D - 30x30");
    InitOpenGL();

    glutDisplayFunc(DisplayCallback);
    glutReshapeFunc(ReshapeCallback);
    glutKeyboardFunc(KeyboardCallback);
    glutSpecialFunc(SpecialKeyCallback);
    glutTimerFunc(GetGameSpeed(gWorld), TimerCallback, 0);
    glutTimerFunc(16, AnimCallback, 0);

    glutMainLoop();
}