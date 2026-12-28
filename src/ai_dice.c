/* ai_dice.c - xorshift in 16 bits: the same numbers from every compiler. */
#include "ai.h"

ai_byte ai_dice(ai_word *seed, ai_byte n) {
  ai_word s = *seed;
  s ^= s << 7 & 0xffff;
  s ^= s >> 9;
  s ^= s << 8 & 0xffff;
  *seed = s;
  return (ai_byte)((s & 255) * n >> 8);
}
