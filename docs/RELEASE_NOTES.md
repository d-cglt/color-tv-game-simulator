# Release history

Newest first. The 0.2.1 entry was revised to match the player-oriented release notes; other historical entries retain their recorded wording. References to draft or unpublished status are historical and do not establish current release availability.

## 0.2.3 release notes

These notes describe the changes since `v0.2.2`.

### Changes since 0.2.2

- **Block Kuzushi:** Ball speed rises with brick color: green 100%, orange/yellow 150%, and red 200%, retaining the highest level until ball loss. Ceiling contact shrinks the paddle to half width. After a center return, or any small-paddle return, press the serve button to feint with a slower, flatter trajectory until the next return or loss.
- **Block controls and feedback:** The paddle can travel partly beyond the playfield edges; stick movement is proportional, and optional vibration signals paddle hits. Paddle returns now go left or right according to the half struck; ball movement checks interleave horizontal and vertical steps to reduce false corner hits.
- **Sensitivity:** Independent analog and D-pad gameplay sensitivity options range from 25% to 400% in 5% steps, defaulting to 100%. They apply live to human controls in rally games, Shooting, Racing and Block Kuzushi. Above 100%, conservative collision checks can register contacts along a movement path without precise time-of-impact matching.
- **Frontend controls:** A new Input category groups vibration and sensitivity options where supported. Racing keyboard steering now requires frontend mapping to RetroPad directions. Rebound behavior applies to rally games and previews, not Block Kuzushi.

### Compatibility and validation

