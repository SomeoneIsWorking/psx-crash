# Codemap

Where code lives in the Crash trilogy port. Capability state is in `docs/project-state.md`, feature hops in
`docs/features.md`, the evidence chain, symbol map and RE notes in each title's decomp (`external/crash-bandicoot-decomp`, `external/crash2-decomp`, `external/crash3-decomp`), atomic work in `docs/issues/`. A title's
guest addresses come from its decomp's symbol map (`exe::`, `titles/<title>/entry/executable_symbols.h`, plan 0001);
`titles/<title>/entry/facts.cpp` gives them their roles, and `titles/<title>/executable.json` identifies its disc.

Product path: `run.sh` → the framework main (`psxport_add_product`, target `crash_port`) →
`psx::host::ProductHost` over `crash::Catalog` (in-window picker; `pick crash1|crash2|crash3`) →
`TitleSession` → the title's `Runtime` → `crash::FrameDriver::stepFrame` on psxport's guest executor.

Frame loop: not owned. Each step runs the core loop iteration (`iteration` in each `entry/facts.cpp`) to GpuUpdate's VSync waits; each wait delivers `Timing::vsyncFields(0)` fields with their VBlanks there (issue 0031).

## Placement rules

- `titles/<title>/` holds what is measured out of one executable, in namespace `crash1`/`crash2`/`crash3`.
- `game/` holds behaviour proven common across the binaries (matching instructions or body hashes), in
  namespace `crash`. A title differs from the shared owner by subclass and virtual override only.
- Includes name the owning directory: `"runtime/runtime.h"` under `game/`, `"crash1/entry/runtime.h"` under
  `titles/`; psxport headers are bare.
- psxport (`external/psxport`, a link to the live checkout) owns the mechanism: the executor, override keys,
  stock libcd/VSync/pad classes, `Crt0Boot`, presentation. A title supplies addresses.

## Owners

