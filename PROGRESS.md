# Caro 2.0 - checkpoint history (latest: 06)

The newest section at the end supersedes earlier next-work lists.

Source: checkpoint 01 (original user-uploaded caro.zip, archived Git HEAD cd12418). `git ls-remote` on GitHub failed again: Could not resolve host github.com. Upstream current commit is not verified. Work is on an isolated copy, no GitHub write.

## Implemented and integrated
- Checkpoint 01 foundation: terminal size query, light palette, output flush and visible viewport cursor positioning.
- Console no longer forces dimensions or disables maximize. Windows clear uses visible rows rather than scrolling to buffer origin. New bounded WriteAt reserves the final column, sanitizes text, clips at a conservative UTF-8 boundary. POSIX polling now supports redirected input.
- Dynamic Layout calculates a centered board, left X and right O HUD panels, and status/control lines. It chooses compact cells/rows on smaller screens, shows a clear warning when the board cannot fit, and guards gameplay input until restored. Mark last move with cyan highlight and brackets when room permits; cursor yellow, X red, O blue. Draw only changed cells on movement. Menus and game/result screens detect terminal size changes by polling. Result effect stays inside board and status lines instead of overwriting fixed HUD coordinates. Save/load prompts use separate screens; game redraws after closing them.
- New Game board selection: 7, 9, 11, 13 square; default 13; cancel returns to menu. Existing core minimum/default constants remain for legacy saves and API/tests. Existing >=5 and blockBothEnds rule unchanged. Two-player local still the only active mode. Old save format remains v1.

## Verification (Linux)
- `make -j2 all test-layout`, `./tests`: 503/503 original CHECK assertions, 0 failed; no warnings observed.
- `qa/test_layout.cpp`: 12,636 dimension/board cases, 6,078 fit, 72,952 geometry assertions passed (includes every combination sampled for 7/9/11/12/13 and 30, no overlap, no wrap boundary).
- `python qa/smoke_terminal.py`: PASS against real POSIX PTY with minimal ANSI text model. Menu resize 112x34 -> 80x24; start 13x13; place X; resize to 120x40 then tiny 30x12, reject move while tiny, recover to 80x24, save, return to clean menu, load, exit.
- CMake Release build and both original + layout suites pass.
- Windows Terminal/Console Host GUI, actual maximize/fullscreen and Windows build are NOT verified; no Windows toolchain present. Native line-entry dialogs do not continuously redraw during resizing. PTY smoke tests text, not visual color fidelity. Compact board uses no horizontal separators between rows (intentional for short windows). Small-window screen currently allows Esc to leave.

## Next work (approved only)
1. Expand match setup and state: one/two players, AI 3 levels, no-limit / total / per-player / per-turn timers, time choices, loss/skip, Best of 3/5/7, side swap. Existing Settings blockBothEnds & sound need per-match save persistence. Add EndReason and history/snapshot model with backward compatibility before timer, resignation, agreed draw, undo and replay. Keep original test cases unchanged. Use separate new QA tests and preserve original save validation for legacy files.
2. Integrate timer with PollKey/steady_clock and pause modal, resign/draw confirmation, autosave on exit; verify clock, turn and statistics. Ensure menu, load, retry and dialog transitions reset/recover safely. Add AI, history/replay, series, swap and undo; no hints, mouse, LAN, or features beyond approved list.
3. Final QA, README/CHANGELOG, Windows CMD build instructions, ZIP with original module structure. Do not push upstream. Any partial or Windows limitations must be explicit.

## Continuation
Always take newest verified ZIP from /Caro_2_0 Library or conversation attachment; extract into new scratch directory. Never assume a previous container path persists. Check this file for actual completed work, not the planned schedule. Do not overwrite earlier checkpoints.

# Checkpoint 03 - clock / result controls

Source: verified checkpoint 02, SHA256 recorded in test log. GitHub read-only check again failed DNS. No repository write or access to D: drive.

