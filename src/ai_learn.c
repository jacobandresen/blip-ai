/* ai_learn.c - the simplest learning there is: a running mean for each choice (a bandit). */
#include "ai.h"

void ai_learn(ai_byte *value, ai_byte reward) {
  if (reward > *value)
    *value += (reward - *value + 7) >> 3;
  else
    *value -= (*value - reward + 7) >> 3;
}

ai_byte ai_pick(const ai_byte *values, ai_byte n, ai_byte curious, ai_word *seed) {
  ai_byte i, best = 0;
  if (ai_dice(seed, 255) < curious) return ai_dice(seed, n);
  for (i = 1; i < n; ++i)
    if (values[i] > values[best]) best = i;
  return best;
}
