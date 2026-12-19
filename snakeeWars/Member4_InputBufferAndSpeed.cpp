#include "GameModules.h"
#include <algorithm>

namespace {
    const int MAX_INPUT_BUFFER = 2;
    const int BASE_SPEED = 120;
    const int MIN_SPEED = 60;
    const int SPEED_STEP = 10;
    const int SCORE_INTERVAL = 5;
}

bool IsOppositeDirection(Direction a, Direction b) {
    return
        (a == Direction::Up && b == Direction::Down) ||
        (a == Direction::Down && b == Direction::Up) ||
        (a == Direction::Left && b == Direction::Right) ||
        (a == Direction::Right && b == Direction::Left);
}

void QueueBufferedDirection(Snake& snake, Direction dir) {
    if (!snake.alive) return;

    Direction lastDirection = snake.dir;
    if (!snake.inputBuffer.empty()) lastDirection = snake.inputBuffer.back();

    if (IsOppositeDirection(dir, lastDirection)) return;
    if (static_cast<int>(snake.inputBuffer.size()) >= MAX_INPUT_BUFFER) return;

    snake.inputBuffer.push_back(dir);
}

void ApplyBufferedDirection(Snake& snake) {
    if (snake.inputBuffer.empty()) return;

    Direction candidate = snake.inputBuffer.front();
    snake.inputBuffer.erase(snake.inputBuffer.begin());

    if (!IsOppositeDirection(candidate, snake.dir)) {
        snake.nextDir = candidate;
    }
}

int GetGameSpeed(const GameWorld& world) {
    int totalScore = world.p1.score + world.p2.score;
    int speedLevel = totalScore / SCORE_INTERVAL;
    int currentSpeed = BASE_SPEED - (speedLevel * SPEED_STEP);

    if (HasSpeedBoostActive(world)) {
        currentSpeed -= 20;
    }
    return std::max(MIN_SPEED, currentSpeed);
}