#include "GameModules.h"
#include <cstdlib>
#include <ctime>
#include <cmath>

namespace {
    struct MovePlan {
        bool active = false;
        Vec2i newHead{ -1, -1 };
    };

    Vec2i StepVec(Direction d) {
        switch (d) {
        case Direction::Up:    return { 0, 1 };
        case Direction::Down:  return { 0, -1 };
        case Direction::Left:  return { -1, 0 };
        case Direction::Right: return { 1, 0 };
        }
        return { 0, 0 };
    }

    bool HitsAnySnake(const GameWorld& world, Vec2i cell) {
        if (world.p1.alive) {
            for (const auto& seg : world.p1.body) {
                if (seg == cell) return true;
            }
        }
        if (world.p2.alive) {
            for (const auto& seg : world.p2.body) {
                if (seg == cell) return true;
            }
        }
        return false;
    }

    Vec2i NearestFoodTarget(const GameWorld& world, Vec2i head) {
        Vec2i bestTarget = world.star.active ? world.star.pos : Vec2i{ 15, 15 };
        int bestDist = 1000000;

        for (const auto& a : world.apples) {
            int d = std::abs(a.x - head.x) + std::abs(a.y - head.y);
            if (d < bestDist) {
                bestDist = d;
                bestTarget = a;
            }
        }

        if (world.star.active) {
            int sd = std::abs(world.star.pos.x - head.x) + std::abs(world.star.pos.y - head.y);
            if (sd < bestDist + 2) {
                bestTarget = world.star.pos;
            }
        }

        if (world.powerUp.active) {
            int pd = std::abs(world.powerUp.pos.x - head.x) + std::abs(world.powerUp.pos.y - head.y);
            if (pd < bestDist) {
                bestTarget = world.powerUp.pos;
            }
        }
        return bestTarget;
    }

    void ComputeAIDirection(const GameWorld& world, Snake& ai) {
        if (!ai.alive || ai.body.empty()) return;

        Direction candidates[4] = {
            Direction::Up, Direction::Down, Direction::Left, Direction::Right
        };

        Vec2i head = ai.body.front();
        Vec2i target = NearestFoodTarget(world, head);

        int bestScore = -1000000;
        Direction bestDir = ai.dir;
        bool foundSafe = false;

        for (Direction d : candidates) {
            if (IsOppositeDirection(d, ai.dir)) continue;

            Vec2i st = StepVec(d);
            Vec2i nextPos{ head.x + st.x, head.y + st.y };

            if (IsMapObstacle(world, nextPos.x, nextPos.y)) continue;
            if (HitsAnySnake(world, nextPos)) continue;

            foundSafe = true;
            int dist = std::abs(nextPos.x - target.x) + std::abs(nextPos.y - target.y);
            int score = -dist * 10 + (d == ai.dir ? 2 : 0);

            if (score > bestScore) {
                bestScore = score;
                bestDir = d;
            }
        }

        if (foundSafe) {
            ai.nextDir = bestDir;
        }
    }

    MovePlan PlanMove(Snake& s) {
        MovePlan plan;
        if (!s.alive || s.body.empty()) return plan;

        ApplyBufferedDirection(s);
        if (!IsOppositeDirection(s.nextDir, s.dir)) {
            s.dir = s.nextDir;
        }

        Vec2i st = StepVec(s.dir);
        plan.active = true;
        plan.newHead = { s.body.front().x + st.x, s.body.front().y + st.y };
        return plan;
    }

    bool WillDie(const GameWorld& world, const Snake& s, Vec2i newHead, const Snake& other) {
        if (IsMapObstacle(world, newHead.x, newHead.y)) return true;

        for (size_t i = 0; i < s.body.size(); ++i) {
            if (s.body[i] == newHead) {
                if (i == s.body.size() - 1 && s.growPending == 0) continue;
                return true;
            }
        }

        if (other.alive) {
            for (size_t i = 0; i < other.body.size(); ++i) {
                if (other.body[i] == newHead) {
                    if (i == other.body.size() - 1 && other.growPending == 0) continue;
                    return true;
                }
            }
        }
        return false;
    }

    void ApplyMove(GameWorld& world, Snake& s, Snake& other, Vec2i newHead) {
        s.body.insert(s.body.begin(), newHead);

        for (size_t i = 0; i < world.apples.size(); ++i) {
            if (world.apples[i] == newHead) {
                s.score += 1;
                if (s.score > world.bestScore) world.bestScore = s.score;
                s.growPending += 1;
                s.stats.applesEaten += 1;
                world.apples.erase(world.apples.begin() + static_cast<long>(i));
                EnsureTwoApples(world);
                break;
            }
        }

        if (world.star.active && newHead == world.star.pos) {
            s.score += 3;
            if (s.score > world.bestScore) world.bestScore = s.score;
            s.growPending += 3;
            s.stats.starsEaten += 1;
            world.star.active = false;
            world.star.pos = { -1, -1 };
        }

        if (world.powerUp.active && newHead == world.powerUp.pos) {
            ApplyPowerUpEffect(s, other, world.powerUp.type);
            world.powerUp.active = false;
            world.powerUp.type = PowerUpType::None;
            world.powerUp.pos = { -1, -1 };
        }

        if (s.growPending > 0) s.growPending--;
        else s.body.pop_back();

        int currentLen = static_cast<int>(s.body.size());
        if (currentLen > s.stats.maxLength) s.stats.maxLength = currentLen;
    }