## Integrated in this checkpoint
- New Game offers four selectable clock modes (no clock, shared match, per player, per turn), preset durations, and per-turn loss/skip choice. Uses steady_clock elapsed milliseconds and PollKey; clock display updates on whole-second changes. Successful moves reset per-turn clock only. Clock freezes while menus, save/load/confirmation/pause screens or too-small window prevent play. Timing precision is millisecond state / ~35ms polling, display rounded up to whole seconds. A delayed polling tick charges at most one skipped turn; scheduler latency is not charged to next player.
- Whole-match expiry is a draw; per-player expiry or per-turn loss awards opponent; per-turn skip switches turn, preserves stone count and tracks skipped turns for valid save/load parity. No timer thread. R asks current player to resign; H asks opponent to agree to draw; P/Esc pauses. Pause N auto-saves as `_autosave.caro` before menu; Y saves named file before menu; Esc/P resumes. Result exits also auto-save with recorded score. EOF tries autosave before exit (cannot prompt on EOF). Result reason shown and no false winning-line effect on timeout/resignation/draw. Score counted once; loaded completed game does not add another score.
- Save v2 retains original body, adds MATCH (blocked-end rule, sound, end reason, X/O skipped counters) and CLOCK (mode, skip flag, limit, X/O/shared remaining milliseconds). Reads v1 with historical default rules and no clock. Rejects malformed extension, impossible clock values and mismatched termination reason; only commits loaded state after validation. Save writes a same-directory temporary file then renames; errors preserve old file. No save format compatibility with old executable for new v2 files; old v1 files remain readable by upgraded game.
- The two-player local mode remains active; AI, history/undo, swap, series and replay not yet integrated. Next work should implement AI plus match settings, then history/event log with skip events (legacy history unknown) and series/swap. Keep v1 and v2 readers when adding further metadata. Avoid resetting timer on invalid move, and do not count completed score twice. For AI, remember that human can be X or O and that an AI should spend its own allotted time; no hint UI.

## Verification checkpoint 03
- All 503 original assertions passed (original test source unchanged), all 72,952 layout assertions across 12,636 cases passed, 288 new clock/storage assertions passed.
- Actual PTY smoke_terminal passed after adapting the navigation to the new timer menu and autosave file. Actual smoke_clock passed both scenarios: countdown, pause, skip and O first stone, cancel/accept resign and draw, save/reload, score once, timeout loss and clock reset.
- GNU Make and CMake Release builds passed on Linux; no warnings in build log. Windows terminal/GUI and Windows rename behavior not executed here. Dialogs freeze timer, but native line input and confirm/pause screens do not reflow on resize yet. Autosave is on normal exits/EOF, not an OS-kill/power-loss recovery guarantee. User-facing final still needs README/CHANGELOG and Windows CMD build instructions.

# Checkpoint 04 - AI mode (latest verified checkpoint)

Continued immediately from checkpoint 03 because clock/controls passed QA. Source remains archived original Git HEAD cd12418 via checkpoints; GitHub DNS failed in this run, latest upstream not verified. Use this ZIP, not older checkpoints, on the next run.

## Implemented and integrated
- New Game: 2-player local or 1-player against computer, three AI levels, select human X or O; X always opens. Human name entry only for PvE. AI player has level label, moves automatically for its own side, including on loading/restarting a game. One human keystroke cannot place for the AI. AI uses normal `placeMove` and original `win_checker`, no hint command.
- Easy: randomized legal nearby candidates (takes direct win); Medium: deterministic immediate win/block then contiguous run + five-cell window heuristic; Hard: ordered candidates, iterative depth 2-4 negamax/alpha-beta with node/deadline budget and fallback to legal heuristic move when interrupted. `chooseAiMove` is read-only on the live state. Search has a 180ms default target and 1,500-node cap; root ranking and one in-progress node may exceed the deadline slightly, so this is not a hard real-time guarantee. Selective beam search is not an optimal solver. No claim of unbeatable AI.
- AI time is charged to active clock; if AI times out before placing, normal timeout/skip handling wins over the proposed move. In PvE, computer accepts draw after human confirmation (casual local game). Resignation applies to human's current turn. AI is single-threaded, no model/API/service calls.
- Save v3 appends `AI difficulty humanSide` to v2; v1 and v2 load as local mode. Validation rejects invalid AI difficulty/side and keeps state unchanged on load failure. All prior controls and clock behavior remain. `GameState` names/scores still map to X/O, not stable participant IDs; later side-swapping needs to swap names/scores and `humanSide` when appropriate.

