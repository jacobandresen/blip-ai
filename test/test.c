/* test.c - what each part promises, shown on something small enough to see. It runs here, on an emulated C64, and in index.html. */
#include "ai.h"

int puts(const char *line); /* all it needs of any machine */

static int faults;
#define TEXT(line) #line
#define LINE(line) TEXT(line)
#define CHECK(so) \
  if (!(so)) ++faults, puts("not so, line " LINE(__LINE__) ": " #so)
#define PROMISE(name) name(), puts(#name)

/* ── dice ── */

static void the_same_seed_throws_the_same_and_every_side_comes_up(void) {
  ai_word a = 7, b = 7;
  ai_byte seen[6] = {0}, i, n;
  for (i = 0; i < 100; ++i) {
    n = ai_dice(&a, 6);
    CHECK(n < 6 && n == ai_dice(&b, 6));
    seen[n] = 1;
  }
  for (i = 0; i < 6; ++i) CHECK(seen[i]);
  CHECK(ai_dice(&a, 1) == 0);
}

/* ── ways ── */

#define WIDE 12
#define HIGH 7
/* The goal is G; the numbers are what the map must say there. X is a room without a door. */
static const char field[] = "############"
                            "#G12345#...#"
                            "#1####6#.#.#"
                            "#23456789#.#"
                            "######8###.#"
                            "#X#...9....#"
                            "############";
static ai_byte walls[WIDE * HIGH], steps[WIDE * HIGH];
static ai_word queue[WIDE * HIGH];
static AiMap map;

static ai_word find(char c) {
  ai_word at = 0;
  while (field[at] != c) ++at;
  return at;
}

static void draw_the_map(void) {
  ai_word i;
  map.cells = WIDE * HIGH;
  map.wide = WIDE;
  map.walls = walls;
  map.steps = steps;
  map.queue = queue;
  for (i = 0; i < map.cells; ++i) walls[i] = field[i] == '#';
  ai_map_clear(&map);
}

static void a_map_counts_the_steps_to_the_goal_round_every_wall(void) {
  ai_word i;
  draw_the_map();
  ai_map_goal(&map, find('G'));
  CHECK(ai_map_flood(&map, map.cells));
  for (i = 0; i < map.cells; ++i)
    CHECK(field[i] < '1' || field[i] > '9' || steps[i] == field[i] - '0');
  CHECK(steps[find('X')] == AI_FAR);
}

static void a_hunter_goes_downhill_and_reaches_the_goal(void) {
  static const signed char by[] = {0, -WIDE, 1, WIDE, -1};
  ai_word at = 5 * WIDE + 10, walked = 0, off = steps[at];
  while (at != find('G') && walked < off) at += by[ai_map_to(&map, at)], ++walked;
  CHECK(at == find('G') && walked == off);
  CHECK(ai_map_to(&map, at) == AI_STAY);
}

static void whoever_flees_goes_uphill_and_never_into_a_wall(void) {
  CHECK(ai_map_from(&map, find('G') + 1) == AI_RIGHT);
  CHECK(ai_map_from(&map, find('G') + WIDE) == AI_DOWN);
  CHECK(ai_map_from(&map, find('X')) == AI_STAY);
}

static void with_two_goals_everyone_finds_the_nearer(void) {
  draw_the_map();
  ai_map_goal(&map, find('G'));
  ai_map_goal(&map, 5 * WIDE + 10);
  ai_map_flood(&map, map.cells);
  CHECK(steps[find('G') + 1] == 1 && steps[5 * WIDE + 9] == 1);
  CHECK(ai_map_to(&map, 4 * WIDE + 10) == AI_DOWN);
}

static void a_slow_machine_works_a_map_out_a_few_cells_at_a_time(void) {
  ai_byte whole[WIDE * HIGH], i;
  int frames = 1;
  for (i = 0; i < WIDE * HIGH; ++i) whole[i] = steps[i];
  draw_the_map();
  ai_map_goal(&map, find('G'));
  ai_map_goal(&map, 5 * WIDE + 10);
  while (!ai_map_flood(&map, 8)) ++frames;
  CHECK(frames > 3);
  for (i = 0; i < WIDE * HIGH; ++i) CHECK(whole[i] == steps[i]);
}

/* A corridor of 300 cells: a byte counts to 253, and the rest is as good as no way. */
static void farther_than_a_byte_can_count_is_no_way(void) {
  static ai_byte round[3 * 302], away[3 * 302];
  static ai_word line[3 * 302];
  AiMap m;
  ai_word i;
  m.cells = 3 * 302, m.walls = round, m.steps = away, m.queue = line;
  m.wide = 3;
  for (i = 0; i < m.cells; ++i) round[i] = i % 3 != 1 || i < 3 || i >= 301 * 3;
  ai_map_clear(&m);
  ai_map_goal(&m, 4);
  CHECK(ai_map_flood(&m, m.cells));
  CHECK(away[4 + 3 * 253] == 253 && away[4 + 3 * 255] == AI_FAR);
}

/* ── plans ── */

/* A walk of ten cells: a coin lies at the end, a pit in the middle, and only a jump gets over it.
 *      0 . . . pit . . . . coin                                   */
enum { LEFT, RIGHT, JUMP, WALKS };
typedef struct {
  int at, tried;
} Walk;

static int walk(int at, ai_byte move) {
  at += move == LEFT ? -1 : move == RIGHT ? 1 : 2;
  return at < 0 ? 0 : at > 9 ? 9 : at;
}
static long worth(const ai_byte *plan, ai_byte length, void *game) {
  Walk *w = game;
  int at = w->at;
  ai_byte i;
  ++w->tried;
  for (i = 0; i < length; ++i) {
    at = walk(at, plan[i]);
    if (at == 4) return -100;
    if (at == 9) return 100 - i; /* the sooner the better */
  }
  return at;
}

static AiPlan walker = {WALKS, 8, 30, 3, {0}, 0, 0};
static void a_planner_that_knows_nothing_of_the_game_gets_over_the_pit_to_the_coin(void) {
  Walk w = {0, 0};
  int moves = 0;
  while (w.at != 9 && moves < 20) {
    w.at = walk(w.at, ai_plan(&walker, worth, &w));
    CHECK(w.at != 4);
    ++moves;
  }
  CHECK(w.at == 9 && moves <= 8);
  CHECK(w.tried == moves * 31); /* the old plan, and as many more as it was told to try */
  CHECK(walker.most > walker.least); /* here it mattered what to do */
}

static long all_the_same(const ai_byte *plan, ai_byte length, void *game) {
  return plan[length - 1] < WALKS && !game;
}
static void when_nothing_matters_the_best_and_the_worst_plan_are_alike(void) {
  AiPlan p = {WALKS, AI_PLAN, 10, 1, {0}, 0, 0};
  ai_plan(&p, all_the_same, 0);
  CHECK(p.most == 1 && p.least == 1);
}

/* ── learning ── */

/* An opponent who always falls for the third trick. */
static void a_fighter_learns_which_trick_works_and_unlearns_it_when_it_stops_working(void) {
  ai_byte value[4] = {128, 128, 128, 128}, i, trick, weak = 2, used = 0;
  ai_word seed = 5;
  for (i = 0; i < 200; ++i) {
    if (i == 100) {
      CHECK(used > 60);
      used = 0, weak = 0;
    }
    trick = ai_pick(value, 4, 40, &seed);
    ai_learn(&value[trick], trick == weak ? 255 : 0);
    used += trick == weak;
  }
  CHECK(used > 40);
  CHECK(ai_pick(value, 4, 0, &seed) == 0); /* not curious: always the best */
}

static void what_always_pays_ends_at_the_top_and_what_never_does_at_nothing(void) {
  ai_byte good = 0, bad = 255, i;
  for (i = 0; i < 60; ++i) ai_learn(&good, 255), ai_learn(&bad, 0);
  CHECK(good == 255 && bad == 0);
}

/* ── tuning ── */

/* A game that goes best with 7, 2 and 5, where the first two only help together, and luck counts as much as they do. */
static ai_byte noisy(const ai_byte *v, ai_word *seed) {
  return (v[0] == 7 && v[1] == 2 ? 100 : 0) + (v[2] == 5 ? 50 : 0) + ai_dice(seed, 101);
}
static AiSeen seen[10 + 5 + 8 + 10 * 5 + 10 * 8 + 5 * 8];
static AiTune tune = {3, {10, 5, 8}, 80, 11, {0}, seen, 0, 0};

static void tuning_finds_the_numbers_that_work_in_a_noisy_game(void) {
  ai_word seed = 9;
  ai_tune_clear(&tune);
  while (tune.games < 200) /* half as many as there are ways to choose, and each once would tell little */
    ai_tune_learn(&tune, noisy(tune.now, &seed));
  ai_tune_best(&tune);
  CHECK(tune.now[0] == 7 && tune.now[1] == 2 && tune.now[2] == 5);
}

static void what_was_tuned_before_can_be_forgotten(void) {
  static AiSeen few[2];
  AiTune t = {1, {2}, 10, 1, {0}, few, 0, 0};
  few[0].n = 9;
  ai_tune_clear(&t);
  CHECK(few[0].n == 0);
  CHECK(t.games == 0);
}

static void a_good_first_game_does_not_end_the_search(void) {
  static AiSeen few[2];
  AiTune t = {1, {2}, 10, 1, {0}, few, 0, 0};
  ai_tune_clear(&t);
  ai_tune_learn(&t, 200);
  CHECK(t.games == 1 && few[0].n == 1 && t.now[0] == 1); /* the other value may go better still */
}

/* ── every machine ── */

/* Where the dice stand after all of the above says that every throw was the same, and the mean of all games that every choice was. */
static void a_c64_thinks_exactly_as_any_other_machine(void) {
  CHECK(tune.seed == 63903u && tune.mean == 16729u);
  CHECK(walker.seed == 22749);
}

int main(void) {
  PROMISE(the_same_seed_throws_the_same_and_every_side_comes_up);
  PROMISE(a_map_counts_the_steps_to_the_goal_round_every_wall);
  PROMISE(a_hunter_goes_downhill_and_reaches_the_goal);
  PROMISE(whoever_flees_goes_uphill_and_never_into_a_wall);
  PROMISE(with_two_goals_everyone_finds_the_nearer);
  PROMISE(a_slow_machine_works_a_map_out_a_few_cells_at_a_time);
  PROMISE(farther_than_a_byte_can_count_is_no_way);
  PROMISE(a_planner_that_knows_nothing_of_the_game_gets_over_the_pit_to_the_coin);
  PROMISE(when_nothing_matters_the_best_and_the_worst_plan_are_alike);
  PROMISE(a_fighter_learns_which_trick_works_and_unlearns_it_when_it_stops_working);
  PROMISE(what_always_pays_ends_at_the_top_and_what_never_does_at_nothing);
  PROMISE(tuning_finds_the_numbers_that_work_in_a_noisy_game);
  PROMISE(what_was_tuned_before_can_be_forgotten);
  PROMISE(a_good_first_game_does_not_end_the_search);
  PROMISE(a_c64_thinks_exactly_as_any_other_machine);
#ifdef __C64__
  *(ai_byte *)0xD7FF = faults != 0; /* VICE's -debugcart ends here, with this as its answer */
#endif
  return faults != 0;
}
