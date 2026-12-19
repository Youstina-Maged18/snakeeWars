#pragma once
#include <vector>

enum class Direction {
    Up,
    Down,
    Left,
    Right
};

enum class GameState {
    Menu,
    Playing,
    RoundSummary,
    MatchOver
};

enum class GameMode {
    VsAI,
    TwoPlayers
};

enum class PowerUpType {
    None,
    SpeedBoost,
    Shield,
    ReverseOpponent
};

struct Vec2i {
    int x = 0;
    int y = 0;

    bool operator==(const Vec2i& other) const {
        return x == other.x && y == other.y;
    }
};

struct RoundStats {
    int applesEaten = 0;
    int starsEaten = 0;
    int powerUpsUsed = 0;
    int maxLength = 3;
};

struct Snake {
    std::vector<Vec2i> body;
    Direction dir = Direction::Right;
    Direction nextDir = Direction::Right;
    bool alive = true;
    int growPending = 0;
    bool isAI = false;
    int score = 0;
    int roundsWon = 0;
    int respawnCooldown = 0;

    // Timed power-up states (in game ticks)
    int speedBoostTicks = 0;
    int shieldTicks = 0;
    int reverseControlsTicks = 0;

    RoundStats stats;

    std::vector<Direction> inputBuffer;
};

struct StarItem {
    bool active = false;
    Vec2i pos{ -1, -1 };
    int ttlTicks = 0;
};

struct PowerUpItem {
    bool active = false;
    PowerUpType type = PowerUpType::None;
    Vec2i pos{ -1, -1 };
    int ttlTicks = 0;
};

struct GameWorld {
    int gridWidth = 30;
    int gridHeight = 30;
    int targetRoundsToWin = 5;
    int currentRound = 1;
    int lastWinner = 0; // 0 = Draw, 1 = Player 1, 2 = Player 2 / AI
    int matchWinner = 0; // 1 = Player 1, 2 = Player 2 / AI

    Snake p1;
    Snake p2;
    std::vector<Vec2i> apples;
    StarItem star;
    PowerUpItem powerUp;

    GameState state = GameState::Menu;
    GameMode mode = GameMode::VsAI;

    bool isPaused = false;
    int bestScore = 0;
};