## Verification checkpoint 04
- GNU Make: all 503 original assertions (test source bytes unchanged), 288 clock/save assertions, 72,952 layout assertions, and 2,385 AI assertions (574 legal self-play moves) passed. Hard search capped at 25ms in self-play QA; max observed 27.071ms in this run. CMake Release: all four suites passed; 2,389 AI assertions and 575 moves (time-budgeted search can differ); max 25.481ms for the 25ms test budget. All 24 combinations (four board sizes, three difficulties, blocked-end on/off) tested, immediate wins/blocks and blocked-end behavior, no source mutation, zero-budget fallback, v1/v2/v3 persistence. This is limited self-play coverage, not proof of optimality.
- Real POSIX PTY: previous layout regression passed; both clock scenarios passed (executed separately because combined command hit runner timeout); AI two scenarios passed (hard computer X opening, human O invalid occupied placement then legitimate move, alternating turns, save/load, resign; medium computer O, human X opens, agreed draw). No Windows build/runtime/actual color validation. All named test counts are CHECK/geometry assertions, not separate test cases.
- No GitHub write, no paid service. Existing 5 modules remain; AI lives in module 02 and is integrated by module 05.

## Remaining approved work (prioritize)
1. History/event log, undo, and replay: must record both actual moves and timeout skips; old v1-v3 saves have no reconstructable full move order, so retain their loaded board as history baseline and clearly show that only subsequent moves are replayable/undoable. Save new history in a further version (read v1-v3 unchanged), validate coordinates, turn parity, stone counts, skips, and timeline consistency before replacing state. Restore prior clock state on undo; for local play undo one move and subsequent skips; for PvE undo back to previous human move including computer response, never undo computer opening by itself. Only undo while playing; don't double-count score. Use distinct keys U (undo), I (history), V (replay), keep H (draw), R (resign). Pause clocks during these screens. Replays operate on a copy, never mutate live board. Ensure history disabled or initialized explicitly for old tests that hand-construct state.
2. Best of 3/5/7 and swap sides: make series setup selectable, define ties and series termination clearly; preserve score by participant across color swap and save/load; AI human side should follow human if swap selected. Decide whether draws consume series rounds (document). Avoid changing original five-in-row rules. No new features beyond approved list.
3. Final integration QA: add targeted tests for history/undo/replay/series, verify terminal resize/pause including modal screens, consider time-bound state correctness and legacy saves; keep Windows limitation explicit. Update README and CHANGELOG, actual Windows CMD build instructions, package final source ZIP in original DoAnCaro layout with empty saves directory, no build binaries or scratch files. Test archive extraction/build from fresh copy.

# Checkpoint 05 - history, replay, series (latest)

Continued from checkpoint 04 (SHA256 2070438b2f8e561da5732567e7c93ae9aef4c07bfb1c25511ac86d3d20f11198). Read-only GitHub check still failed DNS. No GitHub write or access to user's D: drive.

## Implemented
- `match_history.hpp`: recordedMove and recordedTick wrap existing rules for actual game events (AI search simulations do not modify history). Stores move/timeout-skip side, coordinates and pre-event clock, bounded at 100,000 events. Old saves get a real loaded-board baseline, no fabricated sequence. Undo U reverses last placed stone and subsequent skips; PvE reverses to before last human placement including AI response, disallows undo of AI opening alone. Restores time before the undone move, not full fresh timer. Only playing state can undo. History I scrolls, Replay V navigates A/D on copy of state; modal clocks paused. Both accessible in Result. Current round only, not an archive of all rounds.
- Free play or BO3/5/7 selectable after timer setup. Each draw consumes one round; finishes early when lead exceeds remaining rounds, or at limit; equal final wins are a series draw. Result Y starts next round (new series if finished); B exchanges X/O and plays next round. Names and scores swap together, AI human side follows person. X always opens. Result displays series winner and stats counted once.
- Save v4 extends v3 with SERIES and HISTORY/TURN; reads v1/v2/v3. Validates history by undoing events to a real baseline and replaying with original rules, checking board/turn/clock/skip consistency; rejects malformed records without replacing loaded state. Old manual tests remain unchanged. QA scripts updated only for new setup menu and file format; added history/series tests.
- README refreshed with current features, exact CMD g++ build (including ai_player.cpp), CMake targets, key controls, save compatibility and limitations; CHANGELOG added.

## Verification
- GNU Make all + five suites: 503 original assertions, 72,952 layout assertions / 12,636 layout cases, 288 clock/save assertions, 2,373 AI assertions (571 self-play moves; budget-dependent count), 1,506 history/undo/replay/series assertions; zero failures. After final minor result HUD and validation changes, original and history tests rerun successfully.
- CMake Release all five suites after final changes: 503 original, 72,952 layout, 288 clock, 2,389 AI (575 self-play moves), 1,506 history; zero failures. Counts are assertions, not distinct full game cases.
- POSIX PTY: smoke_terminal passed, both smoke_ai scenarios passed, both smoke_clock scenarios passed (second run separately due command timeout), both smoke_history scenarios passed, including actual history/replay navigation, modal resize, autosave/reload undo, BO3 early clinch, swap score/side, fresh series, PvE undo and AI opening guard. Latest history smoke rerun after final result HUD change. Windows not tested.

