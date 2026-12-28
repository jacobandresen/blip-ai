/* ai_plan.c - rolling horizon evolution: change the plan, try it on a copy of the game, keep the better one; play its first move
 * and go on from the rest (Gaina et al. 2020, arxiv.org/abs/2003.12331). */
#include "ai.h"

ai_byte ai_plan(AiPlan *p, AiWorth worth, void *game) {
  ai_byte plan[AI_PLAN], i, from, to, move;
  ai_word n;
  long is;
  for (i = 1; i < p->length; ++i) p->plan[i - 1] = p->plan[i];
  p->plan[p->length - 1] = ai_dice(&p->seed, p->moves);
  p->most = p->least = worth(p->plan, p->length, game);
  for (n = 0; n < p->tries; ++n) {
    /* One move held over a stretch of the plan: first each move there is, from now on; then any, anywhere. */
    move = n < p->moves ? (ai_byte)n : ai_dice(&p->seed, p->moves);
    from = n < p->moves ? 0 : ai_dice(&p->seed, p->length);
    to = from + 1 + ai_dice(&p->seed, p->length - from);
    for (i = 0; i < p->length; ++i) plan[i] = i >= from && i < to ? move : p->plan[i];
    is = worth(plan, p->length, game);
    if (is < p->least) p->least = is;
    if (is <= p->most) continue;
    p->most = is;
    for (i = from; i < to; ++i) p->plan[i] = move;
  }
  return p->plan[0];
}