The user reports that the development build playtests OK in RetroArch, including the revised speeds, small paddle, feint and sensitivity. The user also reports playtesting the subsequent ball collision-stepping correction. A fresh Linux x86-64 Release build passed all 25 CTest tests. The local Linux and selector candidate archives were inspected; the packaged core matches the tested build and the selector archive contains IDs 0–16. These checks do not validate the packages in a real frontend or establish original-hardware fidelity. Cross-platform CI [run 47121716714](https://github.com/d-cglt/color-tv-game-simulator/actions/runs/47121716714) built and tested Linux x86-64, Linux ARM64, Windows x86-64 and macOS Intel at commit `9f4dd6e`; its artifacts have not been independently validated in a frontend. Linux ARM64, Windows and macOS remain experimental, and Apple Silicon is not built by CI. The [0.2.3 release](https://github.com/d-cglt/color-tv-game-simulator/releases/tag/v0.2.3) is published.

Block behavior remains provisional, including speed levels, small-paddle persistence and feint timing and trajectory; other Block modes, the safety row and stage-dependent rebound angles are not implemented. XRGB8888 frontend support is required; save states and rewind are unsupported.

## 0.2.2 release notes — draft

These notes describe the 0.2.2 release candidate; the release is not yet published.

### Changes since 0.2.1

- **Block Kuzushi prototype:** Adds an independently implemented, single-player Game 1-style block-breaking game with a menu preview. Move the paddle with Left/Right or the left stick and serve with A or Y; direct keyboard Left/Right and Space or X also work when delivered by the frontend. Choose 3, 5 or 7 balls. The six-row, 14-column bank scores 2, 4 or 8 points per brick in pairs of rows. After the first clear, the next paddle return restores the bank; after the second clear, it provisionally stays empty until the last ball is lost.
- **Diagnostics:** Adds a Block-specific grid and an infinite-lives test-menu option for Block Kuzushi. Infinite lives does not affect other games or previews.
- **Selectors:** Adds the Block Kuzushi selector as ID 16, including generation and the separate selector archive; the updated archive contains 17 selectors. These files select built-in games and are not ROMs.

### Compatibility and validation

Existing selector IDs 0–15 retain their meanings. Earlier cores without the Block prototype reject ID 16. The Block ball-count setting uses the existing version 9 game-menu preference format; older version 9 readers ignore and preserve unknown settings. Version 0.1.8 and earlier cannot read version 9 and may overwrite preferences; back up `colortvgame-preferences` before upgrading if a downgrade is planned. Diagnostic settings now use version 2; version 1 loads with infinite lives off, but older cores may not recognize version 2, so back up `colortvgame-diagnostics` if needed for a downgrade.

Block layout, colors, movement, collisions, sounds and post-second-clear behavior are provisional approximations, not verified historical behavior. Other Block modes, the safety row and paddle resizing are not implemented. The user confirmed the locally packaged 0.2.2 Linux core in RetroArch. This confirmation does not independently validate the final CI-built release artifacts or establish hardware fidelity. XRGB8888 frontend support is required; save states and rewind are unsupported. Linux ARM64, Windows x86-64 and macOS Intel remain experimental; Apple Silicon is not built by CI.

## 0.2.1 release notes

### Changes since 0.2.0


- **Ice Hockey:** An optional setting adds slippery paddles with acceleration and glide, plus an icy palette. It is a simulator feature, not a historical claim.
- **Positional stereo:** Optional positional stereo balances sounds across channels; mono remains available.
- **Original features mode:** An optional restricted configuration hides some modern menu choices and temporarily deactivates selected features while preserving saved preferences. Frontend core options remain visible, but affected options are ignored while the mode is active. See the manual for behavior and restart implications.
- **Core option categories:** Options are organized into Video, Audio and Gameplay categories.
- **Direct launch:** An optional lock keeps a directly loaded `.ctg` game in its own menus until content is closed or the option is disabled. No-content sessions are unaffected.
- **Controls:** Unified frontend controller labels cover the controls for all games rather than changing with the selected game.
- **Menus:** Menu layout and alignment have been improved.
- **Game manual:** `GAME_MANUAL.md`, a guide to controls, games and settings, is included in the release packages.

### Compatibility and validation

The user confirmed original features mode and its menus, ice visuals and stereo; direct-launch locking was also confirmed in RetroArch, although the subsequently hidden Return layout was not separately confirmed. These checks do not establish original-hardware fidelity or independently validate the final CI-built release binaries. Gameplay, colors and presentation remain approximations.

Version 0.2.1 reads preference formats 1–9 and writes version 9. Older version 9 readers preserve unknown settings when saving; 0.1.8 and earlier cannot read version 9 and may overwrite preferences. Back up `colortvgame-preferences` before upgrading if downgrading to those versions, and restore it on downgrade; later changes will be lost. Existing selectors remain compatible.

A fresh local Linux x86-64 Release build passed all 23 CTest tests; the Linux and selector archives were inspected, including the manual, selector IDs and packaged core version. The user confirmed the locally packaged Linux x86-64 0.2.1 core in RetroArch. Automated tests use a simulated frontend; the final CI-built release artifacts have not been independently confirmed in a frontend. Linux ARM64, Windows x86-64 and macOS Intel remain experimental; their frontend behavior is unverified. Apple Silicon is not built by CI; Raspberry Pi, Recalbox and RetroPie compatibility is unverified. XRGB8888 is required; save states and rewind are unsupported. The release remains unpublished until the draft is reviewed and published.

## 0.2.0 release notes

### Changes since 0.1.9

- **Racing 112 configuration coverage:** All seven reported player, road and speed groups and all combinations of the four binary switches are selectable: 112 reported combinations. One-player low/low gearing is additionally selectable, outside those seven groups. Racing remains one selector entry; historical game numbering is not implemented.
- **BAD ROAD:** Enable dirt stretches that cause steering wiggle, with optional controller rumble. The user confirmed the spacing, dirt border color, preview, and vibration on exiting dirt in RetroArch, as well as rumble on dirt. Dirt generation and the effect remain approximations, not verified original-hardware behavior.

### Compatibility and limitations

Version 0.2.0 reads game-menu preference formats 1–9 and writes extensible version 9. Version 0.1.9 can read version 9, ignores the unknown BAD ROAD setting and preserves it when saving. Version 0.1.8 and earlier cannot read version 9; 0.1.8 retains current or default settings and may overwrite the file after a menu change. If you may downgrade to 0.1.8 or earlier, back up `colortvgame-preferences` in the frontend save directory before upgrading and restore it when downgrading. Changes after the backup will not be retained. Existing selector IDs and `.ctg` files retain their meanings; selectors are not ROMs.

The reported configuration chart is a secondary transcription; historical numbering, gameplay, timing, colors and presentation are not verified against original hardware. Earlier Racing play, steering, two-player behavior, switches and preference migration were also confirmed by the user in RetroArch. An earlier packaged 0.2.0 build was checked before the final menu-label fix; the updated label was confirmed in RetroArch using the `build/` core. These checks do not validate the final platform release packages or establish historical fidelity. Automated tests use a simulated frontend.

XRGB8888 frontend support is required; save states and rewind are unsupported. Linux ARM64, Windows x86-64 and macOS Intel remain experimental and need broader frontend testing. Linux ARM64 does not establish Raspberry Pi, Recalbox or RetroPie compatibility; Apple Silicon is not built by CI.

## 0.1.9 release notes

These notes describe the changes in 0.1.9; they do not establish frontend validation of release packages.

### Changes since 0.1.8

- **Racing traffic:** MORE CARS adds a second opponent. The user confirmed the implementation in RetroArch; side-by-side traffic on the spacious one-player road follows a user observation, while spacing on narrow and two-player roads is provisional. CAR PATH adds an approximate zigzag option alongside straight traffic.
- **Racing collisions:** WALL CRASH optionally enables collisions with road boundaries, including invisible gaps in dashed edges. Cars move clear and gain temporary protection during recovery. Car-to-car hitboxes are narrower, and both players have initial collision protection after the countdown.
- **Previews:** Racing previews reflect the additional traffic and path settings. Rally demo paddle movement has been improved at fast speeds, although demo AI can still struggle.

### Compatibility and limitations

Version 0.1.9 reads game-menu preference formats 1–9 but writes version 9. The user confirmed settings migration in RetroArch. Version 0.1.8 rejects version 9 and falls back to its current/default settings; a subsequent menu change can overwrite the file, losing newer settings. Before upgrading, back up `colortvgame-preferences` in the frontend save directory if you may downgrade; restore the backup for the older core. Changes made after the backup will not be retained. Selector IDs and existing `.ctg` files retain their meanings; the separate selector archive contains 16 selectors, not ROMs.

Racing remains one console entry, not all 112 combinations; BAD ROAD is disabled. Gameplay, traffic, collisions, colors and presentation are approximations, not verified original-hardware behavior. The frontend must support XRGB8888; save states and rewind are unsupported.

The user confirmed one-player Racing play and steering, two-player scoring and behavior, MORE CARS, WALL CRASH and the latest zigzag changes in RetroArch. These checks do not validate a packaged 0.1.9 binary or establish original-hardware fidelity. Automated tests use a simulated frontend. Linux ARM64, Windows x86-64 and macOS Intel are experimental and need broader frontend testing; Linux ARM64 does not establish Raspberry Pi, Recalbox or RetroPie compatibility, and Apple Silicon is not built by CI. No packaged 0.1.9 cores have been validated in a real frontend.

## 0.1.8 release notes

### Changes since 0.1.7

- **Shooting:** Revised target and shot blinking, added target size and Bounce direction choices, and separated shot speed from rally speed. Target size and shot speed include Random choices; target movement defaults to Normal.
- **Demos:** Previews now follow applicable rally speed and paddle sizes, Shooting target and shot settings, and Racing road mode. Preview randomness is separate from gameplay; Racing carries its preview layout into the race. Demo AI can struggle to keep up at fast ball speeds.
- **Racing:** Added a narrow road and two-player mode alongside the spacious one-player road. Two-player races have separate lanes, opponents and scores, with shared acceleration and collision slowdown. The user confirmed two-player scoring and behavior in RetroArch. Four gray IN DEV options are disabled and do not change gameplay.
- **Racing controls and speed:** Each player steers with their own D-pad or left stick; steering is available during the countdown. The Low/Medium/High SPEED switch sets the shared two-player speed and the one-player HIGH lever speed. In one-player mode L2/LT selects LOW and R2/RT selects HIGH. Opponent placement and road timing were revised.

### Compatibility and limitations

Version 0.1.8 reads older game-menu preferences, but writes a newer `colortvgame-preferences` format that older cores cannot read. Back up that file in the frontend save directory before upgrading if you may downgrade. Selector IDs and existing `.ctg` files retain their meanings; the separate selector archive contains 16 selectors, not ROMs.

Gameplay and presentation are approximations, not verified original-hardware behavior. Racing remains one console entry, not all 112 combinations. The frontend must support XRGB8888; save states and rewind are unsupported.

Linux ARM64, Windows x86-64 and macOS Intel builds are experimental and need broader frontend testing. Linux ARM64 does not establish Raspberry Pi, Recalbox or RetroPie compatibility; Apple Silicon is not built. Automated tests use a simulated frontend. Previous user checks, including two-player Racing, do not validate a packaged 0.1.8 binary or every release change. The packaged 0.1.8 cores have not been validated in a real frontend.

## 0.1.7 release notes


### Changes since 0.1.6

- **Racing:** Tuned gameplay and added three selectable gears. L2 shifts down and R2 shifts up, one gear per press.
- **Analog controls:** Use the left stick for proportional paddle movement in rally games and aiming or manual target movement in Shooting.
- **Diagnostics:** Test-menu settings persist between sessions when the frontend provides a writable save directory. A new option can disable Racing car collisions.
- **Volleyball:** Improved collision handling.
- **Ping Pong:** Improved computer opponent behavior and background presentation.

### Platforms and validation

Linux ARM64, Windows and macOS Intel builds are experimental and need broader frontend testing. Linux ARM64 CI does not establish compatibility with Raspberry Pi, Recalbox or RetroPie. Apple Silicon is not built. If you try an experimental build, please [share your results](https://github.com/d-cglt/color-tv-game-simulator/issues).

Automated tests use a simulated frontend; they do not replace testing a packaged core in a real frontend. Earlier user checks confirmed Racing play and steering, and controller vibration in RetroArch, but do not validate a packaged 0.1.7 binary or every change in this release.

The separate selector archive contains 16 `.ctg` files that select built-in games; they are not ROMs. Gameplay and presentation remain approximations, and Racing is a one-player prototype rather than all 112 configurations. XRGB8888 frontend support is required; save states and rewind are unsupported.

## 0.1.6 release notes

These notes describe the planned 0.1.6 release; a 0.1.6 release and packages have not yet been published.

### Changes since 0.1.5

- Recreates rally wall and obstacle collisions at 240 Hz and paddle collisions at 480 Hz, with shaped pulses and an approximate fade. Point-loss and match-ending sounds alternate between the two pitches.
- Blinks the score after a rally match or Shooting game ends: 400 ms visible and approximately 133 ms hidden, until restart or exit.
- Updates rally serves: the winner serves from the current paddle center at grid X04 or X36, retaining the previous trajectory; the first serve starts on the left and travels downward. Serves remain automatic with an approximately 2.17-second delay.
- Changes Shooting target-hit, shot-exit and game-ending sounds. The new **Shooting fire sound** core option defaults to On and plays the wall-collision sound; Off silences firing, as observed on the original console. The setting also applies to previews and does not affect vibration.
- Renames bundled source-tree selectors to the descriptive names used by the generator; their contents and IDs are unchanged. Existing paths and playlists pointing at the old `slot-XX.ctg` names need updating.

### Platform targets and selectors

Planned targets are Linux x86-64, Windows x86-64 and macOS Intel. Apple Silicon is not built by the workflow. Each release also includes a separate versioned `colortvgame-0.1.6-selectors.zip` archive containing 16 `.ctg` game selectors; they select built-in games and are not ROMs. Core packages do not include them.

### Validation and limitations

The user confirmed the updated sounds, Shooting option and score blinking, and the revised serve behavior in RetroArch, including a serve from outside the field. These checks do not validate a packaged 0.1.6 binary. Automated tests use a simulated frontend; Windows and macOS remain experimental, and native macOS frontend testing remains unverified. Confirm CI and release artifact availability before publishing.

The sound waveform and fade are approximations informed by observations. Rendering, geometry, physics, AI and Racing remain independently implemented approximations, not verified original hardware behavior. Racing is a one-player prototype, not all 112 configurations. The frontend must support XRGB8888; save states and rewind are unsupported.

## 0.1.5 release notes

These notes describe the prepared 0.1.5 release and changes since 0.1.4; they do not assert that a release has been published.

### Changes since 0.1.4

- Revises rally-field presentation around a provisional 41 × 50 grid, including walls, center markings, paddles and shared 4 × 8 score digits. Shooting and Racing also use the revised score glyphs. Some game geometry and collision behavior have been adjusted, including Hockey doubles inner-paddle contacts and opponent targeting.
- Adds a diagnostic **TEST MENU** for visual comparison. Hold RetroPad **L2 + R2** and press **Start** from the selector, game menu or gameplay. Use Up/Down to select, Left/Right to change settings, and B or **EXIT** to return. The menu pauses the underlying activity and silences audio while open.
- **GRID** overlays the provisional rally grid and coordinates, including on menus; in Shooting and Racing it still uses rally-field coordinates. **FIXED SCORE** displays selected left and right values from 0 to 30 and prevents games in progress from ending normally. Racing displays the left value only. It does not restart a game already finished. These diagnostic settings persist for the current core session and reset on core reinitialization; turn fixed score off for normal match endings.
- A separate `colortvgame-0.1.5-selectors.zip` archive contains 16 `.ctg` selectors. These select built-in games and are not ROMs. A versioned selector archive accompanies each release, even when its contents are unchanged. Core packages and CI artifacts do not include selectors. Alternatively, generate them through the core option; see the [README](https://github.com/d-cglt/color-tv-game-simulator/blob/62230a7/README.md#generate-individual-game-files).

### Platform packages

- Linux x86-64: `colortvgame_libretro.so`; the Linux package includes licenses and [instructions](https://github.com/d-cglt/color-tv-game-simulator/blob/62230a7/docs/LINUX_RELEASE.md).
- Windows x86-64: `colortvgame_libretro.dll`.
- macOS Intel (x86-64): `colortvgame_libretro.dylib`; Apple Silicon is not built by the workflow.

The [build workflow](https://github.com/d-cglt/color-tv-game-simulator/blob/62230a7/.github/workflows/build.yml) built and tested all three targets and checked the macOS architecture in [CI run 43690015029](https://github.com/d-cglt/color-tv-game-simulator/actions/runs/43690015029), at commit `62230a7`. The prepared packages use those CI binaries and include license notices and usage instructions.

### Validation and limitations

The local Linux Release suite passed 22 tests; the three CI builds and their automated tests also passed. Automated tests use a simulated frontend and do not establish real-frontend compatibility. The refactored Linux core was tested in RetroArch for selectors and menus, a paddle game, Shooting, Racing, sound, controller input and settings persistence. Grid alignment, paddle limits and Hockey doubles back-side rebound were also checked. These checks did not validate the packaged CI binary.

An earlier Windows build was interactively checked in Windows RetroArch under Wine, not native Windows; the latest Windows binary has not been tested in a real frontend. An earlier macOS Intel core returned metadata under Darling, but gameplay could not be verified there. Native macOS frontend testing remains unverified. Windows and macOS remain experimental, and macOS may require permission to load an unsigned library.

The grid and score patterns are informed by footage and user observations, not verified hardware specifications. Rendering, geometry, physics, AI and Racing remain independently implemented approximations; the 15 provisional variants and one-player Racing prototype do not establish original hardware behavior or all 112 Racing configurations. See [research](https://github.com/d-cglt/color-tv-game-simulator/blob/62230a7/docs/RESEARCH.md) and [Racing design](https://github.com/d-cglt/color-tv-game-simulator/blob/62230a7/docs/RACING_DESIGN.md). The frontend must support XRGB8888; save states and rewind are unsupported.

## 0.1.4 release notes

This release fixes game-file generation and provides a separate archive of ready-to-use selectors.

### Changes since 0.1.3

- Fixes **Generate game files** option detection when a frontend does not support variable-update notifications or returns a changed value without signaling an update. The core checks the option value directly and generates on a Ready-to-Generate transition, rather than repeatedly generating while it remains selected.
- Provides a separate, platform-independent ZIP containing 16 generated, descriptively named five-byte `.ctg` selectors for IDs 0–15 and usage instructions. These are selectors for games built into the core, not ROMs; they are not included in the core archives. Extract the archive, load the core in a compatible frontend, then load a selector as content. Starting without content opens the built-in selector instead.
- IDs 0–14 retain their meanings. ID 15 selects the one-player Racing 112 prototype, not 112 configurations; it requires a core with Racing support (0.1.3 or newer). Older cores reject ID 15. See [content format](CONTENT_FORMAT.md) for IDs and compatibility.

The generator remains an alternative to the separate archive: in Core Options change **Generate game files** from **Ready** to **Generate**, then resume. It writes descriptively named selectors under the frontend system directory, which must be available and writable. Existing files are not overwritten. A failed write can leave a partial file that must be removed before retrying. If the frontend cannot reset the option to Ready, reset it manually before generating again; a saved Generate value at startup does not trigger generation.

### Intended platform targets

- Linux x86-64: `colortvgame_libretro.so`; the Linux release package includes licenses and [instructions](LINUX_RELEASE.md).
- Windows x86-64: `colortvgame_libretro.dll`.
- macOS Intel (x86-64): `colortvgame_libretro.dylib`; Apple Silicon is not built.

The [build workflow](../.github/workflows/build.yml) builds and tests these three targets and checks the macOS architecture. Its artifacts contain the core, license notices and [usage instructions](CI_ARTIFACT.md), not selectors. Release availability must be checked separately for each platform; report any missing target rather than assuming it was published. The separate selector archive can be created and checked as described in the [README](../README.md#separate-selector-archive).

### Validation and limitations

The generator fix was confirmed in the user's RetroDECK session. Automated tests use a simulated frontend; they do not establish compatibility with every real frontend or validate packaged binaries. Earlier user checks of Racing steering and controller vibration do not validate a 0.1.4 package. Windows and macOS builds remain experimental and their frontend compatibility, runtime requirements and distribution readiness are unverified; macOS may require permission to load an unsigned library. Match the frontend and core CPU architecture and check runtime libraries and sandbox access.

The frontend must support XRGB8888 video. Save states and rewind are unsupported. The 15 provisional variants and Racing prototype are independently implemented approximations, not verified original hardware behavior; see the [Racing design](RACING_DESIGN.md).

## 0.1.3 release notes

### Changes since 0.1.2

- Adds a first playable Racing 112 prototype as one selector and direct-content entry (ID 15), with one player on a wide road, traffic, scoring and a timer. It does not implement all 112 combinations.
- Steer with the D-pad or left analog stick. L2/LT selects speed 1 and R2/RT selects speed 2; the selection persists after release. The car accelerates automatically after startup and impacts. Controls, physics, scoring and presentation are approximations, not verified original hardware behavior.
- The game-file generator includes a Racing descriptor; existing IDs 0–14 and their files retain their meanings. Older cores without Racing support reject ID 15.

### Validation and limitations

The user confirmed Racing play and steering in a frontend. This does not establish validation of a packaged 0.1.3 binary or of every launch and lifecycle path. Automated tests use a simulated frontend. Windows x86-64 and macOS Intel remain experimental and frontend compatibility is unverified; Apple Silicon is not built. Save states and rewind are unsupported, and the frontend must support XRGB8888 video. See the [Racing design](RACING_DESIGN.md) for scope and future plans.

## 0.1.2 release notes — draft

Source preparation for the user-approved 0.1.2 version; this document is not a publication or a claim that release packages have been validated.

### Changes since 0.1.1

- Game-menu preferences persist across reset, exit and subsequent launches, including direct `.ctg` and no-content launches, when the frontend provides a writable save directory. Random preferences are saved as Random rather than as resolved values. The user confirmed persistence in RetroArch across reset and full exits.
- Shooting adds target speed, direction and blinking choices, including Random. Random choices resolve at match start or restart and reroll after successful hits, not misses. The user confirmed Random behavior after successful hits in RetroArch; other new settings still need individual frontend checks. Slow and Fast are approximations.
- The new **Vibration** option defaults to Off and provides optional controller rumble for human paddle hits and shots, excluding automatic serves and demos. It is a modern convenience, not original hardware behavior. Automated tests cover events and lifecycle; vibration and its default have not yet been confirmed in a real frontend with a supported controller.

### Limitations and validation

All games remain approximations, not verified original hardware behavior. Save states and rewind are unsupported. Preference persistence requires a writable frontend save directory. Existing user frontend confirmations do not verify a 0.1.2 release package. Windows x86-64 and macOS Intel remain experimental pending frontend validation; Apple Silicon is not built. The previously recorded successful CI run predates the 0.1.2 changes. See the [roadmap](ROADMAP.md) for detailed status and remaining checks.