## Next run: QA only, no new features
All approved items have an implementation. Focus on independent regression/edge cases and quality: Windows cross-compile if available (actual Windows console not available here); review save file corruption, clock correctness, history validation/legacy baseline, series, UI resize and clipped help text. Run ASan/UBSan if available. Improve modal resize/flicker and other defects within approved features only. Finish release ZIP from verified checkpoint, build/test fresh extracted copy, no compiled artifacts, no actual user saves, no changes to original repo. Final report must distinguish actual Windows test vs Linux. No claim of unbeatable AI or guaranteed 10/10. Model selection/quota not controlled here.

# Checkpoint 06 - QA and hardening (latest)

Started from verified checkpoint 05; all approved features already implemented. No new gameplay features. GitHub read-only check failed DNS again; upstream HEAD remains unverified, original archive HEAD cd12418.

- Key-only pause, resign/draw and overwrite dialogs now poll input and redraw on resize, without clock ticks. Native name/filename line entry still does not continuously reflow.
- Reject impossible saved clocks (inactive per-turn budget below limit, inactive player exhausted, zero clock with non-timeout reason). Explicit board-ending results must match the last mover, parity and winning line; legacy unspecified-result checks unchanged. Added 12 targeted assertions to new QA suites, original test source unchanged.
- CMake project version 2.0.0 and registered all five existing QA executables in CTest.
- Linux GCC Release CTest: 503 original + 72,952 layout + 296 clock + 2,389 AI + 1,510 history = 77,650 assertions, zero failures. Debug ASan+UBSan (leak detection enabled, non-PIE for stable instrumentation): 503 + 72,952 + 296 + 2,365 AI + 1,510 = 77,626 assertions, zero failures or reported sanitizer findings. AI counts vary by time budget. Both configurations compiled without observed warnings.
- POSIX PTY: terminal (including resize on resignation, overwrite confirmation and pause), AI (2 scenarios), history (2 scenarios), clock (2 scenarios separately after combined runner timed out) all passed. Terminal smoke also passed against sanitized executable before last storage-only patch.
- No Windows compiler or Windows terminal available. Manual Windows check list in docs/WINDOWS_ACCEPTANCE.md; no claims of passing those checks.
- Next: final release QA only, verify clean ZIP and build from fresh extraction; deliver Caro_2.0.zip by final run. No new features; if further QA finds defect, fix only within approved scope.

# Checkpoint 07 - input resize and independent compiler QA (latest)

Started from conversation checkpoint 06 and confirmed it was the latest Library ZIP. No new gameplay features. Read-only GitHub HEAD check again failed DNS (git exit 128); original archive HEAD cd12418 remains the baseline, not a verified current upstream revision.

- Name and filename entry now redraws with viewport changes, retaining edited text, with UTF-8-aware Backspace. POSIX uses noncanonical input for the entire edit session; Win32 uses Unicode keyboard input records. Text entry has a 256-byte editing cap, names retain the original 20-byte storage limit without splitting a valid UTF-8 sequence. Esc clears/ends editing; empty names fall back to defaults.
- Reject reserved Windows device names across platforms (including COM0/LPT0 conservatively), handle save listing errors without throwing on inaccessible entries. Small-window result screen ignores hidden next-round/replay controls; Esc/Q remain available.
- Added 14 targeted checks to clock/storage QA; both original test sources are byte-identical to checkpoint 01. GCC 14.2 and Clang 17 release builds and CTest both passed 5/5 suites: 503 original + 72,952 layout + 310 clock/storage + 2,389 AI + 1,510 history = 77,664 assertions each, no failures, no observed compiler warnings. AI counts may vary with time budget.
- POSIX PTY terminal, AI (2 scenarios), history (2), input/resize (1), and real clock (2 separately) passed. The combined clock runner exceeded the execution tool's time limit; split scenarios passed separately. The new input smoke caught a Backspace bug during implementation; fixed by holding noncanonical input through the edit session, then passed the scenario.
- The Win32 input branch is not compiled or tested on Windows in this environment; Windows acceptance remains open, especially Unicode, palette, resize and overwrite. Previous ASan/UBSan pass is checkpoint 06, not a claim about this revision. No external repository changes.
- Next run: final release packaging from this checkpoint, clean extraction/build/test, verify all files, optionally sanitizer recheck, and deliver Caro_2.0.zip with Windows CMD instructions and limitations. No scope expansion. Do not claim guaranteed grade or Windows acceptance.

