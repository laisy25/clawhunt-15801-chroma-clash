// CHROMA CLASH -- native, preset-input rule tests.
// Build with -DCHROMA_TESTING; the production/UE build does not expose hooks.
#include "chroma_core.h"

#include <cstdint>
#include <cstdio>
#include <string>

using namespace chroma;

namespace {

int gChecks = 0;
int gFails = 0;
int gGroupChecks = 0;
std::string gGroup;

void group(const char* name) {
  gGroup = name;
  gGroupChecks = 0;
  std::printf("\n[%s]\n", name);
}

#define CHECK(cond)                                                          \
  do {                                                                      \
    ++gChecks;                                                               \
    ++gGroupChecks;                                                          \
    if (!(cond)) {                                                           \
      ++gFails;                                                              \
      std::printf("  FAIL line %d: %s\n", __LINE__, #cond);                  \
    }                                                                        \
  } while (0)

#define CHECK_EQ(actual, expected)                                           \
  do {                                                                      \
    ++gChecks;                                                               \
    ++gGroupChecks;                                                          \
    const long long a_ = static_cast<long long>(actual);                     \
    const long long e_ = static_cast<long long>(expected);                   \
    if (a_ != e_) {                                                          \
      ++gFails;                                                              \
      std::printf("  FAIL line %d: %s = %lld, expected %lld\n",              \
                  __LINE__, #actual, a_, e_);                                \
    }                                                                        \
  } while (0)

void toPlaying(Game& g) {
  int guard = 0;
  while (g.phase() != Phase::Playing && guard++ < 2000) g.step();
  CHECK(g.phase() == Phase::Playing);
}

void testGeometryAndTitle() {
  group("geometry / title / initial state");
  Game g;
  CHECK(g.phase() == Phase::Title);
  CHECK_EQ(g.humanCount(), 1);
  CHECK_EQ(g.player(0).x, kSpawns[0][0]);
  CHECK_EQ(g.player(0).y, kSpawns[0][1]);
  CHECK_EQ(g.player(0).facingX, 707);
  CHECK_EQ(g.player(0).facingY, 707);
  CHECK_EQ(g.player(3).facingX, -707);
  CHECK_EQ(g.player(3).facingY, -707);
  CHECK(g.player(0).human);
  CHECK(!g.player(1).human);
  CHECK_EQ(g.powerUpCount(), 4);
  CHECK(!g.powerUps()[0].active);

  int walls = 0;
  int paintable = 0;
  for (int cy = 0; cy < kGridHeight; ++cy) {
    for (int cx = 0; cx < kGridWidth; ++cx) {
      if (g.isWallCell(cx, cy)) {
        ++walls;
      } else {
        ++paintable;
      }
    }
  }
  CHECK_EQ(walls, kWallCellCount);
  CHECK_EQ(paintable, kPaintableCellCount);
  CHECK_EQ(walls + paintable, kCellCount);
  CHECK_EQ(g.territoryCount(0), 0);
  CHECK_EQ(g.territoryCount(1), 0);
  CHECK_EQ(g.territoryCount(2), 0);
  CHECK_EQ(g.territoryCount(3), 0);

  g.debugSetCell(5, 3, 2);
  CHECK_EQ(g.cellOwner(5, 3), -1);
  CHECK_EQ(g.player(0).x, kSpawns[0][0]);
  CHECK_EQ(static_cast<int>(g.hash() != 0), 1);

  g.stepN(60);
  CHECK(g.phase() == Phase::Title);
  CHECK_EQ(g.playTicks(), 0);
}

void testCountdownAndSpawns() {
  group("countdown / spawn paint / restart");
  Game g;
  g.startMatch(4);
  CHECK(g.phase() == Phase::Countdown);
  CHECK_EQ(g.round(), 0);
  CHECK_EQ(g.countdownTicks(), kCountdownTicks);
  CHECK_EQ(g.humanCount(), 4);
  CHECK(g.player(3).human);
  for (int i = 0; i < kCountdownTicks - 1; ++i) g.step();
  CHECK(g.phase() == Phase::Countdown);
  CHECK_EQ(g.countdownTicks(), 1);
  CHECK_EQ(g.territoryCount(0), 0);
  g.step();
  CHECK(g.phase() == Phase::Playing);
  CHECK_EQ(g.countdownTicks(), 0);
  CHECK_EQ(g.playTicks(), 0);
  // Each isolated corner brush is 22 px and covers the four surrounding cells.
  g.step();
  CHECK_EQ(g.territoryCount(0), 4);
  CHECK_EQ(g.territoryCount(1), 4);
  CHECK_EQ(g.territoryCount(2), 4);
  CHECK_EQ(g.territoryCount(3), 4);
  CHECK_EQ(g.playTicks(), 1);

  g.stepN(10);
  g.startMatch(2);
  CHECK(g.phase() == Phase::Countdown);
  CHECK_EQ(g.round(), 0);
  CHECK_EQ(g.totalScore(0), 0);
  CHECK_EQ(g.totalScore(1), 0);
  CHECK_EQ(g.territoryCount(0), 0);
  CHECK(g.player(0).human);
  CHECK(g.player(1).human);
  CHECK(!g.player(2).human);
  CHECK(!g.player(3).human);

  g.startMatch(9);
  CHECK_EQ(g.humanCount(), 4);
  g.startMatch(-4);
  CHECK_EQ(g.humanCount(), 0);
}

void testMovementAndWalls() {
  group("movement / diagonal / walls / bounds");
  Game g;
  g.startMatch(4);
  toPlaying(g);
  g.debugClearPaint();
  g.debugTeleport(0, 48000, 27000);
  Input in;
  in.down = true;
  g.setInput(0, in);
  g.stepN(30);
  CHECK_EQ(g.player(0).x, 48000);
  CHECK_EQ(g.player(0).y, 27000 + kWalkStep * 30);
  CHECK_EQ(g.player(0).stunTicks, 0);

  g.debugTeleport(0, 48000, 27000);
  g.debugClearPaint();
  Input diagonal;
  diagonal.right = true;
  diagonal.down = true;
  g.setInput(0, diagonal);
  g.stepN(30);
  CHECK_EQ(g.player(0).x, 48000 + (kWalkStep * 707 / 1000) * 30);
  CHECK_EQ(g.player(0).y, 27000 + (kWalkStep * 707 / 1000) * 30);

  g.setInput(0, Input{});
  g.debugTeleport(0, 11000, 13500);
  g.debugClearPaint();
  Input right;
  right.right = true;
  g.setInput(0, right);
  g.stepN(80);
  CHECK(g.player(0).x <= 13600);
  CHECK(g.player(0).x >= 13300);
  CHECK_EQ(g.player(0).y, 13500);

  g.setInput(0, Input{});
  g.debugTeleport(0, 90000, 27000);
  g.debugClearPaint();
  g.setInput(0, right);
  g.stepN(120);
  CHECK_EQ(g.player(0).x, kArenaWidth - kPlayerRadius);

  g.setInput(0, Input{});
  g.debugTeleport(0, 16000, 27000);
  g.debugClearPaint();
  Input up;
  up.up = true;
  g.setInput(0, up);
  g.stepN(100);
  CHECK(g.player(0).y >= 19400);
  CHECK(g.player(0).y <= 20000);
  CHECK_EQ(g.player(0).x, 16000);
}

void testDash() {
  group("dash / cooldown / facing fallback");
  Game g;
  g.startMatch(4);
  toPlaying(g);
  g.debugClearPaint();
  g.debugTeleport(0, 48000, 27000);
  Input in;
  in.right = true;
  in.dash = true;
  g.setInput(0, in);
  g.step();
  CHECK_EQ(g.player(0).x, 48000 + kDashStep);
  CHECK_EQ(g.player(0).dashTicks, kDashTicks - 1);
  CHECK_EQ(g.player(0).dashCooldown, kDashCooldownTicks - 1);
  in.dash = false;
  g.setInput(0, in);
  g.stepN(kDashTicks - 1);
  CHECK_EQ(g.player(0).x, 48000 + kDashStep * kDashTicks);
  CHECK_EQ(g.player(0).dashTicks, 0);
  CHECK_EQ(g.player(0).dashCooldown, kDashCooldownTicks - kDashTicks);
  g.step();
  CHECK_EQ(g.player(0).x, 48000 + kDashStep * kDashTicks + kWalkStep);

  in.dash = true;
  g.setInput(0, in);
  g.step();
  CHECK_EQ(g.player(0).dashTicks, 0);
  CHECK_EQ(g.player(0).x, 48000 + kDashStep * kDashTicks + kWalkStep * 2);

  Game h;
  h.startMatch(4);
  toPlaying(h);
  h.debugClearPaint();
  h.debugTeleport(0, 48000, 27000);
  h.debugSetFacing(0, 1000, 0);
  Input dashOnly;
  dashOnly.dash = true;
  h.setInput(0, dashOnly);
  h.step();
  CHECK_EQ(h.player(0).x, 48000 + kDashStep);
  CHECK_EQ(h.player(0).y, 27000);
}

void testPainting() {
  group("painting / steal / stun / wall exclusion");
  Game g;
  g.startMatch(4);
  toPlaying(g);
  g.debugClearPaint();
  g.debugTeleport(0, 46500, 25500);  // exactly one cell centre
  g.step();
  CHECK_EQ(g.territoryCount(0), 1);

  g.debugClearPaint();
  g.debugTeleport(0, 48000, 27000);  // intersection of four cells
  g.step();
  CHECK_EQ(g.territoryCount(0), 4);

  g.debugClearPaint();
  g.debugTeleport(0, 46500, 25500);
  g.debugSetCell(15, 8, 1);  // centre cell currently owned by SKY
  g.step();
  CHECK_EQ(g.cellOwner(15, 8), 0);

  g.debugClearPaint();
  g.debugTeleport(0, 46500, 25500);
  g.debugSetStun(0, 30);
  g.step();
  CHECK_EQ(g.territoryCount(0), 0);
  CHECK_EQ(g.player(0).stunTicks, 29);
  g.debugSetStun(0, 0);

  g.debugClearPaint();
  g.debugTeleport(0, 46500, 25500);
  g.debugGrantPowerUp(0, PowerUpType::Roller, 100);
  g.step();
  CHECK_EQ(g.territoryCount(0), 5);
  g.debugGrantPowerUp(0, PowerUpType::Roller, 0);

  g.debugClearPaint();
  g.debugTeleport(0, 46500, 25500);
  g.debugSetPlayTicks(kRoundTicks - kFinalRushTicks);
  CHECK(g.finalRush());
  g.step();
  CHECK_EQ(g.territoryCount(0), 5);
  CHECK_EQ(g.player(0).x, 46500);

  g.debugClearPaint();
  g.debugSetPlayTicks(kRoundTicks - kFinalRushTicks - 1);
  g.debugTeleport(0, 46500, 25500);
  CHECK(!g.finalRush());
  g.step();
  CHECK_EQ(g.territoryCount(0), 1);
}

void testBombs() {
  group("bomb / flight / stun / shield / clamp");
  Game g;
  g.startMatch(4);
  toPlaying(g);
  g.debugClearPaint();
  g.debugTeleport(0, 48000, 27000);
  g.debugSetFacing(0, 1000, 0);
  Input bomb;
  bomb.bomb = true;
  g.setInput(0, bomb);
  g.step();
  CHECK_EQ(static_cast<int>(g.bombs().size()), 1);
  CHECK_EQ(g.bombs()[0].targetX, 61000);
  CHECK_EQ(g.bombs()[0].targetY, 27000);
  CHECK_EQ(g.player(0).bombCooldown, kBombCooldownTicks - 1);
  g.setInput(0, Input{});
  g.stepN(kBombFlightTicks - 1);
  CHECK_EQ(static_cast<int>(g.bombs().size()), 1);
  g.step();
  CHECK_EQ(static_cast<int>(g.bombs().size()), 0);
  CHECK_EQ(g.cellOwner(20, 8), 0);  // centre of the blast at (615,255)

  Game h;
  h.startMatch(4);
  toPlaying(h);
  h.debugClearPaint();
  h.debugTeleport(0, 48000, 27000);
  h.debugSetFacing(0, 1000, 0);
  h.debugTeleport(1, 61000, 27000);
  h.setInput(0, bomb);
  h.step();
  h.setInput(0, Input{});
  h.stepN(kBombFlightTicks - 1);
  CHECK_EQ(h.player(1).stunTicks, 0);
  h.step();
  CHECK_EQ(h.player(1).stunTicks, kStunTicks - 1);
  CHECK_EQ(h.player(0).stunTicks, 0);

  Game s;
  s.startMatch(4);
  toPlaying(s);
  s.debugTeleport(0, 61000, 27000);
  s.debugTeleport(1, 48000, 27000);
  s.debugSetFacing(1, 1000, 0);
  s.debugGrantPowerUp(0, PowerUpType::Shield, 100);
  s.setInput(1, bomb);
  s.step();
  s.setInput(1, Input{});
  s.stepN(kBombFlightTicks);
  CHECK_EQ(s.player(0).stunTicks, 0);
  CHECK_EQ(s.player(0).shieldTicks, 0);

  Game c;
  c.startMatch(4);
  toPlaying(c);
  c.debugTeleport(0, 93000, 27000);
  c.debugSetFacing(0, 1000, 0);
  c.setInput(0, bomb);
  c.step();
  CHECK_EQ(c.bombs().size(), static_cast<std::size_t>(1));
  CHECK_EQ(c.bombs()[0].targetX, kArenaWidth - kPlayerRadius);

  Game e;
  e.startMatch(4);
  toPlaying(e);
  e.debugTeleport(0, 48000, 27000);
  e.debugSetFacing(0, 1000, 0);
  e.setInput(0, bomb);
  e.stepN(10);  // hold the edge for ten ticks; fire only once
  CHECK_EQ(static_cast<int>(e.bombs().size()), 1);
  CHECK_EQ(e.player(0).bombCooldown, kBombCooldownTicks - 10);
}

void testHazards() {
  group("hazard warning / blast erase / stun / shield");
  Game g;
  g.startMatch(4);
  toPlaying(g);
  g.stepN(810);
  CHECK_EQ(g.playTicks(), 810);
  CHECK(!g.hazardWarning(0));
  g.step();
  CHECK(g.hazardWarning(0));
  CHECK_EQ(g.playTicks(), 811);
  g.stepN(89);
  CHECK_EQ(g.playTicks(), 900);
  CHECK(g.hazardWarning(0));

  g.debugTeleport(0, 10000, 10000);
  g.debugSetCell(16, 9, 1);
  CHECK_EQ(g.cellOwner(16, 9), 1);
  g.step();
  CHECK_EQ(g.cellOwner(16, 9), -1);
  CHECK(!g.hazardWarning(0));

  Game s;
  s.startMatch(4);
  toPlaying(s);
  s.stepN(900);
  s.debugTeleport(1, 48000, 27000);
  s.step();
  CHECK_EQ(s.player(1).stunTicks, kHazardStunTicks - 1);

  Game sh;
  sh.startMatch(4);
  toPlaying(sh);
  sh.stepN(900);
  sh.debugTeleport(1, 48000, 27000);
  sh.debugGrantPowerUp(1, PowerUpType::Shield, 100);
  sh.step();
  CHECK_EQ(sh.player(1).stunTicks, 0);
  CHECK_EQ(sh.player(1).shieldTicks, 0);
}

void testPowerUps() {
  group("power-up schedule / pickup / effects");
  Game g;
  g.startMatch(4);
  toPlaying(g);
  g.debugTeleport(0, 10000, 10000);
  g.stepN(480);
  CHECK_EQ(g.playTicks(), 480);
  CHECK(!g.powerUps()[0].active);
  g.step();
  CHECK_EQ(g.playTicks(), 481);
  CHECK(g.powerUps()[0].active);
  CHECK(g.powerUps()[0].type == PowerUpType::Speed);

  Game p;
  p.startMatch(4);
  toPlaying(p);
  p.debugTeleport(0, 48000, 9000);
  p.stepN(480);
  p.step();
  CHECK(!p.powerUps()[0].active);
  CHECK_EQ(p.player(0).speedTicks, kSpeedEffectTicks);
  Input down;
  down.down = true;
  p.setInput(0, down);
  p.stepN(30);
  CHECK_EQ(p.player(0).x, 48000);
  CHECK_EQ(p.player(0).y, 9000 + kSpeedStep * 30);

  Game r;
  r.startMatch(4);
  toPlaying(r);
  r.debugTeleport(0, 9000, 27000);
  r.stepN(960);
  r.step();
  CHECK(!r.powerUps()[1].active);
  CHECK_EQ(r.player(0).rollerTicks, kRollerEffectTicks);
  r.setInput(0, Input{});
  r.debugTeleport(0, 46500, 25500);
  r.debugClearPaint();
  r.step();
  CHECK_EQ(r.territoryCount(0), 5);

  Game sh;
  sh.startMatch(4);
  toPlaying(sh);
  sh.stepN(1440);
  sh.debugTeleport(0, 87000, 27000);
  sh.step();
  CHECK(!sh.powerUps()[2].active);
  CHECK_EQ(sh.player(0).shieldTicks, kShieldEffectTicks);
  CHECK(sh.powerUps()[2].type == PowerUpType::Shield);
}

void testStunTiming() {
  group("stun timer / movement lock");
  Game g;
  g.startMatch(4);
  toPlaying(g);
  g.debugClearPaint();
  g.debugTeleport(0, 48000, 27000);
  g.debugSetStun(0, 30);
  Input down;
  down.down = true;
  g.setInput(0, down);
  g.stepN(10);
  CHECK_EQ(g.player(0).x, 48000);
  CHECK_EQ(g.player(0).y, 27000);
  CHECK_EQ(g.player(0).stunTicks, 20);
  CHECK_EQ(g.territoryCount(0), 0);
  g.stepN(20);
  CHECK_EQ(g.player(0).stunTicks, 0);
  CHECK_EQ(g.player(0).y, 27000);
  g.step();
  CHECK_EQ(g.player(0).y, 27000 + kWalkStep);
}

void testAIAndFairness() {
  group("AI seats / human seats / clamp");
  Game g;
  g.startMatch(1);
  toPlaying(g);
  CHECK(g.player(0).human);
  CHECK(!g.player(1).human);
  CHECK(!g.player(2).human);
  CHECK(!g.player(3).human);
  g.stepN(10);
  CHECK_EQ(g.player(0).x, kSpawns[0][0]);
  CHECK_EQ(g.player(0).y, kSpawns[0][1]);
  bool moved = false;
  for (int i = 1; i < kPlayers; ++i) {
    if (g.player(i).x != kSpawns[i][0] || g.player(i).y != kSpawns[i][1]) moved = true;
  }
  CHECK(moved);

  Game b;
  b.startMatch(0);
  toPlaying(b);
  b.stepN(10);
  for (int i = 0; i < kPlayers; ++i) {
    CHECK(!b.player(i).human);
    CHECK(b.player(i).x != kSpawns[i][0] || b.player(i).y != kSpawns[i][1]);
  }
}

void testRoundFlowAndTieBreak() {
  group("three-round flow / scores / last-round tie-break");
  Game g;
  g.startMatch(4);
  toPlaying(g);
  g.stepN(kRoundTicks);
  CHECK(g.phase() == Phase::RoundResult);
  CHECK_EQ(g.round(), 0);
  CHECK_EQ(g.roundScore(0), 4);
  CHECK_EQ(g.roundScore(1), 4);
  CHECK_EQ(g.roundScore(2), 4);
  CHECK_EQ(g.roundScore(3), 4);
  CHECK_EQ(g.totalScore(0), 4);
  g.stepN(kRoundResultTicks);
  CHECK(g.phase() == Phase::Countdown);
  CHECK_EQ(g.round(), 1);
  CHECK_EQ(g.totalScore(0), 4);
  CHECK_EQ(g.territoryCount(0), 0);
  toPlaying(g);
  g.stepN(10);
  g.debugSetCell(16, 16, 1);  // a safe neutral cell far from all spawns and vents
  g.stepN(kRoundTicks - 10);
  CHECK(g.phase() == Phase::RoundResult);
  CHECK_EQ(g.roundScore(1), 5);
  CHECK_EQ(g.roundScore(0), 4);
  CHECK_EQ(g.totalScore(1), 9);
  g.stepN(kRoundResultTicks);
  CHECK(g.phase() == Phase::Countdown);
  CHECK_EQ(g.round(), 2);
  toPlaying(g);
  g.stepN(10);
  g.debugSetCell(16, 16, 0);
  g.stepN(kRoundTicks - 10);
  CHECK(g.phase() == Phase::RoundResult);
  CHECK_EQ(g.roundScore(0), 5);
  CHECK_EQ(g.roundScore(1), 4);
  CHECK_EQ(g.totalScore(0), 13);
  CHECK_EQ(g.totalScore(1), 13);
  g.stepN(kRoundResultTicks);
  CHECK(g.phase() == Phase::MatchEnd);
  CHECK_EQ(g.winner(), 0);
  CHECK_EQ(g.totalScore(0), 13);
  CHECK_EQ(g.totalScore(1), 13);

  int guard = 0;
  const std::uint64_t before = g.hash();
  g.stepN(10);
  CHECK_EQ(static_cast<int>(g.hash() == before), 1);
  CHECK(g.phase() == Phase::MatchEnd);
  CHECK(guard == 0);

  g.startMatch(4);
  CHECK(g.phase() == Phase::Countdown);
  CHECK_EQ(g.totalScore(0), 0);
  CHECK_EQ(g.territoryCount(0), 0);
}

void testFullBotMatchAndDeterminism() {
  group("full bot match / determinism / state digest");
  Game a;
  a.startMatch(0);
  int steps = 0;
  while (a.phase() != Phase::MatchEnd && steps < 12000) {
    a.step();
    ++steps;
  }
  CHECK_EQ(steps, 9180);
  CHECK(a.phase() == Phase::MatchEnd);
  for (int color = 0; color < kPlayers; ++color) {
    CHECK(a.totalScore(color) > 0);
    CHECK(a.totalScore(color) <= kRounds * kPaintableCellCount);
  }
  int sum = 0;
  for (int color = 0; color < kPlayers; ++color) sum += a.totalScore(color);
  CHECK(sum <= kRounds * kPaintableCellCount);
  CHECK(a.winner() >= -1 && a.winner() < kPlayers);
  const std::uint64_t digest = a.hash();

  Game b;
  b.startMatch(0);
  steps = 0;
  while (b.phase() != Phase::MatchEnd && steps < 12000) {
    b.step();
    ++steps;
  }
  CHECK_EQ(steps, 9180);
  CHECK_EQ(static_cast<unsigned long long>(b.hash()),
           static_cast<unsigned long long>(digest));
  for (int color = 0; color < kPlayers; ++color) {
    CHECK_EQ(b.totalScore(color), a.totalScore(color));
  }
  CHECK_EQ(b.winner(), a.winner());
  std::printf("  FULL_MATCH steps=%d winner=%s total=[%d,%d,%d,%d] hash=%llu\n",
              steps, roundWinnerName(a.winner()), a.totalScore(0), a.totalScore(1),
              a.totalScore(2), a.totalScore(3),
              static_cast<unsigned long long>(digest));
}

void testEdgeCases() {
  group("edge cases / invalid hooks / reset");
  Game g;
  g.startMatch(4);
  toPlaying(g);
  g.setInput(-1, Input{});
  g.setInput(4, Input{});
  g.setInput(0, Input{});
  g.debugTeleport(-1, 0, 0);
  g.debugSetFacing(4, 0, 0);
  g.debugGrantPowerUp(-1, PowerUpType::Speed, 10);
  g.debugSetStun(4, 10);
  g.debugSetCooldowns(-1, 0, 0);
  g.debugSetCell(-1, 0, 1);
  g.debugSetCell(0, 0, 1);
  CHECK(g.phase() == Phase::Playing);
  CHECK_EQ(g.playTicks(), 0);

  g.debugSetPlayTicks(-10);
  CHECK_EQ(g.playTicks(), 0);
  g.debugSetPlayTicks(999999);
  CHECK_EQ(g.playTicks(), kRoundTicks - 1);
  g.debugSetStun(0, -5);
  CHECK_EQ(g.player(0).stunTicks, 0);

  Game h;
  h.startMatch(4);
  toPlaying(h);
  h.stepN(123);
  h.startMatch(4);
  CHECK(h.phase() == Phase::Countdown);
  CHECK_EQ(h.playTicks(), 0);
  CHECK_EQ(h.totalScore(0), 0);
  CHECK_EQ(h.territoryCount(0), 0);
}

}  // namespace

int main() {
  std::printf("CHROMA CLASH native rule tests (C++17, 60 Hz integer simulation)\n");
  testGeometryAndTitle();
  testCountdownAndSpawns();
  testMovementAndWalls();
  testDash();
  testPainting();
  testBombs();
  testHazards();
  testPowerUps();
  testStunTiming();
  testAIAndFairness();
  testRoundFlowAndTieBreak();
  testFullBotMatchAndDeterminism();
  testEdgeCases();

  std::printf("\nRESULT: %d checks, %d failed, %d total groups\n",
              gChecks, gFails, 13);
  if (gFails == 0) std::printf("STATUS: PASS\n");
  return gFails == 0 ? 0 : 1;
}