| Owner | Path | What it owns |
|---|---|---|
| `crash::Runtime` | `game/runtime/runtime.*` | The shared `GameRuntime`: crt0 and C main's boot steps, stock `StockVSync`/`StockLibcd`/`StockPadBuffers` at the title's addresses, the boot and frame overrides, code-module landings, Record, the debug menu |
| `crash::TitleFacts`, `isCoherent` | `game/runtime/title_facts.h` | Every address the shared owners need from one executable, and the compile-time check each facts file asserts |
| `crash::Session`, `session(core)` | `game/runtime/session.*` | Per-Core state outside guest RAM: the `FrameCut` |
| `crash::completeOriginal`, `completeGuestCall` | `game/runtime/guest_calls.*` | A guest call an owner needs finished, run on past the turns it outlasts: an override's own original (a wait goes to the frame loop) or a call of the port's own (given up with a warning). Owners use these, never psxport's `...ToReturn` calls, which end the program (issue 0067) |
| `crash::warnOnce` | `game/runtime/warn_once.*` | One warning a message for the run: something did not match what was measured and the game goes on |
| `crash::libcd_init` | `game/boot/libcd_init.*` | Native libcd initialisation over the title's libcd state words |
| `crash::callback_boot` | `game/boot/callback_boot.*` | Native callback/event initializer; each BIOS leaf runs as guest code with its retail return address |
| `crash::gpu_watchdog` | `game/boot/gpu_watchdog.*` | libgpu queue-timeout bookkeeping on the host display counter (Crash 1 and 2; Crash 3's check differs and runs as guest code) |
| `crash::LeafCall`, `callLeaf` | `game/boot/leaf_call.h` | One guest leaf call from a native boot owner, at a return address inside the retail body |
| `crash::FrameDriver` | `game/frame/frame_driver.*` | One host frame: CoreLoop iteration to the transition, each guest VSync wait's fields (`Timing::vsyncFields`) delivered at the wait with their VBlanks, a `VSync(n)` anywhere else (the memory card code's 20 and 60 fields) sat out inside the frame (`Boundary::FieldPause`), CNT2 at its `SetRCnt` target, presentation commit; the perf meter's logic frame (game-logic, present) |
| `crash::FrameProgram`, `SceneTable` | `game/frame/frame_program.h` | A title's measured frame loop: CoreLoop, iteration, transition, GpuUpdate VSync sites, the loading swap, scene words, root-counter entries |
| `crash::FrameCut` | `game/frame/frame_cut.*` | Whether a sealed frame is a cut: a new scene from the guest scene id and request words, or a cut the title declared |
| `crash::CameraCuts` | `game/frame/camera_cuts.*` | Crash 2 and 3's camera cuts over a title's `CameraCutFacts` (`TitleFacts::cameraCuts`, owned by `crash::Session`): `Cam_Update`'s prepared cut once its go byte is set, its zone walk, and `Sys_LoadCheckpoint`, each declared to `crash::FrameCut` |
| `crash::EntranceSkip` | `game/frame/entrance_skip.*` | Crash 2 and 3: the event a skipped boss entrance sends, also sent as Tiny Tiger's plays out, whose platforms are late; a button held since the level opened skips nothing until it was let go |
| `crash::LoadRemoval` | `game/load/load_removal.*` | Loading removal (`PSXPORT_CRASH_LOAD_REMOVAL`): whether the frame's guest work is a level load (the guest's scene request pending at the frame's start, the scene id moved, a loader resumed from its loading-screen poll, the first frame); `crash::FrameDriver` delivers such a frame's fields undisplayed and presents one field, or none while the loader polls |
| `crash::DebugMenu` | `game/debug/debug_menu.*` | The title debug menu (psxport `TitleDebugMenu`): the warp catalogue (`scene 0xNN`) and `spawn <n>` over `SceneWarp`, refused until the game loop runs |
| `crash::CameraFlight` | `game/debug/camera_flight.*` | Crash 2's `zones` and `fly <zone> <path> <node>` commands: the camera sent over the level's own path links to any node and held there, to look at the sides of the picture |
| `crash::SceneWarp` | `game/frame/scene_warp.*` | The scene arrival: arms a scene id (and for `spawn`, the current scene at one of the level's spawn points, `FrameProgram::spawns`) and writes the request word at a frame boundary; refused before the loop runs, past 0x3C, on an empty scene-table row, past the level's spawn count, in the warp room (it picks its own spawn) and at a spawn the game never starts the level at (`SpawnPoints::carriedSpawns`) |
| `crash1::Runtime`, `crash1::facts` | `titles/crash1/entry/` | Crash 1's facts, its session (`crash1::Session` with the block pool) and frame driver |
| `crash1::FrameDriver` | `titles/crash1/frame/frame_driver.*` | The shared turn plus the BIOS `PadRead` word publication |
| `crash1::StickWalk` | `titles/crash1/input/stick_walk.*` | Crash walks at the left stick's own angle and push: they stand in `g_move_states`' entry while `Gool_ObjectPhysics` runs |
| `crash1::bios_pad_input` | `titles/crash1/input/bios_pad_input.*` | Crash 1's BIOS pad word `0x80057054` and Crash's byte order |
| `crash1::BlockPool` | `titles/crash1/render/block_pool.*` | The size-class cell lookup at `0x80015978` and its walk (issue 0020) |
| `crash1::WorldMargins` | `titles/crash1/render/world_margins.*` | The six `Gte_RTransformWorlds*` entries: after the retail call, the polygons the sort list left out that reach the canvas's margins are projected and drawn by the same routine in a `GuestRedraw`, each at its depth's slot but no nearer than its world's listed polygons end in the retail walk (the sky stays behind), linked before that slot's retail packets by `HostPackets::insertBefore` as margins-only packets (`PacketView::marginsOnly`), discarded when `Gpu_RResetOT` clears the table |
| `crash1::beach_dunes` | `titles/crash1/render/beach_dunes.*` | The port's own sand beside N. Sanity Beach's start, whose geometry ends just past the 4:3 view; `WorldMargins` draws it in the margins, in front of the sky only |
| `crash1::VertexViews` | `titles/crash1/render/vertex_views.*` | A world's vertices seen once each in host code: the depth the GTE would give, and which edges of the canvas and of the retail view each is past. `WorldMargins` takes listed polygons' depth from it and projects only the polygons it does not rule out |
| `crash1::clipNear` | `titles/crash1/render/near_clip.*` | Cuts a margin polygon with a corner beside or behind the camera to the part in view, texture and colour interpolated |
| `crash1::SkyMirror` | `titles/crash1/render/sky_mirror.*` | A sky world (WGEO header +0x1C set, fixed to the camera) carried on past both side edges as its mirror image; `WorldMargins` draws it in the sky's slot |
| `crash1::WorldSheet` | `titles/crash1/render/world_sheet.h` | Polygons of the port's own in the WGEO vertex and polygon format |
| `crash1::BoxHud`, `BoxTotals` | `titles/crash1/hud/` | The box counter Crash 1 lacks, as an option: a third counter object of the game's own HUD script with the crate's model, and the levels' totals read from the box screen's script on the disc (plan 0085) |
| `crash1::clearMargins` | `titles/crash1/render/margin_clear.*` | The sides of a wide picture cleared to black where the game draws no backdrop (its game over screen) |
| `crash1::ScreenSprites` | `titles/crash1/render/screen_sprites.*` | `Gte_RTransformSprite`: a translucent sprite wide enough for the whole 4:3 screen (bridge haze, factory steam) carried on into the margins as its mirror image |
| `crash1::DrawContext` | `titles/crash1/render/draw_context.*` | The current draw context's ordering table, primitive tail and buffer end, shared by `ObjectCull` and `WorldMargins` |
| `crash1::ObjectCull` | `titles/crash1/render/object_cull.*` | The screen test of `Gfx_CalcObjectMatrices` 0x800180CC in host code, its columns over the record canvas's (crash-bandicoot-decomp `docs/notes/screen-culls.md`); the original body resumes after it. An object only the canvas keeps is drawn by its caller in a `GuestRedraw` keeping only its packets, off the guest clock. Crash 1's world renderer has no screen test |
| `crash1::LogoSkip` | `titles/crash1/title/logo_skip.*` | Start on a boot logo stores the screen its GamOC object stores after its hold |
| `crash1::MenuContinue` | `titles/crash1/title/menu_continue.*` | The main menu's CONTINUE: GamOC state 8 changed while a save copy is held (`crash::WordPatch`), the row chosen, the copy loaded before the island map |
| `crash1::OptionsRow` | `titles/crash1/title/options_row.*` | The main menu's OPTIONS: GamOC state 8's two words changed while the menu's screen is up, the port's menu opened, the demo's wait held under it (plan 0066) |
| `crash1::GameSave` | `titles/crash1/save/game_save.*` | Every Card_SaveGlobals record kept as the newest host copy (`CardAutosave`), the autosave on arrival at the island map, the newest copy checked and loaded |
| `crash1::SaveScreens` | `titles/crash1/save/save_screens.*` | CardC's save and load screens as lists of saves: its option menu passed by, its words about saves, the place the list opens on |
| `crash1::title` | `titles/crash1/title/title_screen.*` | Crash 1's title engine words: the loaded and requested screen, the screen request global, the pressed-pad word |
| `crash::SpareLife` | `game/gool/spare_life.*` | Infinite Lives: the player script's death routine, found in the resident `WillC`, always finds a life and takes none; put back when the setting goes off |
| `crash::GameOptions` | `game/options/game_options.*` | The games' own options (music, effects, speakers, Crash 2's jetpack and box counter) as settings of the port and rows of its menu; the title's GOOL globals (`GameOptionFacts`) follow them at each frame start, but for the music while the game holds it lower itself (the talking heads, the pause) |
| The menu's look | `assets/menu/`, `cmake/crash_menu.cmake`, `tools/art/menu_art.py` | One overlay document and style for the three games, filled in per game with its name, rows and colours; each game's own frame and cursor, drawn by the script |
| `crash::EarlyFruit` | `game/gool/early_fruit.*` | Crash 2: the fruit the camera path lists for the next nodes, brought to life ahead for the wide picture (issue 0095) |
| `crash::HudPlacement` | `game/gool/hud_placement.*` | How far a HUD object moves into the wide picture's margin: its own side, its creator's shift for a digit or icon, for a pickup a share going from where it was spawned to its counter; the elements are each title's `crash::HudFacts` (`hud_facts.h`) |
| `crash::blackPausedMargins` | `game/render/pause_margins.*` | Crash 2 and 3: the sides of a wide picture, black while the pause screen shrinks the level |
| `crash::HudQueue` | `game/render/hud_queue.*` | Crash 2 and 3: the packets and texts each node of `Gfx_DrawObjects` drew, moved by `HudPlacement`'s shift (`crash1::ObjectWalk` does it for Crash 1) |
| `crash::BoxCounter` | `game/gool/box_counter.*` | Crash 2: the level's total behind the broken boxes, as an option (plan 0085) |
| `crash::WordPatch` | `game/gool/word_patch.*` | Words of a resident GOOL executable item changed and put back, each checked against the original |
| `crash::TextChange` | `game/gool/text_change.*` | Strings of a resident GOOL text animation replaced within the bytes they hold |
| `crash::GuestStackBuffer` | `game/runtime/guest_stack_buffer.h` | Guest bytes below sp for a native owner's guest calls |
| `crash::Session::frontEndFrame` | `game/runtime/session.h` | A title's front end at each frame start (Start skips, title menu, autosave), called by `crash::FrameDriver`; `armAutosave` backs the `autosave` debug verb |
| `crash2::Runtime`, `crash2::facts` | `titles/crash2/entry/` | Crash 2's facts: libpad buffers, code-module arena, scene table, the draw replay's `ReplayFacts`, the poses' `PoseFacts` and the title scene's `FrontEndFacts` |
| `crash::FrontEndFacts`, `crash::FrontEnd` | `game/front_end/front_end_facts.h`, `front_end.h` | A TitOC/GamOC title's (Crash 2, 3) logo hold words, menu change, save record layout and addresses; the session's save and menu owners built from them (`crash::Session::frontEnd`) |
| `crash::TitleObjects` | `game/front_end/title_objects.*` | The Obj_Spawn owner of the title scene's and the save screens' objects (TitOC, GamOC, menu rows, CardC), the GoolObject and entry words they read |
| `crash::FilmSkip` | `game/front_end/film_skip.*` | The cutscenes, demos and talking heads of the three games, the button that leaves each, and the stores that end a film without a pad test |
| `crash::LogoSkip` | `game/front_end/logo_skip.*` | Start on the boot logos: TitOC's hold compares, and the opening film's in IntOC, made against 0 |
| `crash::MenuContinue` | `game/front_end/menu_continue.*` | The title menu's CONTINUE: TitOC's menu changed while a save copy is held (`crash::WordPatch`), CONTINUE's row spawned, GamOC's request for the hub |
| `crash::OptionsRow` | `game/front_end/options_row.*` | Crash 2 and 3's pause menu OPTIONS: the `Gool_ChangeState` owner opens the port's menu in place of the options page's state (plan 0066) |
| `crash::GameSave` | `game/front_end/game_save.*` | The slot record built from the globals the hub's CardC saves, kept as the newest host copy (`CardAutosave`) on each arrival at the hub from a level, with the awards the hub has still to credit, and after each save by hand, loaded as CONTINUE opens the hub (Nsf_OpenLevel) |
| `crash::SaveScreens` | `game/front_end/save_screens.*` | The hub's CardC changed as it is spawned: every overwrite asked, card checks silent, words about saves (`crash::TextChange`) |
| `crash1::DrawSection` | `titles/crash1/frame/draw_section.*` | The replayed picture half of `CORE_Loop`: the render buffer's ordering table cleared and its primitive cursor reset as `Gpu_Update` leaves them, then `Gfx_UpdateMatrices` through the worlds and `Gool_UpdateObjects` (with `g_cur_lid_ro` 0x8, object logic, clear) to `Gpu_Update`'s `Audio_Update` |
| `crash1::DrawReplay` | `titles/crash1/frame/draw_replay.*` | Crash 1's in-betweens: psxport `ReplayFrame` over `crash::ReplayTracks`, sampled at `Gool_UpdateObjects`' return to `CORE_Loop`; a replay skips `Pad_Update` |
| `crash1::ListedPolygons` | `titles/crash1/frame/listed_polygons.*` | The sort list an in-between's world draw walks: the newest tick's, and each polygon only the tick before listed, after the one it followed there |
| `crash1::ObjectWalk` | `titles/crash1/frame/object_walk.*` | What the real `Gool_UpdateObjects` walk drew: each `Gool_ObjectTransform` with the object's record as its draw read it, by list; the sample and the replays run with those records put back (tree links kept), and a replay's list traversal over `GOOL_UpdateObject` draws the list's objects in the real order |
| `crash1::PoseBlend` | `titles/crash1/frame/pose_blend.*` | A vertex-animated object's pose in a replay, at `Gfx_TransformSvtx` and `Gfx_TransformCvtx`: the pose each object showed in the last real pass, blended t of the way to its newest (a frame the guest holds 2 to 4 ticks is reached evenly over the hold, in the real pass too while fps60 is on; origin, box and collision point linearly, position bytes unsigned, SVTX normal bytes signed, CVTX colour bytes unsigned) and written over that frame for the one call; a different model or vertex count draws the later frame |
| `crash1::ScreenEffects` | `titles/crash1/frame/screen_effects.*` | The screen shake and the fade overlay in a replay: `Gfx_UpdateMatrices` gets back the shake the newest tick's real call read (that call stepped it for the tick after), and `Gpu_Update`'s `Gpu_DrawOverlay` draws its fade t of the way from the last real tick's overlay |
| `crash1::frame_facts` | `titles/crash1/frame/frame_facts.h` | `CORE_Loop`'s call sites, the render buffer, frame flags, camera and object pool layout the replay reads |
| `crash::PoseBlend` | `game/replay/pose_blend.*` | Crash 2 and 3's `crash::QueuePoses` over a title's `PoseFacts` (`TitleFacts::poses`, owned by `crash::Session`): an object's pose in a t = 1/2 replay, at `Gfx_QueueObject`: its two ticks' vertex frames refetched (the title's pose fetch); when the four are at most two frames, that pair is queued with k quarters on the second; three or four frames queue the pair that differs with the other beside it, a quarter on each frame; keyed by the queued packet; two poses of neither one model (the block's entry, opened by the pose fetch) nor one set of frames queue the later alone |
| `crash::MorphReader` | `game/render/morph_reader.*` | The unlit morph vertex reader (Crash 2 `func_8003ED14`, Crash 3 0x8003E0FC, one routine whose sum Crash 3 scales 8x; `MorphFacts`) in host code with quarter weights on the packet's two frames and on a second pair of the same model read in step beside them (the title's stream opener opens both; 2 and 2 on the packet's pair is the retail sum), charging the retail path's instructions to the guest clock (the lit readers stay guest code, plan 0002), and the title's morph draw steps, which set a replay packet's weights and its box at the same weights |
| `crash::DrawnRuns` | `game/replay/drawn_runs.*` | Since which tick each object has been drawn without a gap since its `Obj_Init`; an object hidden the tick before has no place to move from, so `ReplayTracks` draws it as it is now |
| `crash::ReplayTracks` | `game/replay/replay_tracks.*` | The camera, object-pool and player tracks every Crash replay blends (position and angles by motion, a scale stepping on a flip, x stepping by a title's `blinkStep`, the animation stepping), from a title's `TrackFacts` |
| `crash::DrawReplay` | `game/replay/draw_replay.*` | Crash 2 and 3's in-betweens over a title's `ReplayFacts` (`TitleFacts::replay`): psxport `ReplayFrame` over the tracks, the view entry and the fade, sampled at `Sys_BeforeDrawObjects`; owned by `crash::Session` |
| `crash::DrawSection` | `game/replay/draw_section.*` | The replayed picture half of `Sys_MainLoop`: `Gfx_ResetFrame`, `Gfx_UpdateView` to the end of frame's sound update, objects queued by `Obj_UpdateAll` with `g_FrameFlags` 0x8 (object logic) clear, in the real walk's order (crash2-decomp `docs/notes/frame-loop.md`); the objects before the world while Crash 3's `ObjectsFirst` flag is set (crash3-decomp's notes, The other order) |
| `crash::FadeLevel` | `game/replay/fade_level.*` | The screen fade in a replay: `Gfx_DrawFade`'s quad at the grey t of the way between the two ticks' quads (the end of frame steps the fade word before it draws it) |
| `crash::ObjectWalk` | `game/replay/object_walk.*` | The objects the real `Obj_UpdateAll` queued, in its walk's order, each with its record as its queue read it, which the sample and the replays run from; a replay's `Obj_ForEachList` runs `Obj_Update` on them instead of walking the lists the logic left; `Gfx_QueueObject` hands each queue to the title's `QueuePoses` |
| `crash::ViewEntry` | `game/replay/view_entry.*` | What the view and the world read that moves within the frame, recorded at each real `Gfx_UpdateView` and put back for a replay's: the screen shake, streak scroll, wave heights and lamp objects blended; the wake's points, the scripts' globals and the scratchpad as they were |
| `crash::ScriptLines` | `game/replay/script_lines.*` | Crash 3's lines a script links into the ordering table while it runs (GOOL op 0x51), noted in the real walk and drawn again in a replay |
| `crash::world` | `game/render/world_*` | The world renderer (Crash 2 `Gfx_DrawWorlds` 0x80041E5C, Crash 3 0x80040ED8) in host code, one implementation over a title's `world::Title` (entry, guest calls, frame and scene layout, vertex scale, depth formula, link tails, retail instruction counts): the dispatcher (`world_renderer`), the polygon's state, texture lookup and link tails (`world_pass`), the default projectors and drawers (`world_default`), the modes both titles have, sway, pulse and glow, over the title's `SwayFacts`/`PulseFacts`/`GlowFacts` (`world_modes`); the packed screen test over the record canvas's columns (`recordCanvasColumns`) and the ordering table's head link, shared with the other world drawers (`world_screen`); charges a margin-only polygon as the retail cull did; at 16:9 the loaded worlds' polygons the sort list leaves out that reach a margin (`world_margins`: a host pre-filter over each vertex's reach under the mode, then the mode's own steps in a `GuestRedraw`, off the guest clock), drawn by `HostPackets::insertBefore` as margins-only packets (`PacketView::marginsOnly`) at their depth's slot but no nearer than their world's listed polygons were linked, discarded when `Gfx_ResetOt` rebuilds the table; a world whose page is not in memory is left out (issue 0064), and a level's closed first room (`Title::rooms`) leaves out the backdrop's |
| `crash2::WorldRenderer` | `titles/crash2/render/world_*` | Crash 2's `world::Title` and registration (`world_renderer`), its own colour and vertex modes (`world_modes`) and the light around Crash (`world_light`) |
| `crash3::WorldRenderer` | `titles/crash3/render/world_*` | Crash 3's `world::Title` and registration (`world_renderer`) and its underwater mode (`world_underwater`) |
| `crash::mirrorEdges` | `game/render/edge_mirror.*` | The polygons near a 4:3 edge linked again as their mirror image across it, behind everything else and in the margins only; each title lists the levels whose geometry ends inside a wide picture |
| `crash::world::linkedWorlds` | `game/render/linked_worlds.*` | On a side path (`Title::pathZones`, `sideZones`), the loaded worlds of the linked zones that the current zone does not name, given spare scratchpad blocks so the margins draw them before the zone changes |
| `crash::ObjectMargins` | `game/render/object_margins.*` | Crash 2 and 3: the objects wholly or partly past the 4:3 columns, their nodes of the queue drawn again for that side only |
| `crash::setFarColour` | `game/render/far_colour.*` | Crash 2: the far colour of an untinted shiny object's packet, which `Gfx_QueueObject` leaves as an earlier packet had it |
| `crash::EffectVoices` | `game/audio/effect_voices.*` | Crash 2 and 3: with all effect voices busy, the least important sound plays on in a voice of psxport's beside the 24 (`psx::audio::spu::keepPlaying`) and the new one takes its place |
| `crash::collectMoved` | `game/render/moved_margins.*` | What a drawer linked when run again with the picture moved, moved back and put in as margins-only packets (`crash3::SceneMargins`) |
| `crash::LevelFile` | `game/panel/level_file.*` | A level's NSD and NSF read straight from the disc, entry by entry, without a guest |
| `crash::ArtStage` | `game/panel/art_stage.*` | Models (`crash::Mesh`, `mesh.h`) placed before a camera as psxport's `ArtScene`: texture pages, projection, ordering-table order, stars |
| `crash::readStripModel` | `game/panel/strip_model.*` | Crash 2 and 3's packed strip models in one pose as a `crash::Mesh` |
| `crash1::readObjectModel`, `crash1::addTilePicture` | `titles/crash1/panel/object_model.*`, `tile_picture.*` | Crash 1's object models with their light, and the title engine's tile pictures |
| `crash1::titleArt`, `crash2::titleArt`, `crash3::titleArt` | `titles/crash*/panel/title_art.*` | The title selection's still of each title screen: which entries and frames, their places, the camera |
| `crash::ListedCover` | `game/render/listed_cover.*` | Which slot shows at a point of the 4:3 picture, so that a left-out world polygon reaching into it goes behind |
| `crash3::mirrorSky` | `titles/crash3/render/far_mirror.*` | The same for the levels without a world: the untextured polygons of the ordering table's farthest slot, where the sky object is |
| `crash3::SceneMargins` | `titles/crash3/render/scene_margins.*` | `Gfx_DrawTerrain`, `Gfx_DrawStars` and `Gfx_DrawBuoys`: run again in a `GuestRedraw` with OFX moved a margin each way; what those runs drew past the 4:3 columns goes into the margins as host packets |
| `crash3::fillNearGround` | `titles/crash3/render/near_ground.*` | The ground cells close to the camera that `Gfx_DrawTerrain` cannot name in a packet, cut to the picture and drawn as host triangles |
| `crash1::SpareColumn` | `titles/crash1/title/spare_column.*` | The title pictures' 33rd column of tiles, past the picture's end, left out of the walk |
| `crash3::WaterGrid` | `titles/crash3/render/water_grid.*` | The jet-ski levels' sea, the water grid 0x80043FFC with its row, vertex and cell routines, in host code (crash3-decomp `docs/notes/water-grid.md`): the retail walk, charged to the guest clock, then at 16:9 a walk over the canvas's columns (`world_screen`) that draws only the cells the retail test culls, with the scratchpad and GTE put back |
| `crash3::Runtime`, `crash3::facts` | `titles/crash3/entry/` | Crash 3's facts: no GPU watchdog override, libpad via the title's own SIO, code-module arena, scene table, the draw replay's `ReplayFacts` and the title scene's `FrontEndFacts` |
| `crash::Catalog`, `createCatalog` | `product/catalog.*` | The product's three identities and runtimes, provisioned under `scratch/bin` |
| tools | `tools/` | Provisioning, executable verification, launcher, the verifier, the trailer's takes (`trailer.py`) |
| `tests/pose_model_switch.py` | `tests/` | A hidden spin in Crash 2 and 3: a tick that changes the model is never drawn as a mix of the two (issue 0078) |

