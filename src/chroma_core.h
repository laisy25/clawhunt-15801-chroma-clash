// CHROMA CLASH / 彩域大乱斗 -- deterministic, engine-independent rules core.
// C++17, integer-only simulation at 60 Hz. Coordinates use 1/100 pixel units.
// No RNG, clocks, floating point, Unreal headers or third-party dependencies.
// The Unreal layer (after award) is a presenter/input adapter around this core.
#pragma once

#include <array>
#include <cstdint>
#include <vector>

namespace chroma {

constexpr int kScale = 100;                        // fixed-point units per pixel
constexpr int kArenaWidth = 960 * kScale;
constexpr int kArenaHeight = 540 * kScale;
constexpr int kCellSize = 30 * kScale;
constexpr int kGridWidth = 32;
constexpr int kGridHeight = 18;
constexpr int kCellCount = kGridWidth * kGridHeight;
constexpr int kTickHz = 60;
constexpr int kPlayers = 4;
constexpr int kRounds = 3;
constexpr int kRoundTicks = 45 * kTickHz;
constexpr int kCountdownTicks = 3 * kTickHz;
constexpr int kRoundResultTicks = 3 * kTickHz;
constexpr int kFinalRushTicks = 10 * kTickHz;

constexpr int kPlayerRadius = 14 * kScale;
constexpr int kWalkStep = 283;                     // 2.83 px/tick, about 170 px/s
constexpr int kSpeedStep = 368;                    // +30%
constexpr int kDashStep = 700;                     // 7.00 px/tick = 420 px/s
constexpr int kFinalWalkStep = 325;                // +15%
constexpr int kFinalSpeedStep = 423;               // +30% then +15%
constexpr int kDashTicks = 13;
constexpr int kDashCooldownTicks = 210;
constexpr int kBombCooldownTicks = 180;
constexpr int kBombFlightTicks = 36;
constexpr int kBombRange = 130 * kScale;
constexpr int kBombPaintRadius = 64 * kScale;
constexpr int kBombPaintFinalRadius = 80 * kScale;
constexpr int kBombStunRadius = 50 * kScale;
constexpr int kStunTicks = 60;
constexpr int kHazardWarningTicks = 90;
constexpr int kHazardRadius = 70 * kScale;
constexpr int kHazardStunRadius = 60 * kScale;
constexpr int kHazardStunTicks = 48;
constexpr int kBrushRadius = 22 * kScale;
constexpr int kRollerRadius = 33 * kScale;
constexpr int kRollerRadiusFinal = 49 * kScale + 50; // 33 px * 1.5 = 49.5 px
constexpr int kPickupRadius = 22 * kScale;
constexpr int kSpeedEffectTicks = 300;
constexpr int kRollerEffectTicks = 420;
constexpr int kShieldEffectTicks = 480;
constexpr int kWallCellCount = 36;
constexpr int kPaintableCellCount = kCellCount - kWallCellCount;

enum class Phase { Title, Countdown, Playing, RoundResult, MatchEnd };
enum class PowerUpType { None = 0, Speed = 1, Roller = 2, Shield = 3 };

struct Input {
  bool left = false;
  bool right = false;
  bool up = false;
  bool down = false;
  bool dash = false;
  bool bomb = false;
};

struct Player {
  int x = 0;
  int y = 0;
  int facingX = 0;
  int facingY = 1000;  // unit vector scaled by 1000
  int color = 0;
  bool human = true;

  int dashTicks = 0;
  int dashCooldown = 0;
  int dashDirX = 0;
  int dashDirY = 1000;

  int bombCooldown = 0;
  int stunTicks = 0;
  int speedTicks = 0;
  int rollerTicks = 0;
  int shieldTicks = 0;

  int aiTargetX = 0;
  int aiTargetY = 0;
  int aiBombWanted = 0;

