/* test.c - what each part promises, shown on something small enough to see.
 *
 * Each test is named for its promise, and says the name when it is done. index.html shows
 * them so, with the code. They run on this computer, on an emulated C64 and in the page,
 * and must come out the same everywhere: the last test sees to that. */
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
/* The goal is G; the numbers are what the map must say there. X is a room without a
 * door. */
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

/* ── aiming ── */

static void the_way_to_something_goes_round_like_a_clock_from_the_right(void) {
  ai_byte way = 0, last;
  ai_int i;
  CHECK(ai_way(9, 0) == 0 && ai_way(9, 9) == 32 && ai_way(0, 9) == 64);
  CHECK(ai_way(-9, 0) == 128 && ai_way(-9, -9) == 160 && ai_way(0, -9) == 192);
  CHECK(ai_way(0, 0) == 0);
  /* and as far off as can be */
  CHECK(ai_way(32767, 32767) == 32 && ai_way(-32767 - 1, 0) == 128);
  for (i = 0; i <= 200; ++i) { /* never back, and never far on */
    last = way, way = ai_way(200 - i, i);
    CHECK(way >= last && way <= last + 2);
  }
}

/* ── steering ── */

/* Here a game is how far each of five ways is clear. */
static ai_byte looks;
static ai_byte clear_for(ai_byte way, void *clear) {
  ++looks;
  return ((const ai_byte *)clear)[way];
}
static ai_byte steer(const ai_byte *clear, ai_byte want, ai_byte enough) {
  looks = 0;
  return ai_steer(5, want, enough, clear_for, (void *)clear);
}

static void it_goes_where_it_wants_when_that_is_clear_enough(void) {
  static const ai_byte clear[5] = {9, 40, 20, 30, 9};
  CHECK(steer(clear, 2, 20) == 2 && looks == 1); /* and looks nowhere else */
  CHECK(steer(clear, 4, 20) == 3 && looks == 2); /* the nearest way that is */
  CHECK(steer(clear, 0, 20) == 1 && looks == 2);
}

static void between_two_ways_as_near_it_takes_the_clearer(void) {
  static const ai_byte clear[5] = {9, 40, 5, 30, 9}, other[5] = {9, 30, 5, 40, 9};
  CHECK(steer(clear, 2, 20) == 1);
  CHECK(steer(other, 2, 20) == 3);
}

static void with_no_way_clear_enough_it_takes_the_clearest(void) {
  static const ai_byte clear[5] = {9, 2, 1, 8, 3}, shut[5] = {0, 0, 0, 0, 0};
  CHECK(steer(clear, 4, 20) == 0 && looks == 5);
  CHECK(steer(shut, 3, 20) == 3); /* it has to go somewhere */
}

/* ── plans ── */

/* A walk of ten cells: a coin lies at the end, a pit in the middle, and only a jump gets
 * over it.
 *      0 . . . pit . . . . coin */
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

/* Someone who always kicks, and then only ever boxes. */
static void a_habit_shows_after_a_few_times_and_fades_when_it_is_dropped(void) {
  enum { PUNCH, KICK, THROW };
  ai_byte habits[3] = {0, 0, 0}, i;
  for (i = 0; i < 5; ++i) ai_notice(habits, 3, KICK);
  CHECK(habits[KICK] == 122 && habits[PUNCH] == 0);
  for (i = 0; i < 40; ++i) ai_notice(habits, 3, PUNCH);
  CHECK(habits[PUNCH] == 248 && habits[KICK] == 0 && habits[THROW] == 0);
  for (i = 0; i < 40; ++i) ai_notice(habits, 3, i & 1 ? PUNCH : THROW);
  CHECK(habits[PUNCH] + habits[THROW] > 240 && habits[THROW] > 110);
}

static void things_are_drawn_as_often_as_they_weigh(void) {
  static const ai_byte weights[4] = {60, 0, 30, 10}, nothing[2] = {0, 0};
  int drawn[4] = {0, 0, 0, 0}, roll;
  for (roll = 0; roll < 256; ++roll) ++drawn[ai_draw(weights, 4, (ai_byte)roll)];
  CHECK(drawn[0] == 154 && drawn[1] == 0); /* of 256 */
  CHECK(drawn[2] == 77 && drawn[3] == 25);
  CHECK(ai_draw(nothing, 2, 200) == 1); /* the last, when none weighs anything */
}

/* ── tuning ── */

/* A game that goes best with 7, 2 and 5, where the first two only help together, and luck
 * counts as much as they do. */
static ai_byte noisy(const ai_byte *v, ai_word *seed) {
  return (v[0] == 7 && v[1] == 2 ? 100 : 0) + (v[2] == 5 ? 50 : 0) + ai_dice(seed, 101);
}
static AiSeen seen[10 + 5 + 8 + 10 * 5 + 10 * 8 + 5 * 8];
static AiTune tune = {3, {10, 5, 8}, 80, 11, {0}, seen, 0, 0};

static void tuning_finds_the_numbers_that_work_in_a_noisy_game(void) {
  ai_word seed = 9;
  ai_tune_clear(&tune);
  while (tune.games < 200) /* there are 400 settings, and one game of each says little */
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
  CHECK(t.games == 1 && few[0].n == 1);
  CHECK(t.now[0] == 1); /* the other value may go better still */
}

/* ── every machine ── */

/* Where the dice stand after all of the above says that every throw was the same, and the
 * mean of all games that every choice was. */
static void a_c64_thinks_exactly_as_any_other_machine(void) {
  ai_word all = 0;
  ai_int i;
  for (i = 0; i < 200; ++i)
    all = all * 31 + ai_way(i * 80 - 8000, i * 40 - 4000);
  CHECK(all == 46707u);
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
  PROMISE(the_way_to_something_goes_round_like_a_clock_from_the_right);
  PROMISE(it_goes_where_it_wants_when_that_is_clear_enough);
  PROMISE(between_two_ways_as_near_it_takes_the_clearer);
  PROMISE(with_no_way_clear_enough_it_takes_the_clearest);
  PROMISE(a_planner_that_knows_nothing_of_the_game_gets_over_the_pit_to_the_coin);
  PROMISE(when_nothing_matters_the_best_and_the_worst_plan_are_alike);
  PROMISE(a_fighter_learns_which_trick_works_and_unlearns_it_when_it_stops_working);
  PROMISE(what_always_pays_ends_at_the_top_and_what_never_does_at_nothing);
  PROMISE(a_habit_shows_after_a_few_times_and_fades_when_it_is_dropped);
  PROMISE(things_are_drawn_as_often_as_they_weigh);
  PROMISE(tuning_finds_the_numbers_that_work_in_a_noisy_game);
  PROMISE(what_was_tuned_before_can_be_forgotten);
  PROMISE(a_good_first_game_does_not_end_the_search);
  PROMISE(a_c64_thinks_exactly_as_any_other_machine);
#ifdef __C64__
  *(ai_byte *)0xD7FF = faults != 0; /* VICE's -debugcart ends with this as its answer */
#endif
  return faults != 0;
}