# Release 2.0.0 - final handoff (08/12/2026)

- Recovered conversation checkpoint 07, SHA256 6ec05a25b61ade31ec6085d207080c6cfccf50a589189f5e386563d2d0bdc3d6. All approved features have implementations from earlier checkpoints; no gameplay code changed in this final packaging pass. Original two test files byte-identical to checkpoint 01. GitHub read-only HEAD lookup failed DNS (exit 128); original baseline cd12418 as documented in prior checkpoints, not verified current upstream. No push, local user drive access or paid services.
- GCC 14.2 C++17 Release: 5/5 CTest suites, 77,664 assertions (503 original, 72,952 layout, 310 clock/storage, 2,389 AI, 1,510 history). Debug ASan/UBSan with leak detection: 5/5, 77,640 assertions (2,365 AI; other counts unchanged), no sanitizer diagnostic. AI counts vary because searches are time-budgeted. No compiler warnings observed.
- POSIX PTY 8 scenarios passed: terminal layout/resize/save/load, AI x2, history/series x2, input/resize, clock x2. Initial combined smoke command timed out after terminal and AI passed; remaining scenarios passed when run separately. These scripts verify terminal text/behavior, not Windows visual fidelity.
- Final source-only archive Caro_2.0.zip includes the five original modules, CMake/Make, QA, historical docs, README, CHANGELOG, this PROGRESS and empty saves. No generated executables, caches, or private saves. Windows CMD build instructions and explicit untested Windows checklist included.
- Remaining acceptance: actual Windows build/console UI, Unicode, colors and resize/overwrite behavior; upstream revision verification. No guarantee of grade or bug-free execution. No further planned feature work.

# Caro 3.0 Pixel Edition - CHECKPOINT 01 (2026-12-08)

This section supersedes all older next-work lists. Start from this ZIP, not older Caro 2.0 files.

## Source / environment / decisions
- No newer Caro 3.0 checkpoint found in mounted files or Library search. Used `Caro_2.0.zip` supplied by user. Prior 2.0 progress recorded archived Git HEAD cd12418; current repo not checked. GitHub DNS failed on raylib download attempt. No remote writes or access to D: drive. No paid services.
- Native C++17 GUI chosen as zero-download fallback: GDI on Windows, X11 on Linux. Retains exactly original five module folders and original console source. New GUI target uses original engine/save/AI/timers/statistics rather than duplicating algorithms. No font files or external asset files shipped.
- Inspected all 3 user ZIPs and identified exact Anokolisa asset pack; verified itch.io source page and CC0 ansimuz page. Original generated backgrounds used instead of unverified redistribution; see PIXEL_CREDITS.md.

## Implemented (actual source and compiled Linux GUI)
- `common/pixel_window.*`: native window, polling mouse/key/close, double-buffered rect/line/ellipse/text, resize and F11 code, sound.
- Module 03 `pixel_layout.hpp` / `pixel_painter.*`: 1200x760 logical coordinate transform, centered large board and side HUD; same transformed edges for hit test; red X and blue O, last move, hover, win line; 3 different original pixel landscapes and palette selection.
- Module 04 `pixel_session.*`: start config and engine adapter, recorded move/tick, AI, undo, save/load, result once, side swap, next round, resign/draw. Uses original storage v4 + v1-v4 readers.
- Module 05 `pixel_main.cpp`: clickable menu, setup (7/9/11/13, local/AI 3 levels, side, names, timer modes/timeouts, BO3/5/7), settings/help, live board and buttons, pause/modal confirmation, history/replay, named save + overwrite, load list, autosave/menu/exit, result/series. Gameplay keyboard fallback. No hints/LAN.
- CMake: optional native GUI `caro_pixel`, console `caro` unchanged; six CTest targets. New pure test and real X11 smoke script.