## The frame turn

| Hop | Owner |
|---|---|
| product spine | `ProductHost` → `TitleSession`: `admitExecutable` → `Runtime::registerOverrides` → `startProgram` |
| one host frame | `crash::FrameDriver::stepFrame`: first frame enters CoreLoop with the initial scene, later frames resume at `iteration.begin` |
| boundary | the guest's VSync call returning to a measured GpuUpdate site or to Crash 1's loading swap (`FrameProgram::loadingSwap`), or the transition override at the GpuUpdate return (Crash 1 and 3) or the empty stub after it (Crash 2) |
| skipped waits | Crash 3's GpuUpdate limiter (`FrameProgram::limiter`) skips both waits; `deliverSkippedWaits` delivers the fields up to the next VBlank; any other wait-less frame gets the same and a warning |
| per display field | `deliverField` → CNT2 service → `SpuAudio::frame` |
| presentation | psxport `FramePresenter::commit`; Record widens the canvas at 16:9 and keeps the retail centre |

## Input, CD, widescreen

| Concern | Owner |
|---|---|
| host pad | psxport `Pad`, serviced by `LogicFrame::begin` at the top of `stepFrame` |
| Crash 1 pad | `crash1::FrameDriver::publishInput` before retail `PadUpdate` |
| Crash 2 pad | `crash::Runtime::deliverPad` → `StockPadBuffers` |
| Crash 3 pad | the title's own libpad SIO path over psxport's SIO device |
| actions, keys, touch buttons | `titles/<title>/input/controls.*` (`docs/controls.md` says why) |
| Crash 3's machines and bazooka sight | `titles/crash3/input/play_controls.*`: `playControls` changes the pad's buttons before the guest reads them; `nameButtons` names L2 and R2 in texts |
| button pictures in texts | `crash::PromptIcons` (`game/input/prompt_icons.*`) over each title's `PromptFacts` (`entry/facts.cpp`): the string and glyph drawers mark the packets, psxport's `OutlineGlyphs` draws the icon |
| stock libcd | `StockLibcd` bound in `crash::Runtime::registerOverrides`; CD reads are synchronous |
| level code | `crash::Runtime::stockCdReadLanded` → `publishStockReadLanding` over the title's arena |
| widescreen | `crash::Runtime::guestWidescreenProjection` (stock aspect policy); the world's column cull is widened in `crash::world` (Crash 2 and 3); Crash 3's water grid in `crash3::WaterGrid`; not yet widened: Crash 1's world and the object culls (Crash 2 box test 0x80041D14, Crash 3 box test `D_8003DEF4` and model drawers; crash2-decomp and crash3-decomp `docs/notes/screen-culls.md`, issue 0030) |

## Where does it go?

| Responsibility | Owner |
|---|---|
| A new measured address for every title | a `TitleFacts` field, filled in each `titles/<t>/entry/facts.cpp` from the decomp's map (named there first) |
| Behaviour only one title has | that title's `Runtime` override or session subclass under `titles/<t>/` |
| A native override | `psx::cpu::installNativeOverride` from the owning module's `registerOverride(s)` |
| Executor, presentation, stock library mechanics | psxport |
| Capability, measured facts, blockers | `docs/project-state.md`, the decomp's `docs/`, `docs/issues/` |
