# BUGFIX — fixes and ported features

A running log of defects fixed in this fork and of features/fixes taken from other
forks. Entries are grouped by **origin**, so it stays clear what we changed ourselves
and what we inherited:

- **base** — a defect in Croteam's Serious Engine 1 sources (our baseline).
- **fork (tx00100xt/SeriousSamClassic)** — a defect in, or a change made to, the SDL2
  port we forked (`tx00100xt/SeriousSamClassic`, GPLv2 SE 1.10).
- **other forks** — a fix or feature taken from a third-party fork (see
  [`CORPUS.md`](CORPUS.md) / [`GAMES.md`](GAMES.md) for the catalogue). Never copy
  third-party *native mod* code — port the idea, write the code here.

Status vocabulary: **open** (known defect, unfixed) → **fixed** (landed in the tree,
gates green, not yet confirmed in a real run) → **verified** (confirmed in a real run)
→ **ported** (taken from another fork, kept here for provenance).

---

## Fixed

### Older Modeler mapping files lost everything after the mapping
- **origin:** base
- **area:** `Sources/Engine/Models/EditModel.cpp` (`LoadMapping_t`)
- **status:** fixed

**Symptom.** Making a model whose `.map` came from an older Modeler (TFE's
`Help/Modeler` tutorials: HeadMan, its projectiles, the 3DS Max import box) failed
with "Not enough memory!" or lost its attachments, sounds and collision boxes.
**Cause.** Those files keep each mip's surfaces whole, in `MIPM` chunks; 1.10 reads
only the newer `MIPS` (the settings), so it read the first `MIPM` as the sound count.
**Fix.** `MIPM` chunks are read with the file version's surface layout, and their
settings (shading, translucency, flags, colours) applied as `MIPS` ones are; the old
placement fields have no use in 1.10. TFE's HeadMan now gets the 5 attachments and 2
collision boxes TSE's re-saved copy has (`editor-Modeler-headman-tfe`).

### Every SKA model (.smc) failed to parse on GCC builds
- **origin:** fork (tx00100xt/SeriousSamClassic)
- **area:** `Sources/Engine/Ska/smcPars.y`, `smcScan.l`
- **status:** fixed

**Symptom.** Parsing any `.smc` crashed in `CTString(NULL)` on its first string
(`NAME "..."`). **Cause.** For GCC the port renamed the parser's functions
(`engine_ska_yyparse`, ...) but not `yylval`: the scanner stored each token's value
in its own `engine_ska_yylval` while the parser read bison's `yylval`, so every
string was NULL. The game never loads an `.smc`, so only SeriousSkaStudio met it.
**Fix.** The parser defines `yylval` as `engine_ska_yylval`, the one the scanner
fills. Also: `Matrix12ToQVect`, declared `ENGINE_API` in `Ska/Render.h`, was defined
`inline` and so never exported; it is an ordinary function now.

### A video mode set from a startup script aborted the game
- **origin:** ours (Lua menus)
- **area:** `Sources/SeriousSam/Menu.cpp` (`ReInitializeMenus`)
- **status:** fixed

**Symptom.** `+script` with `ApplyVideoMode();` ended in `terminate called after
throwing an instance of 'char const*'`. **Cause.** Startup scripts run before
`InitializeMenus`, and the mode change re-initialises the menus; the Lua menus then
ran before their bindings existed (`main.lua: attempt to index global 'actions'`),
and `ReInitializeMenus` had no handler for the error. **Fix.** It does nothing until
the menus exist (`InitializeMenus` lays them out for the new mode), and reports a
failure as a `FatalError` like `InitializeMenus`.

### TSE serious pack fell through into the sniper-bullets case
- **origin:** base
- **area:** `Sources/Entities/Sam1/TSE/PlayerWeapons.es` (`ReceiveAmmo`)
- **status:** fixed

**Symptom.** Picking up the legacy TSE serious pack (`AIT_SERIOUSPACK`) added the
full-ammo amounts, then ran the sniper-bullets case: it added sniper bullets, showed
"Sniper bullets", and when sniper bullets were already full it refused the pickup
after the ammo had been given, so the pack could be collected again. "All Ammo" was
never shown. **Fix.** The `case` had no `break`; ammo pickups now come from
`ammo.lua`, where the pack gives its list and nothing else.

### SDL mouse-wheel buttons toggled instead of producing one edge per notch
- **origin:** fork (SDL2 port)
- **area:** `Sources/Engine/Base/SDL/SDLInput.cpp`
- **status:** fixed (awaiting in-game verification)