## Verified in this turn
- Baseline 5/5 CTest and modified 6/6 CTest pass on Linux Release. New 17,720 layout/session assertions. Original 503, layout 72,952, clock 310, AI 2,377 (variable), history 1,510 in separate run. No warnings observed. GUI actually ran under Xvfb: mouse, occupied rejection, save/overwrite, resize, undo, history/replay views, pause/autosave, load, resignation, side swap, draw and exit pass; checked saved file data. See test log and actual screen captures.
- Native Windows backend source written but cannot compile/run in current Linux environment; no Windows claims. No executable bundled (source checkpoint).

## Known gaps / next priorities
1. Run real GUI AI/timer/timeout/pause and legacy saves smoke (currently tested at controller/engine level; actual GUI local flow tested). Add failure cases, focus/close/minimize, keyboard-only menu, confirm replacing active match, timer precision, sanitizer and regression tests. Ensure no stale frame clicks. Check Windows GDI syntax if toolchain becomes available; test actual Windows only when feasible.
2. Polish UI: improve small-window layout, Vietnamese localization / UTF-8 input and clipping (current GUI labels English, X11 text ASCII; Windows native text can output UTF-8 converted to UTF-16 but input ASCII), hover/selection animations, visual result treatment, settings persistence and more visual screenshots. Keep scope and old features. Distinct themes already implemented; optional user-provided asset import only with verified rights and no dependency requirement. Do not add paid assets or bundle unclear JPG/EPS. Avoid over-engineering and adding features beyond approved.
3. Final fresh ZIP extraction/build, tests, README/CHANGELOG/credits/demo docs in Vietnamese and final Windows acceptance checklist. Do not call final complete without noting Windows limitations. Use unique next checkpoint names; no overwrite; retain 2.0 fallback.

# Caro 3.0 Pixel Edition - CHECKPOINT 02 (2026-12-08)

Continue from this checkpoint, not 01. Source SHA256: 63c8c139093bc5f1ecfcac492a350ad30cf518845b74e51dc9b55185cdf92cfa (mounted checkpoint 01). All 3 asset ZIP inventories and Anokolisa author note checked again; no external asset or font redistributed. No D: access, paid dependency, GitHub write.

## Implemented
- Vietnamese GUI labels and feedback, Windows GDI uses UTF-16 via UTF-8 conversion; Linux X11 core-font fallback transliterates Vietnamese safely to ASCII. Name/file entry still ASCII, no IME support yet. Added tests for Vietnamese UTF-8 fallback, malformed bytes and combining accents.
- Reworked forest pixel landscape (stepped gradient, moon halo, layered detailed trees, clouds and grasses); refined all themes with softer boards, coordinate labels, pixel corner trim, menu emblem, settings swatches. Hover previews next X/O, last move gets a 350 ms border animation, winning squares outlined, low active time highlighted, inactive per-turn clock hidden. Background cache per theme and size in native backends; Windows path not compiled. Text fit for buttons, names and fields.
- Added Tab/Enter focus and Up/Down navigation for menus/dialogs; gameplay arrows and WASD still work. Windows mouse-leave tracking; reject board interaction and freeze clock in undersized window. Charge elapsed time immediately before input and AI, not just before rendering. Clear obsolete notifications on moves and timer expiry.
- Fixed real save/load bug found in end-to-end QA: after AI mode with human O, starting two-player local mode retained invalid AI 0 2. Normalize local humanSide to X, retain v4 format and original validation; add regression save/reload checks. No engine rule, save format, console changes.
- New Windows `build_pixel.cmd` builds in a separate `build_pixel` directory, runs CTest, launches only after success; script not executed on Windows.

## Actual verification
- Linux C++17 Release 6/6 CTest PASS, pixel suite 17,729 checks; no warning observed in incremental build. Actual X11 smoke (local, save/overwrite, resize, undo/replay/history, pause/autosave, load, resign, swap, draw) PASS. Extended smoke PASS for all 3 AI levels (human O, three legal stones), keyboard navigation to setup, three rendered themes, pause freeze (9090ms of 10s remained after pause), AI O -> local -> save -> load -> autosave. Separate timed v4 fixture smoke PASS: timeout skip, keyboard move, WM close cancel and confirm auto-save. First extended run revealed invalid AI side; split long test to avoid execution timeout, fixed and re-ran. Screenshots captured from actual X11 game.
- No Windows compiler or Windows GUI available. Windows Unicode, native resize/fullscreen, GDI cache and build script need acceptance. Linux screenshots intentionally use non-accented Vietnamese. Native fullscreen via window manager not verified under bare Xvfb. No GPU acceleration claim. No actual IME name input yet.

