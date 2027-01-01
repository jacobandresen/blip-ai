# blip-ai: thinking for small games

A small C library for the opponents in a game, and for players that try a game out. All of it runs on a C64: no floating point, no memory of
its own, and the same answers on every machine.

| Part | For |
|---|---|
| `ai_dice` | luck that can be repeated |
| `ai_map` | monsters that find you round every wall, or run from you |
| `ai_floor` | monsters that walk, jump and leap after you, in a room seen from the side |
| `ai_out`, `ai_share` | monsters that cut you off, together |
| `ai_way`, `ai_turn` | something that shoots or steers toward you |
| `ai_steer` | a driver who gets round what is in the way |
| `ai_plan` | someone who can play a game it knows nothing about |
| `ai_draw`, `ai_notice`, `ai_learn`, `ai_pick` | an opponent with a style of its own, who gets to know you |
| `ai_tune` | the right speed, number or strength for something |

**The manual is [`index.html`](index.html)**, a web page for GitHub Pages: how each part works, what it costs on a C64, what to read about it, and its
promises, tested as you open it. [`src/ai.h`](src/ai.h) is the whole interface.

`make` runs every test. It needs clang with LLVM's tools, cc65 and VICE.

A release is a tag, named by the version in `src/ai.h`, and what a game takes is the tag's `src/`, whole and unaltered, in a folder of its own:

```sh
git archive v2.1.0:src | tar -xm -C mygame/ai
```

The first number changes when a game must change with it. Only what runs on a C64 belongs here, and nothing here knows who uses it.

[MIT](LICENSE).
