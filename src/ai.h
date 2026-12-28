/* blip-ai 1.0.0 (MIT) - thinking for small games, in C that a C64 can run (cc65). Every game has these files unaltered: change them
 * in the blip-ai repository, where README.md says what each part is for and test/test.c shows it.
 * Nothing here allocates or keeps anything: the caller owns all memory. No floating point: every machine gives the same answers. */
#ifndef AI_H
#define AI_H

typedef unsigned char ai_byte;   /* 8 bits */
typedef unsigned short ai_word;  /* 16 bits, on every machine */

/* ── dice ── */

/* 0 to n - 1. `seed` (any number but 0) moves on; the same seed gives the same throws on every machine. */
ai_byte ai_dice(ai_word *seed, ai_byte n);

/* ── ways: how far every cell is from the goals, so any number of hunters find theirs with one look each ── */

enum { AI_STAY, AI_UP, AI_RIGHT, AI_DOWN, AI_LEFT };
#define AI_FAR  254 /* no way there, or not found yet */
#define AI_WALL 255

typedef struct {
  ai_word cells;        /* of the field, row by row */
  ai_byte wide;         /* cells in a row */
  const ai_byte *walls; /* a cell each, not 0 where nobody can go; the edge must be wall */
  ai_byte *steps;       /* a cell each: the answer, steps to the nearest goal, AI_FAR or AI_WALL */
  ai_word *queue;       /* a cell each: for ai_map_flood */
  ai_word next, end;
} AiMap;

/* Forget the goals. */
void ai_map_clear(AiMap *m);
/* Somewhere to go to. */
void ai_map_goal(AiMap *m, ai_word cell);
/* Work out up to `cells` cells; 1 when all are done. A slow machine does a few each frame. */
ai_byte ai_map_flood(AiMap *m, ai_word cells);
/* The step from a cell toward the nearest goal, and the step away from it. */
ai_byte ai_map_to(const AiMap *m, ai_word cell);
ai_byte ai_map_from(const AiMap *m, ai_word cell);

/* ── plans: a player for any game that can be tried out ── */

#define AI_PLAN 16 /* the most moves ahead */

/* What the game is worth after these moves, played on a copy of it. */
typedef long (*AiWorth)(const ai_byte *plan, ai_byte length, void *game);

typedef struct {
  ai_byte moves;  /* the kinds of move there are, 0 to moves - 1 */
  ai_byte length; /* moves ahead */
  ai_word tries;
  ai_word seed;
  ai_byte plan[AI_PLAN]; /* the best so far; it is kept from one call to the next */
  long most, least;      /* what the best and the worst plan tried were worth: alike when the move does not matter */
} AiPlan;

/* The next move. */
ai_byte ai_plan(AiPlan *p, AiWorth worth, void *game);

/* ── learning while playing ── */

/* Move what a choice is thought to be worth, 0 to 255, an eighth of the way to what it just brought. */
void ai_learn(ai_byte *value, ai_byte reward);
/* The choice worth most, or now and then (`curious` times in 256) any of them. */
ai_byte ai_pick(const ai_byte *values, ai_byte n, ai_byte curious, ai_word *seed);

/* ── tuning: finding good numbers for a game by playing it ── */

#define AI_DIMS 8 /* the most numbers tuned together */

/* What a value, or a pair of values, has scored. */
typedef struct {
  ai_word n, mean, rare; /* games, their mean x 128, and how little is known: 1024 / the root of n + 1/2 */
} AiSeen;

typedef struct {
  ai_byte dims, sizes[AI_DIMS]; /* how many numbers, and how many values each has */
  ai_byte curious;              /* what trying something new is worth, in the score's own unit */
  ai_word seed;
  ai_byte now[AI_DIMS]; /* the values to play with (the place of each in its list); at first, where to begin */
  AiSeen *seen;         /* room for every value, and for every pair of values of two numbers: sizes 3, 4 and 5 want 3+4+5 + 12+15+20 */
  ai_word games, mean;  /* played, and how they went on average, x 128 */
} AiTune;

/* Forget all games. */
void ai_tune_clear(AiTune *t);
/* The game played with `now` went this well, 0 to 255, and another may go otherwise: `now` is then what promises most. */
void ai_tune_learn(AiTune *t, ai_byte score);
/* Make `now` the best there is, by all that is known. */
void ai_tune_best(AiTune *t);

#endif