## Next priorities
1. Prevent silent replacement of active unsaved game by loading another save; add confirmation and preserve live state on failed load. Improve modal visual obscuring and clock on focus loss/minimized. Check all legacy v1-v4 GUI load flows. Add settings persistence only if safe and scoped.
2. Run sanitizers on GUI/controller and console regression, more actual win/result and series paths; review native Windows code for portability, cross-compile if compiler available. Preserve original modules and no remote writes. Polish Vietnamese docs and Windows acceptance, ensure actual Windows verification explicitly outstanding.
3. Final fresh archive and tests, final Caro_3.0.zip + source/docs. If all current scope complete, QA only. Keep checkpoint 02 separate.

# Caro 3.0 Pixel Edition - Checkpoint 03 (08/12/2026)

Source: conversation attachment Caro_3.0_checkpoint_02.zip, SHA256 126c84724d85f62e624a80d57e348a0a5ed6d74f9678dd7753937d4fb67efbe7. Extracted into a fresh isolated directory. Both console and GUI preserved, no remote or D: writes.

## Implemented
- Replacing a current game via Load now asks for confirmation. Session loads and validates a candidate first, then stores the previous state as a separate `saves/recovery_<timestamp>.caro` (non-overwriting); only then commits the new session. Cancel, corrupted target, or failed recovery write leaves the current match intact. Even loading `_autosave` does not overwrite that target.
- Active GUI match automatically pauses on native focus loss/minimize/unmap; resume requires explicit user action. Timers and AI remain stopped while paused. Only actual X11 focus loss was exercised here; Windows events are implemented but untested.
- Theme, default blocked-end rule and default sound persist in `pixel_settings.dat`; strict version/range checking and staged rename, invalid/missing file defaults safely. Rules of a loaded/current match are unaffected by changing defaults. No new format for `.caro` saves.
- HUD: time bar with low-time color, AI difficulty badge, result badges (win/loss/draw), BO winner name and result highlight. Modal has a clean contrasting frame; tiny windows no longer show a playable ghost cell when moves are blocked.
- New regression files `qa/smoke_pixel_recovery.py` and `qa/smoke_pixel_series.py`; 23 extra layout/session/settings assertions (17,752 total). Original five modules and console core source untouched this round.

## Verified this round
- GNU 14.2 / Ninja CMake Release: all 6 CTest suites PASS; no warnings found in build logs. 17,752 pixel checks.
- Clang Debug AddressSanitizer + UndefinedBehaviorSanitizer: all 6 CTest suites PASS; GUI recovery flow also passed on sanitized executable, no reported memory/UB/leak errors in that run. Final small result-label polish was applied after this GUI sanitizer run; final Release tests and series GUI rerun passed.
- Actual X11 Xvfb: existing mouse/resize/save/undo/replay/AI/timeout/exit scripts PASS; new recovery script PASS: v1/v2/v3/v4 fixtures load, cancel and invalid target preserve match, recovery save verified via file content, focus loss pauses clock, prefs persist after actual restart. New series script PASS: two actual five-in-row wins and BO3 2-0, reset score in next series. Screenshots from running program in docs/pixel_preview/checkpoint03.
- Console PTY regression: smoke_terminal, smoke_ai, smoke_history passed. Parallel smoke_clock process exceeded tool timeout; no new PASS claim for that script. Clock CTest and actual GUI timed scenarios passed.
- Asset audit: all 3 supplied archives unzip integrity PASS. Final.zip author note allows commercial use, optional credit but no credit for altered shapes/colors; no raw asset redistribution permission stated. Other two archives contain only JPG/EPS, no license. None included. Itch pages reviewed again: Mountain Dusk CC0, Parallax Forest CC BY 4.0. Direct download still DNS failure for ansimuz.itch.io; github.com also DNS failure. Original procedural art remains.

## Outstanding / final QA priorities
- No Windows toolchain, display or runtime available. Win32/GDI branch, accented Vietnamese rendering, Windows actual fullscreen, overwrite and CMD launcher still need real Windows acceptance. Linux X11 labels intentionally unaccented, name/file entry ASCII. Do not claim these Windows cases passed.
- Re-run console timer PTY in split scenarios if possible; perform fresh-archive build, ensure README and report align with actual results. If available, cross-compile Windows without network; don't substitute this for actual Windows execution. Keep final ZIP separate and console fallback. No new dependencies or expenses.

