#include "GameModules.h"

namespace {
    const int SPEED_BOOST_TICKS = 45;
    const int SHIELD_TICKS = 80;
    const int REVERSE_TICKS = 45;

    Direction InvertDirection(Direction d) {
        switch (d) {
        case Direction::Up:    return Direction::Down;
        case Direction::Down:  return Direction::Up;
        case Direction::Left:  return Direction::Right;
        case Direction::Right: return Direction::Left;
        }
        return d;
    }
}

void DecrementPowerUpTimers(Snake& s) {
    if (s.speedBoostTicks > 0) s.speedBoostTicks--;
    if (s.shieldTicks > 0) s.shieldTicks--;
    if (s.reverseControlsTicks > 0) s.reverseControlsTicks--;
}

void ApplyPowerUpEffect(Snake& taker, Snake& opponent, PowerUpType type) {
    taker.stats.powerUpsUsed += 1;

    switch (type) {
    case PowerUpType::SpeedBoost:
        taker.speedBoostTicks = SPEED_BOOST_TICKS;
        break;
    case PowerUpType::Shield:
        taker.shieldTicks = SHIELD_TICKS;
        break;
    case PowerUpType::ReverseOpponent:
        opponent.reverseControlsTicks = REVERSE_TICKS;
        break;
    case PowerUpType::None:
        break;
    }
}

bool HasSpeedBoostActive(const GameWorld& world) {
    return world.p1.speedBoostTicks > 0 || world.p2.speedBoostTicks > 0;
}

bool TryConsumeShieldOnCollision(Snake& s, bool& dies, Vec2i& newHead) {
    if (dies && s.shieldTicks > 0) {
        s.shieldTicks = 0;
        dies = false;
        if (!s.body.empty()) newHead = s.body.front();
        return true;
    }
    return false;
}

Direction ApplyReverseIfActive(const Snake& s, Direction dir) {
    return (s.reverseControlsTicks > 0) ? InvertDirection(dir) : dir;
}