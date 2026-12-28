/* ai_tune.c - the N-Tuple Bandit Evolutionary Algorithm (Lucas, Liu & Perez-Liebana 2018, arxiv.org/abs/1802.05991): games are noisy
 * and take long, so what one game says about each value, and each pair of values, is remembered for all that share it. */
#include "ai.h"

#define NEAR 50 /* changes looked at before each game */

static ai_word root(unsigned long x) {
  ai_word r = 0, bit;
  for (bit = 1024; bit; bit >>= 1)
    if ((unsigned long)(r + bit) * (r + bit) <= x) r += bit;
  return r;
}

static void copy(ai_byte *to, const ai_byte *from) {
  ai_byte a;
  for (a = 0; a < AI_DIMS; ++a) to[a] = from[a];
}

/* What is known of number a's value, or of a's and b's together; `at` goes on to the next two. */
static AiSeen *known(const AiTune *t, const ai_byte *v, ai_byte a, ai_byte b, AiSeen **at) {
  AiSeen *here = *at;
  if (a == b) {
    *at += t->sizes[a];
    return here + v[a];
  }
  *at += (ai_word)t->sizes[a] * t->sizes[b];
  return here + (ai_word)v[a] * t->sizes[b] + v[b];
}

/* What these values promise: the scores of all they are made of, and more for what is seldom seen. */
static long promise(const AiTune *t, const ai_byte *v, ai_word curious) {
  AiSeen *at = t->seen;
  long sum = 0;
  ai_word rare = 0;
  ai_byte a, b;
  for (a = 0; a < t->dims; ++a)
    for (b = a; b < t->dims; ++b) {
      const AiSeen *s = known(t, v, a, b, &at);
      sum += s->n ? s->mean : t->mean; /* never seen: as good as any, or one good game would end the search */
      rare += s->rare;
    }
  return sum + (long)curious * rare / 128;
}

/* From `now`, the best of many changes: another value for one of the numbers, now and then for more of them. */
static long look_around(AiTune *t, ai_word curious) {
  ai_byte from[AI_DIMS], to[AI_DIMS], i, a, one;
  long is, most = -1;
  copy(from, t->now);
  for (i = 0; i < NEAR; ++i) {
    copy(to, from);
    one = ai_dice(&t->seed, t->dims);
    for (a = 0; a < t->dims; ++a)
      if (a == one || !ai_dice(&t->seed, t->dims)) to[a] = ai_dice(&t->seed, t->sizes[a]);
    is = promise(t, to, curious);
    if (is > most) most = is, copy(t->now, to);
  }
  return most;
}

void ai_tune_clear(AiTune *t) {
  AiSeen *at = t->seen, *s;
  ai_byte a, b;
  t->games = t->mean = 0;
  for (a = 0; a < t->dims; ++a)
    for (b = a; b < t->dims; ++b) known(t, t->now, a, b, &at);
  for (s = t->seen; s < at; ++s) s->n = s->mean = 0, s->rare = 1448;
}

void ai_tune_learn(AiTune *t, ai_byte score) {
  AiSeen *at = t->seen, *s;
  ai_byte a, b;
  ai_word bits = 0, n;
  for (a = 0; a < t->dims; ++a)
    for (b = a; b < t->dims; ++b) {
      s = known(t, t->now, a, b, &at);
      ++s->n;
      s->mean += (score * 128L - s->mean) / (long)s->n;
      s->rare = root(2097152UL / (2UL * s->n + 1));
    }
  ++t->games;
  t->mean += (score * 128L - t->mean) / (long)t->games;
  /* The more games, the more a gap in what is known matters: the root of their logarithm. */
  for (n = t->games; n; n >>= 1) bits += 256;
  look_around(t, t->curious * root(bits));
}

void ai_tune_best(AiTune *t) {
  ai_byte best[AI_DIMS], i;
  long is, most = -1;
  for (i = 0; i < NEAR; ++i) {
    is = look_around(t, 0); /* nothing for being new */
    if (is > most) most = is, copy(best, t->now);
  }
  copy(t->now, best);
}
#undef NEAR