Fresh extraction of checkpoint 03 ZIP into a separate directory: CMake Release build of both caro and caro_pixel passed; CTest 6/6 passed; pixel_tests 17,752 checks passed. Final archive updated with this documentation only.

# Caro 3.0 Pixel Edition - final source handoff (08/12/2026)

Started from the latest mounted checkpoint 03, SHA256 bd1ae7463fcaa64b7f7783e0b5f7cff0fe428427a936ac472f0698e0dcbe4f5d. The existing gameplay and console fallback were already implemented; focused on final QA, not feature creep. Added `qa/smoke_pixel_fullscreen.py` for real EWMH-managed fullscreen/maximize/restore, fixed the CTest working-directory invocation in `build_pixel.cmd` (avoids newer --test-dir option), and added `PLAY_CARO.cmd` to relaunch the built GUI from the project directory. Core C++ code, rules, 5 modules and save format unchanged. Windows script changes are not Windows-tested.

- GNU 14.2 Release build both executables; CTest 6/6; 17,752 pixel checks. Clang ASan/UBSan Debug CTest 6/6. No warnings found in build logs.
- Six actual X11 integration scripts passed: x11, extended, timeout, recovery, series, fullscreen. New Openbox test: 1600x1000 fullscreen by button, F11 restore to 1200x760, maximize/unmaximize, exact 3 expected stones saved. Initial harness run was blocked by a host Openbox auto-maximize rule; passed with system config. Both fullscreen and recovery scripts also passed with ASan/UBSan; no findings reported.
- Console PTY: terminal, AI, history, input/resize, clock skip and clock loss all passed. Previously interrupted console clock verification now completed separately. Fresh screenshots in docs/pixel_preview/final.
- Three input asset ZIPs checked and intact. Itch pages still report CC0/CC BY 4.0 as documented, but container DNS lookup still fails; no new downloads. Procedural backgrounds only. No external assets/fonts distributed, no charge, no remote writes.
- Outstanding: Windows build and real native GUI acceptance (including Unicode labels, fullscreen, file overwrite, launcher). Linux labels unaccented, GUI names and filenames ASCII; no Windows executable included. Source delivery is not Windows-certified. See docs/WINDOWS_ACCEPTANCE.md. No edits to D: or GitHub.

Final ZIP was extracted in a new directory; both executables built and 6/6 CTest passed. Archive then updated only with these test logs.

## 08/12/2026 - QA patch sau ban ban giao
- Nguon: Caro_3.0.zip, giai nen moi; giu nguyen ban goc.
- Phat hien loi F11 khi WM bat fullscreen truoc game; tai hien that tren X11/Openbox. Dung EWMH toggle thay bien trang thai cuc bo; khong doi Win32, luat, AI hay console.
- Them case hoi quy WM fullscreen vao qa/smoke_pixel_fullscreen.py. Build Release va 6/6 CTest, GUI fullscreen, X11, series, recovery dat. Xem docs/PIXEL_QA_PATCH.txt.
- Kiem tra lai 3 ZIP asset tu Library: CRC dat; khong phan phoi tai nguyen ben thu ba. DNS van loi.
- Buoc tiep: nghiem thu Windows bang docs/WINDOWS_ACCEPTANCE.md. Khong co trinh bien dich Windows trong moi truong nay.

## 08/12/2026 - QA verification of the post-release patch
- Fresh extraction of Caro_3.0_QA_patch.zip (SHA256 2ccbd76e02ee225b608f5c5101de4c57280d09e65414a5df3228ea3e44bc764b), archive CRC passed. No C++ source changes; feature scope already implemented.
- GNU Release: 6/6 CTest passed. Clang ASan+UBSan Debug: 6/6 CTest passed, leak detection enabled. Both GUI and console built. No compiler warnings found in these logs.
- All six actual X11 GUI scripts passed under ASan+UBSan, including WM-initiated fullscreen and F11 restore, save recovery and focus pause, mouse/resize, three AI levels, BO3 and timed load/exit. Initial Xauthority configuration error was resolved; interrupted combined run was completed in isolated reruns. No sanitizer diagnostics observed in completed tests. See docs/PIXEL_QA_SANITIZERS.txt.
- Original asset audit retained from prior checkpoint; no new external asset included or downloaded. No Windows compiler/runtime, so Windows native GUI and CMD launch still require acceptance. Do not claim Windows QA passed. No changes to original local folders or GitHub. No new cost.
- Next step: Windows acceptance only; no further feature additions needed before that. This archive adds evidence and documentation, not a new gameplay version.
