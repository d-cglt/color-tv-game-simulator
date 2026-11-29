# Color TV-Game Simulator — Libretro core (draft)

Color TV-Game Simulator is an independently developed, MIT-licensed Libretro core. It simulates 15 provisional Color TV-Game 6/15 variants, Racing 112 and a Game 1-style Block Kuzushi prototype. The core supplies the game logic; it is not an original-hardware emulator or an official Nintendo product. Gameplay, sound, presentation, historical identities and console assignments are approximate or unverified. **Original** and **Variant** are project labels, not claims about historical primacy; the `6 + 15` designation is unverified. See the project's [research notes](https://github.com/d-cglt/color-tv-game-simulator/blob/main/docs/RESEARCH.md).

## Getting started

1. Load a compatible `colortvgame_libretro` library in your Libretro frontend, such as RetroArch.
2. In RetroArch, select **Start Core** without content to open the game selector. Choose a game, adjust its launch-menu settings and select **START**.
3. Alternatively, load a `.ctg` selector as content to open that game's launch menu directly. No ROM, BIOS or original console assets are needed.

Frontend menus and paths vary. The optional [core information file](https://github.com/d-cglt/color-tv-game-simulator/blob/main/docs/CORE_INFO.md) is installed separately and is not included in the existing core artifacts. Its presence does not mean this core is available from the Libretro Core Downloader.

### Platforms and testing

The repository's CI is configured to build and run tests for Linux x86-64, experimental Linux ARM64, Windows x86-64 and macOS Intel (x86-64); Apple Silicon is not built by that workflow. Linux ARM64 does not establish Raspberry Pi, Recalbox or RetroPie compatibility. Windows and macOS artifacts are experimental and have not been validated in a real frontend. Linux has had a bounded RetroArch smoke test and limited user play testing; automated tests use a simulated frontend. The user confirmed the locally packaged Linux x86-64 0.2.1 core in RetroArch; final CI-built release artifacts have not been independently confirmed in a frontend. Match the frontend and core architectures, and check runtime libraries, sandbox access and OS security restrictions. A successful build does not guarantee frontend compatibility. See the project [README](https://github.com/d-cglt/color-tv-game-simulator#github-actions-builds) for the recorded validation and artifacts.

## Content and selectors

A `.ctg` file is a project-defined selector, **not a ROM**: exactly five bytes, ASCII `CTG1` followed by a single ID from 0 to 16. Other lengths, magic values and IDs are rejected. IDs 0–14 select the 15 existing variants; ID 15 selects Racing 112 as one console entry, not 112 separate games. Racing needs a core with Racing integration, such as 0.1.3 or newer. ID 16 selects Block Kuzushi and requires a core with that prototype; earlier cores reject it. See the [content format](https://github.com/d-cglt/color-tv-game-simulator/blob/main/docs/CONTENT_FORMAT.md) for the complete ID table and historical naming caveats.

The older [0.1.4 selector archive](https://github.com/d-cglt/color-tv-game-simulator/releases/download/v0.1.4/colortvgame-0.1.4-selectors.zip) contains IDs 0–15, not Block Kuzushi. The planned 0.2.2 selector archive contains 17 selectors (IDs 0–16); it is not yet a published asset. Alternatively, to generate named selectors, open **Quick Menu → Core Options**, change **Generate game files** from **Ready** to **Generate**, then resume the core. The core writes to `Nintendo Color TV-Game` under the frontend's system directory and reports created, existing and failed counts. The directory must be available and writable; there is no fallback. Existing paths are skipped, not overwritten; a failed write may leave a partial file that must be removed before retrying. The core asks the frontend to reset the option to Ready; if it cannot, reset it manually. A saved Generate value does not trigger generation at startup: change it to Ready and then Generate again. Older A/B filenames can be ambiguous across versions; inspect the encoded ID rather than relying on the name. Existing files are not renamed or migrated.

## Controls

These are Libretro RetroPad controls; physical controller and frontend keyboard bindings depend on the frontend configuration. The project's Linux launchers provide their own temporary keyboard mapping, which does not apply to manual launches. The core also polls some keyboard keys directly when the frontend delivers keyboard input.

| Context | Control |
| --- | --- |
| Menus | D-pad navigates and changes settings; A confirms, B goes back. After the idle demo hides a menu, input first restores it without activating a selection. |
| Rally games | Each player's D-pad or left stick moves their paddle. Choose two players or one player with an AI opponent in the launch menu. |
| Shooting | P1 D-pad or left stick aims; A or Y fires. In manual target mode, P2 D-pad or left stick controls the target. |
| Block Kuzushi | P1 Left/Right or left-stick horizontal moves the paddle; A or Y serves. BALLS selects 3, 5 or 7. The prototype's post-second-bank behavior and physics are provisional. |
| Racing | Each player steers with their own D-pad left/right or left-stick horizontal axis. In one-player mode P1 L2 selects the LOW lever position and R2 selects HIGH: LOW is always low speed, while HIGH uses the launch menu's Low/Medium/High SPEED switch. Holding does not repeat; both held together cancel shifting, and the selection stays after release. In two-player mode the shared SPEED switch fixes speed; P2 has steering controls only. Analog deflection controls steering rate; releasing the stick holds position. |
| During play | Start opens the pause menu (resume, restart, exit). Frontend Reset returns to the game's launch menu. |

In rally games and Shooting, stick deflection outside the inclusive 8192 deadzone sets a proportional movement rate, reaching the normal digital speed at full deflection; small movements accumulate over frames. Releasing the stick stops movement. Rally paddles and the shooter stop at their bounds; the manual Shooting target continues to wrap as before. Active analog deflection takes precedence over RetroPad directions, including frontend-generated analog-to-digital directions; center the stick to use the D-pad at full speed. Direct Shooting W/S overrides the stick. AI, demos, automatic targets and menu navigation retain their existing behavior.

Frontend input descriptions are shared across all games and modes; a label describes the control's applicable uses, not an extra binding. P1 A is `Confirm/Fire`, B `Menu back`, Start `Pause / resume`, Y `Fire (Shooting)`, L2 `Low gear (Racing 1P)`, and R2 `High gear (Racing 1P)`. P1 up/down are `P1 paddle/aim up` / `P1 paddle/aim down`, left/right are `P1 steer left` / `P1 steer right`, and left-stick vertical/horizontal axes are `P1 paddle/aim` / `P1 steering`. P2 up/down are `P2 paddle/manual target up` / `P2 paddle/manual target down`, left/right are `P2 steer left` / `P2 steer right`, and left-stick vertical/horizontal axes are `P2 paddle/manual target` / `P2 steering`. Shooting target control requires manual mode; the gear controls apply only to one-player Racing. Frontend display of analog descriptors can vary.

Direct keyboard input includes arrow keys for menu navigation, Enter to confirm, Escape to go back, and P for pause. Racing accepts Left/Right or A/D for steering; Shooting accepts W/S to aim and X or Space to fire. Block Kuzushi uses Left/Right and X or Space to serve. RetroArch may intercept keys or map them to RetroPad inputs, so actual behavior depends on frontend configuration.

Rally menus provide speed, paddle sizes and winning score (5–30, default 15); rally games also offer one-player AI difficulty. Shooting has a separate shot limit and manual or automatic target and direction settings. Random Shooting choices resolve at match start or restart and after successful hits. The selector and game menus show previews reflecting applicable game options; after 10 seconds idle the menu hides, and input restores it. Preview randomness is independent of gameplay, although Racing carries the preview road and traffic layout into the race, with the player centered in the selected lane.

Shooting's **TARGET MOVE** defaults to Normal, and direction includes Bounce. **TARGET SIZE** offers Large, Small and Random; **SHOTS SPEED** below it offers Low, High and Random independently of rally speed. With Original features mode off, Low shot speed uses a small shooter and High a large shooter. With the mode on, target size controls both shooter and target independently of shot speed. Random target size is resolved at match start or restart and after successful hits, not on misses or every frame.

## Core options

Change these in the frontend's core options; saved frontend settings can override the defaults below. With Libretro v2 category support, the core requests **Video** (Color, RF filter, RF signal quality), **Audio** (Shooting fire sound, Demo sounds, Stereo), and **Gameplay** (Vibration, Original features mode, Rebound behavior, Anti-stalemate). Selected game at start, Lock direct-launched game, Demo game rotation, and Generate game files are uncategorized, in that order. The frontend controls presentation, ordering, and any icons; some frontends may display unknown categories differently or show a flat list. Frontends without category support, including v1/v0 frontends, receive a flat list in that same order: Video options, Audio options, Gameplay options, then the uncategorized options. Option keys and values are unchanged, so existing frontend-saved settings remain compatible.

| Option | Default | Behavior |
| --- | --- | --- |
| Generate game files | Ready | Switch to Generate to write named selectors as described above. |
| Lock direct-launched game | Off | On confines a `.ctg` session to the loaded game. Return is hidden on its launch menu and Back does nothing while locked. Pause and result Exit return to that launch menu, not the frontend. Use the frontend to close content or disable the option to reach the selector. No-content sessions are unaffected. Changes apply immediately: enabling it after switching games returns to the loaded game's launch menu and ends the current match. Reset retains the loaded selector; loading different content establishes a new lock target. |
| Original features mode | Off | Restricts rally and Shooting settings while preserving stored choices; see the game manual. Takes effect live, restarting an active rally or Shooting match. Racing settings remain available. Stereo, Vibration and Shooting fire sound remain visible but are forced off; their current frontend values take effect when the mode is turned off. Anti-stalemate remains available. The frontend persists this option. |
| Vibration | Off | Optional rumble on paddle hits, Shooting fire, Racing collisions and BAD ROAD wiggle movements; requires frontend and controller support. |
| Shooting fire sound | On | Use the wall-collision sound when firing in Shooting gameplay and previews. Off matches the original console's silent firing. |
| Demo sounds | On | Sound in menu previews; independent of gameplay audio. |
| Stereo | No | Yes enables an optional modern positional stereo approximation for gameplay and preview events. Changes apply immediately; No preserves the original mono output. Racing's shared two-player engine and start signal stay centered; simultaneous shared effects use the average event position. |
| Selected game at start | Last used | No-content selector starts on the last successfully saved and readable manual selection, First, or Random. Direct content selects its own game. |
| Demo game rotation | Random every 15 seconds | Idle selector rotates randomly, sequentially every 15 seconds, or not at all. Launch menus do not rotate. |
| Rebound behavior | Hit position | Choose hit position or last paddle movement as an approximate rebound model. |
| Anti-stalemate | On | Adds a small angle on the third consecutive horizontal paddle rebound; applies to competitive games and previews. |
| Color | On | Off renders the core image in grayscale. |
| RF filter | Off | Enables an approximate signal effect, before grayscale conversion. |
| RF signal quality | 100% | 0–100% in 10% steps; lower quality adds bleed and noise. Has no effect with the filter off. |

## Geometry and timing

The core reports 320 × 240 base and maximum dimensions, a 4:3 aspect ratio, 60 frames per second and 48,000 Hz audio.

## Persistence

Game-menu preferences, including speed, paddle sizes, score and shot limits, opponent mode, Shooting settings and Racing mode and switches, are stored in `colortvgame-preferences` in the frontend's save directory. Random preferences are stored as Random. Persistence across resets, exits and direct-content or no-content launches requires successful writes and the same readable save directory on subsequent loads. The last manually highlighted selector entry is stored separately in `colortvgame-last-game`; direct launches and automatic demo rotation do not update it. If saving fails, a later load can read an older selection; if the file cannot be read, Last used falls back to the first game.

The current core reads preference formats 1–9 and writes version 9; 0.1.9 reads version 9 and ignores but preserves the unknown BAD ROAD setting; 0.1.8 and earlier cannot read version 9; 0.1.8 ignores it and retains current or default settings, and a later menu change may overwrite it. Back up `colortvgame-preferences` before upgrading if you may downgrade, and restore it for the older core; changes made after the backup will not be retained.

Version 9 is `CTGP` followed by byte 9 and zero or more entries: a little-endian 16-bit ID, a little-endian 16-bit payload length, and that many payload bytes. IDs 5–33 correspond to the former fixed-record byte offsets; ID 34 is BAD ROAD, ID 35 is ICE HOCKEY, and ID 36 is the Block Kuzushi ball-count index. These known entries have one-byte values. Missing or invalid known values use factory defaults. Invalid known entries are retained until their setting is explicitly changed; unknown IDs and their payloads are ignored but retained through menu saves, resets, unloads and reloads; their ordering relative to known entries may change. Duplicate IDs, truncated entries and records over 65,536 bytes are rejected as a whole, leaving current session settings intact. Invalid legacy records are likewise rejected; rejected records cannot be merged and a later successful menu save may replace them. The writer emits known fields and retained opaque entries; if they would exceed the limit the save fails rather than discarding them. Future versions must retain this version-9 framing and stable ID meanings for this preservation guarantee; unknown format versions are rejected. External edits while a game is loaded are not merged.

The frontend must provide an available, writable save directory. Save failures are reported; menu preferences remain in memory for the session. These files are distinct from frontend-managed core options and are not save states. The project reports a user-confirmed RetroArch persistence check across resets, exits and direct/no-content launches; other frontend behavior may differ.

## Racing 112

Racing is one selectable entry with one-player spacious and narrow road modes and a two-player mode. MORE CARS adds a second opponent; WALL CRASH enables provisional boundary collisions and CAR PATH selects straight or zigzag traffic. BAD ROAD adds dirt stretches and steering wiggle; the user confirmed its spacing, dirt border color, preview, and vibration on exiting dirt in RetroArch, as well as rumble on dirt. The user confirmed MORE CARS, WALL CRASH, the latest zigzag changes and settings migration in RetroArch; spacing in narrow and two-player modes remains provisional. Two-player mode has side-by-side tracks, a green road and green player cars, one opponent by default and independent scoring per lane. Its colors approximate reference material; they are not verified hardware colors. In two-player mode, both lanes accelerate together at the start to the speed selected by the shared Low/Medium/High SPEED switch. In one-player mode the car automatically accelerates after startup and impacts. Steering, speed behavior, scoring, timing and presentation are provisional approximations. Earlier one-player Racing play and steering and two-player scoring and behavior were confirmed in RetroArch; this does not validate the final 0.2.0 release packages. The seven reported configuration groups and four binary switches are selectable (112 combinations); one-player low/low gearing is additionally selectable. Historical numbering is not implemented, and historical behavior and frontend paths remain unverified. The Racing diagnostic fixed-score display uses both left and right values in two-player mode and the left value in one-player mode. See the [Racing design](https://github.com/d-cglt/color-tv-game-simulator/blob/main/docs/RACING_DESIGN.md).

## Frontend features and scope

The frontend must support XRGB8888 video. Save states, rewind, cheats and Libretro memory saves are not implemented; the games are designed for short sessions. Menu preferences are persisted separately as described above.

This is a simulator, not verified original hardware behavior. AI, modern rumble, anti-stalemate and RF effects should not be taken as historical claims. Availability and interactive testing vary by platform; the project does not claim upstream Libretro distribution or acceptance.

## Playlists

Selectors can be loaded manually. Automatic scanning, thumbnails and Explore metadata should not be assumed to work for these project-defined selectors without appropriate database entries, artwork and testing. See RetroArch's [playlist guide](https://docs.libretro.com/guides/roms-playlists-thumbnails/) for manual playlists and scanning.
