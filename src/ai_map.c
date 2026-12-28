/* ai_map.c - distance maps: breadth-first search from the goals (redblobgames.com/pathfinding/tower-defense). */
#include "ai.h"

void ai_map_clear(AiMap *m) {
  const ai_byte *wall = m->walls;
  ai_byte *at = m->steps, *end = at + m->cells;
  while (at != end) *at++ = *wall++ ? AI_WALL : AI_FAR;
  m->next = m->end = 0;
}

void ai_map_goal(AiMap *m, ai_word cell) {
  m->steps[cell] = 0;
  m->queue[m->end++] = cell;
}

/* (Pointers, not indexes: a 6502 does this in half the time.) */
ai_byte ai_map_flood(AiMap *m, ai_word cells) {
  ai_byte *base = m->steps, *at, steps, wide = m->wide;
  ai_word *next = m->queue + m->next, *end = m->queue + m->end;
  while (next != end && cells--) {
    at = base + *next++;
    steps = *at + 1;
    if (steps == AI_FAR) continue; /* as far as a byte can count */
    at -= wide;
    if (*at == AI_FAR) *at = steps, *end++ = (ai_word)(at - base);
    at += wide - 1;
    if (*at == AI_FAR) *at = steps, *end++ = (ai_word)(at - base);
    at += 2;
    if (*at == AI_FAR) *at = steps, *end++ = (ai_word)(at - base);
    at += wide - 1;
    if (*at == AI_FAR) *at = steps, *end++ = (ai_word)(at - base);
  }
  m->next = (ai_word)(next - m->queue);
  m->end = (ai_word)(end - m->queue);
  return next == end;
}

/* The cell next to this one, by AI_UP to AI_LEFT. */
static ai_word beside(const AiMap *m, ai_word cell, ai_byte way) {
  if (way == AI_UP) return cell - m->wide;
  if (way == AI_DOWN) return cell + m->wide;
  return way == AI_RIGHT ? cell + 1 : cell - 1;
}

ai_byte ai_map_to(const AiMap *m, ai_word cell) {
  ai_byte way, steps, least = m->steps[cell], best = AI_STAY;
  for (way = AI_UP; way <= AI_LEFT; ++way) {
    steps = m->steps[beside(m, cell, way)];
    if (steps < least) least = steps, best = way;
  }
  return best;
}

ai_byte ai_map_from(const AiMap *m, ai_word cell) {
  ai_byte way, steps, most = m->steps[cell], best = AI_STAY;
  for (way = AI_UP; way <= AI_LEFT; ++way) {
    steps = m->steps[beside(m, cell, way)];
    if (steps < AI_FAR && steps > most) most = steps, best = way;
  }
  return best;
}
