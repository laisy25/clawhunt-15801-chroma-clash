#include "chroma_core.h"

#include <algorithm>
#include <climits>
#include <cstddef>

namespace chroma {

const std::array<Rect, 4> kWalls = {{
    {150 * kScale, 90 * kScale, 90 * kScale, 90 * kScale},
    {720 * kScale, 90 * kScale, 90 * kScale, 90 * kScale},
    {150 * kScale, 360 * kScale, 90 * kScale, 90 * kScale},
    {720 * kScale, 360 * kScale, 90 * kScale, 90 * kScale},
}};

const std::array<std::array<int, 2>, 4> kSpawns = {{
    {{90 * kScale, 90 * kScale}},
    {{870 * kScale, 90 * kScale}},
    {{90 * kScale, 450 * kScale}},
    {{870 * kScale, 450 * kScale}},
}};

const std::array<std::array<int, 2>, 5> kVents = {{
    {{480 * kScale, 270 * kScale}},
    {{240 * kScale, 270 * kScale}},
    {{720 * kScale, 270 * kScale}},
    {{480 * kScale, 120 * kScale}},
    {{480 * kScale, 420 * kScale}},
}};

const std::array<std::array<int, 2>, 4> kPowerUpPoints = {{
    {{480 * kScale, 90 * kScale}},
    {{90 * kScale, 270 * kScale}},
    {{870 * kScale, 270 * kScale}},
    {{480 * kScale, 450 * kScale}},
}};

namespace {

constexpr int kRoundWaveCount[kRounds] = {2, 3, 4};
constexpr int kWaveVents[kRounds] = {1, 2, 3};
constexpr int kWaveTime[kRounds][4] = {
    {900, 1800, 0, 0},
    {720, 1560, 2400, 0},
    {600, 1320, 2040, 2520},
};
constexpr int kWaveVent[kRounds][4][3] = {
    {{0, 0, 0}, {1, 0, 0}, {0, 0, 0}, {0, 0, 0}},
    {{0, 1, 0}, {2, 3, 0}, {4, 0, 0}, {0, 0, 0}},
    {{0, 1, 2}, {3, 4, 0}, {1, 2, 3}, {4, 0, 1}},
};
constexpr int kPowerUpTime[5] = {480, 960, 1440, 1920, 2400};
constexpr int kPowerUpSlot[5] = {0, 1, 2, 3, 0};
constexpr PowerUpType kPowerUpKind[5] = {
    PowerUpType::Speed, PowerUpType::Roller, PowerUpType::Shield,
    PowerUpType::Speed, PowerUpType::Roller};

int clampInt(int value, int low, int high) {
  return std::max(low, std::min(high, value));
}

int signOf(int value) {
  return (value > 0) - (value < 0);
}

long long distanceSquared(int ax, int ay, int bx, int by) {
  const long long dx = static_cast<long long>(ax) - bx;
  const long long dy = static_cast<long long>(ay) - by;
  return dx * dx + dy * dy;
}

}  // namespace

const char* phaseName(Phase phase) {
  switch (phase) {
    case Phase::Title: return "TITLE";
    case Phase::Countdown: return "COUNTDOWN";
    case Phase::Playing: return "PLAYING";
    case Phase::RoundResult: return "ROUND_RESULT";
    case Phase::MatchEnd: return "MATCH_END";
  }
  return "UNKNOWN";
}

const char* powerUpName(PowerUpType type) {
  switch (type) {
    case PowerUpType::Speed: return "SPEED";
    case PowerUpType::Roller: return "BIG_ROLLER";
    case PowerUpType::Shield: return "SHIELD";
    case PowerUpType::None: return "NONE";
  }
  return "NONE";
}

const char* colorName(int color) {
  static const char* kNames[kPlayers] = {"CORAL", "SKY", "LIME", "GOLD"};
  if (color < 0 || color >= kPlayers) return "NONE";
  return kNames[color];
}

const char* roundWinnerName(int winner) {
  if (winner < 0) return "DRAW";
  return colorName(winner);
}

Game::Game() {
  owners_.fill(-1);
  walls_.fill(false);
  for (int cy = 0; cy < kGridHeight; ++cy) {
    for (int cx = 0; cx < kGridWidth; ++cx) {
      const int centerX = cx * kCellSize + kCellSize / 2;
      const int centerY = cy * kCellSize + kCellSize / 2;
      for (const Rect& wall : kWalls) {
        if (centerX >= wall.x && centerX < wall.x + wall.w &&
            centerY >= wall.y && centerY < wall.y + wall.h) {
          walls_[cy * kGridWidth + cx] = true;
          break;
        }
      }
    }
  }
  phase_ = Phase::Title;
  prepareRound();
  phase_ = Phase::Title;
  inputs_.fill(Input{});
}

void Game::startMatch(int humans) {
  humanCount_ = clampInt(humans, 0, kPlayers);
  round_ = 0;
  winner_ = -1;
  totalScores_.fill(0);
  inputs_.fill(Input{});
  phase_ = Phase::Countdown;
  prepareRound();
}

void Game::prepareRound() {
  owners_.fill(-1);
  bombs_.clear();
  for (PowerUp& powerUp : powerUps_) powerUp = PowerUp{};
  hazardWarning_.fill(false);
  roundScores_.fill(0);
  playTicks_ = 0;
  roundResultTicks_ = 0;
  countdownTicks_ = kCountdownTicks;

  for (int i = 0; i < kPlayers; ++i) {
    Player& p = players_[i];
    p = Player{};
    p.color = i;
    p.human = i < humanCount_;
    p.x = kSpawns[i][0];
    p.y = kSpawns[i][1];
    const int dx = signOf(kArenaWidth / 2 - p.x);
    const int dy = signOf(kArenaHeight / 2 - p.y);
    p.facingX = dx * 707;
    p.facingY = dy * 707;
    p.aiTargetX = kArenaWidth / 2;
    p.aiTargetY = kArenaHeight / 2;
    p.prevDash = false;
    p.prevBomb = false;
  }
}

void Game::setInput(int player, const Input& input) {
  if (player < 0 || player >= kPlayers) return;
  inputs_[player] = input;
}

void Game::step() {
  if (phase_ == Phase::Countdown) {
    if (countdownTicks_ > 0) --countdownTicks_;
    if (countdownTicks_ == 0) beginPlaying();
    return;
  }
  if (phase_ == Phase::RoundResult) {
    if (roundResultTicks_ > 0) --roundResultTicks_;
    if (roundResultTicks_ == 0) {
      if (round_ + 1 < kRounds) {
        ++round_;
        phase_ = Phase::Countdown;
        prepareRound();
      } else {
        finishMatch();
      }
    }
    return;
  }
  if (phase_ != Phase::Playing) return;

  processHazards();
  updateBombs();
  spawnPowerUps();

  for (int i = 0; i < kPlayers; ++i) {
    Player& p = players_[i];
    if (!p.human) updateAI(p, inputs_[i]);
  }

  for (int i = 0; i < kPlayers; ++i) {
    Player& p = players_[i];
    const Input in = inputs_[i];
    const bool dashPressed = in.dash && !p.prevDash;
    const bool bombPressed = in.bomb && !p.prevBomb;

    int dx = 0;
    int dy = 0;
    if (in.left) --dx;
    if (in.right) ++dx;
    if (in.up) --dy;
    if (in.down) ++dy;
    updateFacing(p, dx, dy);

    if (p.stunTicks == 0) {
      if (dashPressed && p.dashCooldown == 0 && p.dashTicks == 0) {
        p.dashTicks = kDashTicks;
        p.dashCooldown = kDashCooldownTicks;
        if (dx != 0 || dy != 0) {
          p.dashDirX = (dx != 0 && dy != 0) ? dx * 707 : dx * 1000;
          p.dashDirY = (dx != 0 && dy != 0) ? dy * 707 : dy * 1000;
        } else {
          p.dashDirX = p.facingX;
          p.dashDirY = p.facingY;
        }
      }
      if (bombPressed && p.bombCooldown == 0) launchBomb(p);
    }

    if (p.stunTicks == 0) {
      if (p.dashTicks > 0) {
        moveBy(p, p.dashDirX * kDashStep / 1000, p.dashDirY * kDashStep / 1000);
      } else if (dx != 0 || dy != 0) {
        int step = kWalkStep;
        if (finalRush()) step = kFinalWalkStep;
        if (p.speedTicks > 0) step = finalRush() ? kFinalSpeedStep : kSpeedStep;
        if (dx != 0 && dy != 0) step = step * 707 / 1000;
        moveBy(p, dx * step, dy * step);
      }
    }

    p.prevDash = in.dash;
    p.prevBomb = in.bomb;
  }

  // Rotate the paint resolution order so no seat permanently wins overlap ties.
  for (int order = 0; order < kPlayers; ++order) {
    const int index = (playTicks_ + order) % kPlayers;
    Player& p = players_[index];
    if (p.stunTicks == 0) paintPlayer(p);
  }

  endOfTick();
  pickUpPowerUps();
  ++playTicks_;
  if (playTicks_ >= kRoundTicks) endRound();
}

void Game::stepN(int ticks) {
  for (int i = 0; i < ticks; ++i) step();
}

void Game::beginPlaying() {
  phase_ = Phase::Playing;
  playTicks_ = 0;
}

void Game::endRound() {
  for (int color = 0; color < kPlayers; ++color) {
    roundScores_[color] = territoryCount(color);
    totalScores_[color] += roundScores_[color];
  }
  phase_ = Phase::RoundResult;
  roundResultTicks_ = kRoundResultTicks;
  bombs_.clear();
  hazardWarning_.fill(false);
}

void Game::finishMatch() {
  int best = -1;
  for (int color = 0; color < kPlayers; ++color) best = std::max(best, totalScores_[color]);
  std::array<int, kPlayers> tied{};
  int tiedCount = 0;
  for (int color = 0; color < kPlayers; ++color) {
    if (totalScores_[color] == best) tied[tiedCount++] = color;
  }
  winner_ = tied[0];
  if (tiedCount > 1) {
    int bestLast = -1;
    int bestLastCount = 0;
    int bestLastPlayer = -1;
    for (int i = 0; i < tiedCount; ++i) {
      const int color = tied[i];
      if (roundScores_[color] > bestLast) {
        bestLast = roundScores_[color];
        bestLastCount = 1;
        bestLastPlayer = color;
      } else if (roundScores_[color] == bestLast) {
        ++bestLastCount;
      }
    }
    winner_ = (bestLastCount == 1) ? bestLastPlayer : -1;
  }
  phase_ = Phase::MatchEnd;
}

void Game::processHazards() {
  for (int wave = 0; wave < kRoundWaveCount[round_]; ++wave) {
    const int blastAt = kWaveTime[round_][wave];
    const int warningAt = blastAt - kHazardWarningTicks;
    if (playTicks_ == warningAt) {
      for (int i = 0; i < kWaveVents[round_]; ++i) {
        const int vent = kWaveVent[round_][wave][i];
        if (vent >= 0 && vent < 5) hazardWarning_[vent] = true;
      }
    }
    if (playTicks_ == blastAt) {
      for (int i = 0; i < kWaveVents[round_]; ++i) {
        const int vent = kWaveVent[round_][wave][i];
        if (vent < 0 || vent >= 5) continue;
        hazardWarning_[vent] = false;
        const int x = kVents[vent][0];
        const int y = kVents[vent][1];
        paintCircle(x, y, kHazardRadius, -1);
        for (int p = 0; p < kPlayers; ++p) {
          if (distanceSquared(players_[p].x, players_[p].y, x, y) <=
              static_cast<long long>(kHazardStunRadius) * kHazardStunRadius) {
            applyStun(players_[p], kHazardStunTicks);
          }
        }
      }
    }
  }
}

void Game::spawnPowerUps() {
  for (int i = 0; i < 5; ++i) {
    if (playTicks_ != kPowerUpTime[i]) continue;
    const int slot = kPowerUpSlot[i];
    PowerUp& powerUp = powerUps_[slot];
    powerUp.active = true;
    powerUp.type = kPowerUpKind[i];
    powerUp.x = kPowerUpPoints[slot][0];
    powerUp.y = kPowerUpPoints[slot][1];
  }
}

void Game::updateBombs() {
  for (Bomb& bomb : bombs_) {
    if (bomb.ticksLeft > 0) --bomb.ticksLeft;
  }
  std::vector<Bomb> keep;
  keep.reserve(bombs_.size());
  for (const Bomb& bomb : bombs_) {
    if (bomb.ticksLeft <= 0) {
      applyBomb(bomb);
    } else {
      keep.push_back(bomb);
    }
  }
  bombs_.swap(keep);
}

void Game::applyBomb(const Bomb& bomb) {
  const int paintRadius = finalRush() ? kBombPaintFinalRadius : kBombPaintRadius;
  paintCircle(bomb.targetX, bomb.targetY, paintRadius, bomb.owner);
  for (int p = 0; p < kPlayers; ++p) {
    if (p == bomb.owner) continue;
    if (distanceSquared(players_[p].x, players_[p].y, bomb.targetX, bomb.targetY) <=
        static_cast<long long>(kBombStunRadius) * kBombStunRadius) {
      applyStun(players_[p], kStunTicks);
    }
  }
}

void Game::applyStun(Player& p, int ticks) {
  if (p.shieldTicks > 0) {
    p.shieldTicks = 0;
    return;
  }
  p.stunTicks = std::max(p.stunTicks, ticks);
  p.dashTicks = 0;
}

void Game::applyPowerUp(Player& p, PowerUpType type) {
  switch (type) {
    case PowerUpType::Speed:
      p.speedTicks = kSpeedEffectTicks;
      break;
    case PowerUpType::Roller:
      p.rollerTicks = kRollerEffectTicks;
      break;
    case PowerUpType::Shield:
      p.shieldTicks = kShieldEffectTicks;
      break;
    case PowerUpType::None:
      break;
  }
}

void Game::pickUpPowerUps() {
  for (PowerUp& powerUp : powerUps_) {
    if (!powerUp.active) continue;
    for (int i = 0; i < kPlayers; ++i) {
      Player& p = players_[i];
      if (p.stunTicks > 0) continue;
      if (distanceSquared(p.x, p.y, powerUp.x, powerUp.y) <=
          static_cast<long long>(kPickupRadius) * kPickupRadius) {
        applyPowerUp(p, powerUp.type);
        powerUp.active = false;
        break;
      }
    }
  }
}

void Game::updateFacing(Player& p, int dx, int dy) {
  if (dx == 0 && dy == 0) return;
  p.facingX = (dx != 0 && dy != 0) ? dx * 707 : dx * 1000;
  p.facingY = (dx != 0 && dy != 0) ? dy * 707 : dy * 1000;
}

void Game::launchBomb(Player& p) {
  Bomb bomb;
  bomb.owner = p.color;
  bomb.startX = p.x;
  bomb.startY = p.y;
  bomb.targetX = p.x + p.facingX * kBombRange / 1000;
  bomb.targetY = p.y + p.facingY * kBombRange / 1000;
  bomb.targetX = clampInt(bomb.targetX, kPlayerRadius, kArenaWidth - kPlayerRadius);
  bomb.targetY = clampInt(bomb.targetY, kPlayerRadius, kArenaHeight - kPlayerRadius);
  bomb.ticksLeft = kBombFlightTicks;
  bombs_.push_back(bomb);
  p.bombCooldown = kBombCooldownTicks;
}

void Game::moveBy(Player& p, int deltaX, int deltaY) {
  if (deltaX != 0) {
    const int nx = clampInt(p.x + deltaX, kPlayerRadius, kArenaWidth - kPlayerRadius);
    if (!collidesWithWall(nx, p.y)) p.x = nx;
  }
  if (deltaY != 0) {
    const int ny = clampInt(p.y + deltaY, kPlayerRadius, kArenaHeight - kPlayerRadius);
    if (!collidesWithWall(p.x, ny)) p.y = ny;
  }
}

bool Game::collidesWithWall(int x, int y) const {
  for (const Rect& wall : kWalls) {
    const int closestX = clampInt(x, wall.x, wall.x + wall.w);
    const int closestY = clampInt(y, wall.y, wall.y + wall.h);
    if (distanceSquared(x, y, closestX, closestY) <
        static_cast<long long>(kPlayerRadius) * kPlayerRadius) {
      return true;
    }
  }
  return false;
}

void Game::paintPlayer(Player& p) {
  if (p.stunTicks > 0) return;
  int radius = kBrushRadius;
  if (p.rollerTicks > 0) radius = kRollerRadius;
  if (finalRush()) radius = (p.rollerTicks > 0) ? kRollerRadiusFinal : kBrushRadius * 3 / 2;
  paintCircle(p.x, p.y, radius, p.color);
}

void Game::paintCircle(int x, int y, int radius, int color) {
  for (int cy = 0; cy < kGridHeight; ++cy) {
    for (int cx = 0; cx < kGridWidth; ++cx) {
      const int index = cy * kGridWidth + cx;
      if (walls_[index]) continue;
      if (cellUnder(index, x, y, radius)) owners_[index] = color;
    }
  }
}

bool Game::cellUnder(int index, int x, int y, int radius) const {
  const int cx = index % kGridWidth;
  const int cy = index / kGridWidth;
  const int centerX = cx * kCellSize + kCellSize / 2;
  const int centerY = cy * kCellSize + kCellSize / 2;
  return distanceSquared(centerX, centerY, x, y) <=
         static_cast<long long>(radius) * radius;
}

void Game::endOfTick() {
  for (Player& p : players_) {
    if (p.dashTicks > 0) --p.dashTicks;
    if (p.dashCooldown > 0) --p.dashCooldown;
    if (p.bombCooldown > 0) --p.bombCooldown;
    if (p.stunTicks > 0) --p.stunTicks;
    if (p.speedTicks > 0) --p.speedTicks;
    if (p.rollerTicks > 0) --p.rollerTicks;
    if (p.shieldTicks > 0) --p.shieldTicks;
  }
}

int Game::territoryCount(int color) const {
  int count = 0;
  for (int i = 0; i < kCellCount; ++i) {
    if (!walls_[i] && owners_[i] == color) ++count;
  }
  return count;
}

int Game::cellOwner(int cx, int cy) const {
  if (cx < 0 || cx >= kGridWidth || cy < 0 || cy >= kGridHeight) return -1;
  return owners_[cy * kGridWidth + cx];
}

bool Game::isWallCell(int cx, int cy) const {
  if (cx < 0 || cx >= kGridWidth || cy < 0 || cy >= kGridHeight) return true;
  return walls_[cy * kGridWidth + cx];
}

bool Game::finalRush() const {
  return phase_ == Phase::Playing && playTicks_ >= kRoundTicks - kFinalRushTicks;
}

bool Game::inDanger(const Player& p, int margin) const {
  for (int vent = 0; vent < 5; ++vent) {
    if (!hazardWarning_[vent]) continue;
    const int radius = kHazardRadius + margin;
    if (distanceSquared(p.x, p.y, kVents[vent][0], kVents[vent][1]) <=
        static_cast<long long>(radius) * radius) {
      return true;
    }
  }
  for (const Bomb& bomb : bombs_) {
    const int radius = kBombPaintRadius + margin;
    if (distanceSquared(p.x, p.y, bomb.targetX, bomb.targetY) <= radius * radius) {
      return true;
    }
  }
  return false;
}

void Game::updateAI(Player& p, Input& input) {
  input = Input{};
  const int decisionPhase = (p.color * 2) % 8;
  const bool decide = (playTicks_ + decisionPhase) % 8 == 0;

  int targetX = p.aiTargetX;
  int targetY = p.aiTargetY;
  int bombWanted = 0;

  if (decide) {
    if (inDanger(p, 2200)) {
      int awayX = 0;
      int awayY = 0;
      for (int vent = 0; vent < 5; ++vent) {
        if (!hazardWarning_[vent]) continue;
        const int dx = p.x - kVents[vent][0];
        const int dy = p.y - kVents[vent][1];
        if (dx * dx + dy * dy <= (kHazardRadius + 2600) * (kHazardRadius + 2600)) {
          awayX += signOf(dx);
          awayY += signOf(dy);
        }
      }
      for (const Bomb& bomb : bombs_) {
        const int dx = p.x - bomb.targetX;
        const int dy = p.y - bomb.targetY;
        if (dx * dx + dy * dy <= (kBombPaintRadius + 2600) * (kBombPaintRadius + 2600)) {
          awayX += signOf(dx);
          awayY += signOf(dy);
        }
      }
      if (awayX == 0 && awayY == 0) {
        awayX = (p.color % 2 == 0) ? -1 : 1;
        awayY = (p.color < 2) ? -1 : 1;
      }
      p.aiTargetX = p.x + awayX * 12000;
      p.aiTargetY = p.y + awayY * 12000;
      targetX = p.aiTargetX;
      targetY = p.aiTargetY;
    } else {
      int enemy = -1;
      long long enemyDist = LLONG_MAX;
      for (int i = 0; i < kPlayers; ++i) {
        if (i == p.color) continue;
        const long long d = distanceSquared(p.x, p.y, players_[i].x, players_[i].y);
        if (d < enemyDist) {
          enemyDist = d;
          enemy = i;
        }
      }
      if (enemy >= 0 && enemyDist <= 14000LL * 14000 && p.bombCooldown == 0) {
        targetX = players_[enemy].x;
        targetY = players_[enemy].y;
        bombWanted = 1;
      } else {
        int powerSlot = -1;
        long long powerDist = LLONG_MAX;
        for (int slot = 0; slot < 4; ++slot) {
          if (!powerUps_[slot].active) continue;
          if (inDanger(players_[p.color], 0) &&
              distanceSquared(p.x, p.y, powerUps_[slot].x, powerUps_[slot].y) < 10000LL * 10000) {
            continue;
          }
          const long long d = distanceSquared(p.x, p.y, powerUps_[slot].x, powerUps_[slot].y);
          if (d < powerDist) {
            powerDist = d;
            powerSlot = slot;
          }
        }
        if (powerSlot >= 0 && powerDist <= 22000LL * 22000) {
          targetX = powerUps_[powerSlot].x;
          targetY = powerUps_[powerSlot].y;
        } else {
          long long bestScore = -1;
          int bestX = kArenaWidth / 2;
          int bestY = kArenaHeight / 2;
          for (int cy = 0; cy < kGridHeight; ++cy) {
            for (int cx = 0; cx < kGridWidth; ++cx) {
              const int index = cy * kGridWidth + cx;
              if (walls_[index] || owners_[index] == p.color) continue;
              const int x = cx * kCellSize + kCellSize / 2;
              const int y = cy * kCellSize + kCellSize / 2;
              bool unsafe = false;
              for (int vent = 0; vent < 5; ++vent) {
                if (hazardWarning_[vent] &&
                    distanceSquared(x, y, kVents[vent][0], kVents[vent][1]) <=
                        (kHazardRadius + 2200) * (kHazardRadius + 2200)) {
                  unsafe = true;
                  break;
                }
              }
              if (unsafe) continue;
              long long value = (owners_[index] < 0) ? 1000 : 1500;
              const long long centerDistance =
                  distanceSquared(x, y, kArenaWidth / 2, kArenaHeight / 2);
              value += std::max(0LL, 600LL - centerDistance / 2000000);
              const long long dist = distanceSquared(p.x, p.y, x, y);
              const long long score = value * 1000000LL / (dist + 5000LL);
              if (score > bestScore) {
                bestScore = score;
                bestX = x;
                bestY = y;
              }
            }
          }
          targetX = bestX;
          targetY = bestY;
        }
      }
      p.aiTargetX = targetX;
      p.aiTargetY = targetY;
    }
    p.aiBombWanted = bombWanted;
  }

  const int dx = signOf(targetX - p.x);
  const int dy = signOf(targetY - p.y);
  input.left = dx < 0;
  input.right = dx > 0;
  input.up = dy < 0;
  input.down = dy > 0;

  if (inDanger(p, 1600) && p.dashCooldown == 0) input.dash = true;
  if (decide && p.aiBombWanted != 0) input.bomb = true;
  if (!inDanger(p, 1600) && (targetX != p.x || targetY != p.y)) {
    const long long d = distanceSquared(p.x, p.y, targetX, targetY);
    if (d > 18000LL * 18000 && p.dashCooldown == 0 && p.stunTicks == 0) input.dash = true;
  }
}

std::uint64_t Game::hash() const {
  std::uint64_t h = 1469598103934665603ULL;
  auto mix = [&h](std::uint64_t value) {
    h ^= value;
    h *= 1099511628211ULL;
  };
  mix(static_cast<std::uint64_t>(phase_));
  mix(static_cast<std::uint64_t>(round_));
  mix(static_cast<std::uint64_t>(playTicks_));
  mix(static_cast<std::uint64_t>(countdownTicks_));
  mix(static_cast<std::uint64_t>(roundResultTicks_));
  mix(static_cast<std::uint64_t>(humanCount_));
  mix(static_cast<std::uint64_t>(winner_ + 1));
  mix(static_cast<std::uint64_t>(bombs_.size()));
  for (int i = 0; i < kPlayers; ++i) {
    const Player& p = players_[i];
    const std::uint64_t fields[] = {
        static_cast<std::uint64_t>(p.x),
        static_cast<std::uint64_t>(p.y),
        static_cast<std::uint64_t>(p.facingX),
        static_cast<std::uint64_t>(p.facingY),
        static_cast<std::uint64_t>(p.dashTicks),
        static_cast<std::uint64_t>(p.dashCooldown),
        static_cast<std::uint64_t>(p.bombCooldown),
        static_cast<std::uint64_t>(p.stunTicks),
        static_cast<std::uint64_t>(p.speedTicks),
        static_cast<std::uint64_t>(p.rollerTicks),
        static_cast<std::uint64_t>(p.shieldTicks),
        static_cast<std::uint64_t>(totalScores_[i]),
        static_cast<std::uint64_t>(roundScores_[i]),
    };
    for (std::uint64_t field : fields) mix(field);
  }
  for (int i = 0; i < kCellCount; ++i) {
    mix(static_cast<std::uint64_t>(owners_[i] + 2));
  }
  for (const Bomb& bomb : bombs_) {
    mix(static_cast<std::uint64_t>(bomb.owner));
    mix(static_cast<std::uint64_t>(bomb.startX));
    mix(static_cast<std::uint64_t>(bomb.startY));
    mix(static_cast<std::uint64_t>(bomb.targetX));
    mix(static_cast<std::uint64_t>(bomb.targetY));
    mix(static_cast<std::uint64_t>(bomb.ticksLeft));
  }
  for (const PowerUp& powerUp : powerUps_) {
    mix(static_cast<std::uint64_t>(powerUp.active));
    mix(static_cast<std::uint64_t>(powerUp.type));
  }
  for (bool warning : hazardWarning_) mix(warning ? 1ULL : 0ULL);
  return h;
}

#ifdef CHROMA_TESTING
void Game::debugTeleport(int player, int x, int y) {
  if (player < 0 || player >= kPlayers) return;
  players_[player].x = clampInt(x, kPlayerRadius, kArenaWidth - kPlayerRadius);
  players_[player].y = clampInt(y, kPlayerRadius, kArenaHeight - kPlayerRadius);
}

void Game::debugSetFacing(int player, int fx, int fy) {
  if (player < 0 || player >= kPlayers) return;
  players_[player].facingX = fx;
  players_[player].facingY = fy;
}

void Game::debugSetPlayTicks(int ticks) {
  playTicks_ = clampInt(ticks, 0, kRoundTicks - 1);
}

void Game::debugGrantPowerUp(int player, PowerUpType type, int ticks) {
  if (player < 0 || player >= kPlayers) return;
  ticks = std::max(0, ticks);
  switch (type) {
    case PowerUpType::Speed:
      players_[player].speedTicks = ticks;
      break;
    case PowerUpType::Roller:
      players_[player].rollerTicks = ticks;
      break;
    case PowerUpType::Shield:
      players_[player].shieldTicks = ticks;
      break;
    case PowerUpType::None:
      break;
  }
}

void Game::debugSetStun(int player, int ticks) {
  if (player < 0 || player >= kPlayers) return;
  players_[player].stunTicks = std::max(0, ticks);
}

void Game::debugSetCooldowns(int player, int dash, int bomb) {
  if (player < 0 || player >= kPlayers) return;
  players_[player].dashCooldown = dash;
  players_[player].bombCooldown = bomb;
}

void Game::debugClearPaint() {
  owners_.fill(-1);
}

void Game::debugSetCell(int cx, int cy, int owner) {
  if (cx < 0 || cx >= kGridWidth || cy < 0 || cy >= kGridHeight) return;
  const int index = cy * kGridWidth + cx;
  if (walls_[index]) return;
  owners_[index] = owner;
}
#endif

}  // namespace chroma