**Symptom.** In *Options → Controls*, the first control row the user touched bound
`Mouse Wheel Down` — the wheel they had just used to scroll the list. Later rows were
fine.

**Cause.** Two defects in the same wheel path (`SDLInput.cpp`):

1. The accumulated wheel delta `_iMouseZ` is metered out at one notch
   (`MOUSE_SCROLL_INTERVAL` = 120) **per frame** in `GetInput()`, but only the
   *non-sticky* branch drained it — the branch that clears the button left the
   accumulator untouched.
2. Nothing capped the backlog, so a scroll burst queued many notches at once.

Together these meant the wheel button kept alternating `0xFF`/`0x00` every other
frame — and `fMouseRelZ` received the entire backlog as one zoom jump — until the
residue coincidentally ran out. A press *edge* therefore appeared at an arbitrary
later moment, long after the actual scrolling. Anything sampling button edges (the
rebinding capture loop) latches onto it; scrolling to the end of the list and
keeping scrolling maximises the backlog, which is why only the *first* row the user
touched misbehaved.

**Fix.** Drain one notch per frame in both branches (each notch now yields exactly
one pressed frame), and clamp the pending accumulator to one notch per direction at
event time so a burst cannot build a backlog in the first place.

### `CInput::EnableInput()` wiped the SDL key latch
- **origin:** fork (SDL2 port)
- **area:** `Sources/Engine/Base/SDL/SDLInput.cpp`
- **status:** fixed (awaiting in-game verification)

`EnableInput()` did `memset(_abKeysPressed, 0, …)`, so any key or mouse button held
*across* an input enable/disable transition read as **released** until the next event
arrived — and key-repeat is not guaranteed to supply one. This is what broke the
controls-menu rebinding guard below.

**Fix.** Resync the latch from the live device state instead of clearing it:
`SDL_GetKeyboardState()` walked through `_akcKeys` (same scancode mapping the event
path uses) plus `SDL_GetMouseState()` for the five mouse buttons, bounds-checked
against `_abKeysPressed`. The SDL-button-number → engine-id mapping was factored out
of `sdl_event_handler()` into `sdl_mouse_button_kid()` so the event path and the
resync cannot drift apart.

**Note.** The press-edge fix below is kept as well: it is correct regardless of what
the latch says, which matters because events *can* still be lost (mouse warp on mode
change). The two are complementary — one makes the state accurate, the other makes the
consumer robust.

### SDL input state is event-latched, so "wait for release" guards race
- **origin:** base (the guard) + fork (the latch that breaks it)
- **area:** `Sources/Engine/Base/SDL/SDLInput.cpp`, `Sources/SeriousSam/MenuGadgets.cpp`
- **status:** fixed (awaiting in-game verification)

**Symptom.** In *Options → Controls*, clicking a control row to rebind it instantly
bound `Mouse Button 1` instead of waiting for the next key/button. Rebinding via
Enter behaved the same way.

**Cause.** The Windows backend polls DirectInput for button state, so
`CMGKeyDefinition::Think()`'s guard ("stay in `RELEASE_RETURN_WAITING` until the
activating `KID_ENTER`/`KID_MOUSE1` reads *released*") was reliable. The SDL backend
instead *latches* state from events into `_abKeysPressed`
(`SDLInput.cpp:275`), and `CInput::EnableInput()` **wipes that latch**
(`SDLInput.cpp:670`). Enabling input is exactly what happens when key-definition
starts (`UpdateInputEnabledState()` enables input because `_bDefiningKey` is set), so
the latch was cleared mid-gesture: the guard saw "button up", advanced to
`PRESS_KEY_WAITING`, and the still-physically-held button was captured as the binding.

**Fix.** `CMGKeyDefinition::Think()` now accepts only a *press edge* — a button that
was up in the previous frame and is down now. The snapshot is seeded when the wait
begins, so whatever is held at that moment (the activating press) can never define
itself. This is latch-agnostic and also covers any other enable/lost-event ordering.
`KID_TILDE` skipping, Escape-to-unbind and keyboard activation are unchanged.

**Lesson.** `GetButtonState()` is *held* state, not an edge, and on SDL it is derived
from a resettable latch. Any "wait for the button to come up" or "did it just get
pressed" logic must compare consecutive frames; do not read a single frame.

---

## Verified

_(none yet — move entries here once reproduced and confirmed in a real run.)_

## Ported from other forks

_(nothing taken from third-party forks yet — see `CORPUS.md` for what exists to take
from.)_