  bool prevDash = false;
  bool prevBomb = false;
};

struct Bomb {
  int owner = 0;
  int startX = 0;
  int startY = 0;
  int targetX = 0;
  int targetY = 0;
  int ticksLeft = kBombFlightTicks;
};

struct PowerUp {
  bool active = false;
  PowerUpType type = PowerUpType::None;
  int x = 0;
  int y = 0;
};

struct Rect {
  int x = 0;
  int y = 0;
  int w = 0;
  int h = 0;
};

// Arena geometry and fixed schedules, all in fixed-point units / ticks.
extern const std::array<Rect, 4> kWalls;
extern const std::array<std::array<int, 2>, 4> kSpawns;
extern const std::array<std::array<int, 2>, 5> kVents;
extern const std::array<std::array<int, 2>, 4> kPowerUpPoints;

const char* phaseName(Phase phase);
const char* powerUpName(PowerUpType type);
const char* colorName(int color);
const char* roundWinnerName(int winner);

class Game {
 public:
  Game();

  // Begin a fresh three-round match. humans in 0..4; 0 = bot-only attract mode.
  // Human seats are players 0..humans-1; the remaining seats are AI.
  void startMatch(int humans);
  // Set one seat's keyboard state for the next step. AI seats ignore this.
  void setInput(int player, const Input& input);
  void step();
  void stepN(int ticks);

  Phase phase() const { return phase_; }
  int round() const { return round_; }                 // 0-based
  int playTicks() const { return playTicks_; }
  int countdownTicks() const { return countdownTicks_; }
  int roundResultTicks() const { return roundResultTicks_; }
  int humanCount() const { return humanCount_; }
  int winner() const { return winner_; }               // 0..3, -1 = draw
  int territoryCount(int color) const;
  int totalScore(int color) const { return totalScores_[color]; }
  int roundScore(int color) const { return roundScores_[color]; }
  int cellOwner(int cx, int cy) const;
  bool isWallCell(int cx, int cy) const;
  int powerUpCount() const { return static_cast<int>(powerUps_.size()); }
  const Player& player(int index) const { return players_[index]; }
  const std::vector<Bomb>& bombs() const { return bombs_; }
  const std::array<PowerUp, 4>& powerUps() const { return powerUps_; }
  bool hazardWarning(int vent) const { return hazardWarning_[vent]; }
  bool finalRush() const;
  bool inDanger(const Player& p, int margin) const;

  // FNV-1a 64-bit digest of every gameplay-relevant field, fixed order.
  // Used by replay and determinism tests, never by gameplay decisions.
  std::uint64_t hash() const;

#ifdef CHROMA_TESTING
  // Test hooks. Normal play never calls these; the UE build omits them.
  void debugTeleport(int player, int x, int y);
  void debugSetFacing(int player, int fx, int fy);
  void debugSetPlayTicks(int ticks);
  void debugGrantPowerUp(int player, PowerUpType type, int ticks);
  void debugSetStun(int player, int ticks);
  void debugSetCooldowns(int player, int dash, int bomb);
  void debugClearPaint();
  void debugSetCell(int cx, int cy, int owner);
#endif

 private:
  Phase phase_ = Phase::Title;
  int round_ = 0;
  int playTicks_ = 0;
  int countdownTicks_ = 0;
  int roundResultTicks_ = 0;
  int humanCount_ = 1;
  int winner_ = -1;

  std::array<int, kCellCount> owners_{};
  std::array<bool, kCellCount> walls_{};
  std::array<Player, kPlayers> players_{};
  std::vector<Bomb> bombs_;
  std::array<PowerUp, 4> powerUps_{};
  std::array<bool, 5> hazardWarning_{};
  std::array<int, kPlayers> totalScores_{};
  std::array<int, kPlayers> roundScores_{};
  std::array<Input, kPlayers> inputs_{};

  void prepareRound();
  void beginPlaying();
  void endRound();
  void finishMatch();
  void processHazards();
  void spawnPowerUps();
  void updateBombs();
  void endOfTick();
  void updateFacing(Player& p, int dx, int dy);
  void moveBy(Player& p, int deltaX, int deltaY);
  void paintPlayer(Player& p);
  void launchBomb(Player& p);
  void applyBomb(const Bomb& bomb);
  void applyStun(Player& p, int ticks);
  void applyPowerUp(Player& p, PowerUpType type);
  void updateAI(Player& p, Input& input);
  Input chooseAITarget(Player& p);
  void pickUpPowerUps();
  bool collidesWithWall(int x, int y) const;
  bool cellUnder(int index, int x, int y, int radius) const;
  void paintCircle(int x, int y, int radius, int color);
};

}  // namespace chroma