    void ResetRoundEntities(GameWorld& world) {
        world.p1.body = { { 22, 15 },{ 23, 15 },{ 24, 15 } };
        world.p1.dir = Direction::Left;
        world.p1.nextDir = Direction::Left;
        world.p1.alive = true;
        world.p1.growPending = 0;
        world.p1.isAI = false;
        world.p1.respawnCooldown = 0;
        world.p1.speedBoostTicks = 0;
        world.p1.shieldTicks = 0;
        world.p1.reverseControlsTicks = 0;
        world.p1.stats = { 0, 0, 0, 3 };
        world.p1.inputBuffer.clear();

        world.p2.body = { { 7, 15 },{ 6, 15 },{ 5, 15 } };
        world.p2.dir = Direction::Right;
        world.p2.nextDir = Direction::Right;
        world.p2.alive = true;
        world.p2.growPending = 0;
        world.p2.isAI = (world.mode == GameMode::VsAI);
        world.p2.respawnCooldown = 0;
        world.p2.speedBoostTicks = 0;
        world.p2.shieldTicks = 0;
        world.p2.reverseControlsTicks = 0;
        world.p2.stats = { 0, 0, 0, 3 };
        world.p2.inputBuffer.clear();

        world.star.active = false;
        world.star.pos = { -1, -1 };
        world.star.ttlTicks = 0;

        world.powerUp.active = false;
        world.powerUp.type = PowerUpType::None;
        world.powerUp.pos = { -1, -1 };
        world.powerUp.ttlTicks = 0;

        world.apples.clear();
        EnsureTwoApples(world);
    }

    void ConcludeRound(GameWorld& world, int winner) {
        world.lastWinner = winner;
        if (winner == 1) world.p1.roundsWon += 1;
        else if (winner == 2) world.p2.roundsWon += 1;

        if (world.p1.roundsWon >= world.targetRoundsToWin) {
            world.matchWinner = 1;
            world.state = GameState::MatchOver;
        }
        else if (world.p2.roundsWon >= world.targetRoundsToWin) {
            world.matchWinner = 2;
            world.state = GameState::MatchOver;
        }
        else {
            world.state = GameState::RoundSummary;
        }
    }
}

void InitGame(GameWorld& world) {
    static bool seeded = false;
    if (!seeded) {
        std::srand(static_cast<unsigned int>(std::time(nullptr)));
        seeded = true;
    }
    world.gridWidth = 30;
    world.gridHeight = 30;
    world.targetRoundsToWin = 5;
    world.state = GameState::Menu;
}

void StartMatch(GameWorld& world, GameMode mode) {
    world.mode = mode;
    RestartMatch(world);
}

void StartNextRound(GameWorld& world) {
    if (world.state != GameState::RoundSummary) return;
    world.currentRound += 1;
    world.lastWinner = 0;
    ResetRoundEntities(world);
    world.isPaused = false;
    world.state = GameState::Playing;
}

void RestartMatch(GameWorld& world) {
    world.currentRound = 1;
    world.lastWinner = 0;
    world.matchWinner = 0;
    world.p1.score = 0;
    world.p1.roundsWon = 0;
    world.p2.score = 0;
    world.p2.roundsWon = 0;

    ResetRoundEntities(world);
    world.state = GameState::Playing;
    world.isPaused = false;
}

void ReturnToMenu(GameWorld& world) {
    world.isPaused = false;
    world.state = GameState::Menu;
}

void QueueDirectionP1(GameWorld& world, Direction dir) {
    if (world.state == GameState::Playing) {
        QueueBufferedDirection(world.p1, ApplyReverseIfActive(world.p1, dir));
    }
}

void QueueDirectionP2(GameWorld& world, Direction dir) {
    if (world.state == GameState::Playing && world.mode == GameMode::TwoPlayers) {
        QueueBufferedDirection(world.p2, ApplyReverseIfActive(world.p2, dir));
    }
}

void UpdateGame(GameWorld& world) {
    if (world.state != GameState::Playing || world.isPaused) return;

    UpdateStar(world);
    UpdatePowerUpSpawn(world);

    DecrementPowerUpTimers(world.p1);
    DecrementPowerUpTimers(world.p2);

    if (world.mode == GameMode::VsAI && world.p2.alive) {
        ComputeAIDirection(world, world.p2);
    }

    MovePlan plan1 = PlanMove(world.p1);
    MovePlan plan2 = PlanMove(world.p2);

    bool dies1 = plan1.active && WillDie(world, world.p1, plan1.newHead, world.p2);
    bool dies2 = plan2.active && WillDie(world, world.p2, plan2.newHead, world.p1);

    if (plan1.active && plan2.active && plan1.newHead == plan2.newHead) {
        dies1 = true;
        dies2 = true;
    }

    TryConsumeShieldOnCollision(world.p1, dies1, plan1.newHead);
    TryConsumeShieldOnCollision(world.p2, dies2, plan2.newHead);

    if (dies1) world.p1.alive = false;
    else if (plan1.active) ApplyMove(world, world.p1, world.p2, plan1.newHead);

    if (dies2) world.p2.alive = false;
    else if (plan2.active) ApplyMove(world, world.p2, world.p1, plan2.newHead);

    if (!world.p1.alive && !world.p2.alive) ConcludeRound(world, 0);
    else if (!world.p1.alive) ConcludeRound(world, 2);
    else if (!world.p2.alive) ConcludeRound(world, 1);
}