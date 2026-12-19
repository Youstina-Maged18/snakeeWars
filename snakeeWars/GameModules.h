#pragma once
#include "Types.h"

// Member 2: Maps & Spawn
void SetActiveMap(int mapId);
int GetActiveMap();
bool IsMapObstacle(const GameWorld& world, int x, int y);
bool IsOccupied(const GameWorld& world, int x, int y);
Vec2i FindFreeCell(const GameWorld& world);
void EnsureTwoApples(GameWorld& world);
void UpdateStar(GameWorld& world);
void UpdatePowerUpSpawn(GameWorld& world);
void DrawMapObstacles3D(const GameWorld& world, int mapId);

// Member 3: Power-Ups
void DecrementPowerUpTimers(Snake& s);
void ApplyPowerUpEffect(Snake& taker, Snake& opponent, PowerUpType type);
bool HasSpeedBoostActive(const GameWorld& world);
bool TryConsumeShieldOnCollision(Snake& s, bool& dies, Vec2i& newHead);
Direction ApplyReverseIfActive(const Snake& s, Direction dir);

// Member 4: Input Buffer & Speed
bool IsOppositeDirection(Direction a, Direction b);
void QueueBufferedDirection(Snake& snake, Direction dir);
void ApplyBufferedDirection(Snake& snake);
int GetGameSpeed(const GameWorld& world);

// Member 1: Core Logic & AI
void InitGame(GameWorld& world);
void StartMatch(GameWorld& world, GameMode mode);
void StartNextRound(GameWorld& world);
void RestartMatch(GameWorld& world);
void ReturnToMenu(GameWorld& world);
void QueueDirectionP1(GameWorld& world, Direction dir);
void QueueDirectionP2(GameWorld& world, Direction dir);
void UpdateGame(GameWorld& world);

// Member 5: Heads, 3D World & Screens
void RunSnakeWars3D(int argc, char** argv);