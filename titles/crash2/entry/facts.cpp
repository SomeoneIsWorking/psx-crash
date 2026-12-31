#include "crash2/entry/facts.h"

#include "crash2/entry/executable_symbols.h"
#include "front_end/title_objects.h"
#include "host_input.h"

#include <array>

namespace crash2 {
namespace {

// The word holding the player's object.
constexpr std::uint32_t kPlayer = exe::g_Player;

constexpr psx::game::Crt0Image kCrt0{.entry = exe::__SN_ENTRY_POINT};

// CD_init 0x800482BC (decompiled) resets the callbacks, status, last command and sync bytes; this libcd
// has no command workspace.
constexpr crash::libcd_init::Program kLibcdInit{
    .initialize = {exe::CD_init, exe::CD_init + exe::CD_init_size},
    .lastSyncCallback = exe::LibcdInitLastSyncCallback,
    .lastReadyCallback = exe::LibcdInitLastReadyCallback,
    .lastStatus = exe::LibcdInitLastStatus,
    .lastResult = exe::LibcdInitLastResult,
    .lastCommand = exe::LibcdInitLastCommand,
    .pendingCommand = exe::LibcdInitPendingCommand,
    .commandWorkspace = 0u,
    .commandWorkspaceWords = 0u,
    .syncStatus = exe::LibcdInitSyncStatus,
};

constexpr psx::cd::StockLibcd::Entries kStockLibcd{
    .read = exe::CdRead,
    .readSync = exe::CdReadSync,
    .control = exe::CdControl,
    .controlFire = exe::CdControlF,
    .sync = exe::CD_sync,
};

// FUN_80036164 calls the same BIOS leaves in the same order as Crash 1's initializer; its handles land
// in gp-relative slots 0x224..0x250.
constexpr crash::callback_boot::Program kCallbackBoot{
    .initialize = {exe::Save_InitCard, exe::Save_InitCard + exe::Save_InitCard_size},
    .enterCritical = exe::EnterCriticalSection,
    .openEvent = exe::OpenEvent,
    .exitCritical = exe::ExitCriticalSection,
    .closeEvent = exe::EnableEvent,
    .initializePad = exe::InitCARD,
    .startPad = exe::StartCARD,
    .changeClearPad = exe::_bu_init,
    .handleOffsets = {0x224u, 0x228u, 0x22Cu, 0x230u, 0x240u, 0x244u, 0x24Cu, 0x250u},
};

constexpr crash::gpu_watchdog::Program kGpuWatchdog{
    .start = {exe::set_alarm, exe::set_alarm + exe::set_alarm_size},
    .check = {exe::get_alarm, exe::get_alarm + exe::get_alarm_size},
    .deadline = exe::GpuWatchdogDeadline,
    .pollCount = exe::GpuWatchdogPollCount,
    .queueRead = exe::GpuWatchdogQueueRead,
    .queueWrite = exe::GpuWatchdogQueueWrite,
    .statusPointer = exe::g_GpuStatReg,
    .dmaAddressPointer = exe::g_GpuDma2MadrReg,
    .dmaControlPointer = exe::g_GpuDma2ChcrReg,
    .dmaPriorityPointer = exe::g_GpuDpcrReg,
    .lastCallback = exe::GpuWatchdogLastCallback,
    .lastPayload = exe::GpuWatchdogLastPayload,
    .lastArgument = exe::GpuWatchdogLastArgument,
    .criticalToken = exe::GpuWatchdogCriticalToken,
    .diagnosticFormat = exe::GpuWatchdogDiagnosticFormat,
    .callbackFormat = exe::GpuWatchdogCallbackFormat,
    .log = exe::printf,
    .critical = exe::SetIntrMask,
};

// The scene table is FUN_80014C68 and FUN_800123F0's row source: sector, byte size, end sector per id.
constexpr crash::FrameProgram kFrame{
    .coreLoop = {exe::Sys_MainLoop, exe::Sys_MainLoop + exe::Sys_MainLoop_size},
    .initialScene = 0x3Cu,
    .iteration = {exe::Sys_MainLoop + 0x48u, exe::Sys_MainLoop + 0x5C4u},
    .transition = {exe::Sys_AfterFrame, exe::Sys_AfterFrame + 0x8u},
    .transitionReturn = exe::Sys_MainLoop + 0x5C4u,
    .gpuUpdate = {exe::Gfx_EndFrame, exe::Gfx_EndFrame + exe::Gfx_EndFrame_size},
    .firstVSync = exe::Gfx_EndFrame + 0x3DCu,
    .afterFirstVSync = exe::Gfx_EndFrame + 0x3E4u,
    .secondVSync = exe::Gfx_EndFrame + 0x40Cu,
    .afterVSync = exe::Gfx_EndFrame + 0x414u,
    .limiter = std::nullopt,
    .loadingSwap = std::nullopt,
    .loaderPoll = std::nullopt,
    .doneAddress = exe::g_Quit,
    .sceneIdAddress = exe::g_LevelId,
    .sceneRequestAddress = exe::g_LevelRequest,
    .sceneTable = {exe::g_LevelFiles, 0x3Du, 12u, 0x1FFFFu},
    // g_LevelHeader (NsdLevel), the spawn index func_8001F9C4 starts the level at, its warp-room level and the
    // indices the C and GOOL code store for other levels (crash2-decomp docs/notes/spawn-index.md).
    .spawns = crash::SpawnPoints{.levelHeader = exe::g_LevelHeader,
                                 .spawnIndex = exe::g_SpawnIndex,
                                 .levelIdOffset = 8u,
                                 .warpRoomLevel = 2u,
                                 .carriedSpawns = 2u},
    .rootCounterIncrement = exe::Sys_TimerHandler,
    .setRootCounter = exe::SetRCnt,
    .startRootCounter = exe::StartRCnt,
    .stopRootCounter = exe::StopRCnt,
};

// libpad InitPAD receive buffers, one per port.
constexpr psx::input::StockPadBuffers::Layout kPadBuffers{.slot0Buffer = exe::g_Pads,
                                                          .slot1Buffer = exe::PadBuffersSlot1Buffer};

constexpr psx::host::TitleIdentity kIdentity{
    .displayName = CRASH_EXE_TITLE,
    .serial = CRASH_EXE_NAME,
    .slug = "crash2",
    .fileSize = CRASH_EXE_EXPECTED_SIZE,
    .sha256 = CRASH_EXE_SHA256,
    .entry = CRASH_EXE_ENTRY,
    .globalPointer = CRASH_EXE_GP,
    .textAddress = CRASH_EXE_TEXT_ADDRESS,
    .textSize = CRASH_EXE_TEXT_SIZE,
    .stackAddress = CRASH_EXE_STACK_ADDRESS,
    .stackOffset = CRASH_EXE_STACK_OFFSET,
    .discEnvVar = "PSXPORT_CRASH2_DISC",
    .discExecutablePath = CRASH_EXE_NAME,
    .discCrc32 = "395C0916",
};

// The draw replay: names and sites from external/crash2-decomp (config/symbol_addrs.txt, docs/notes/frame-loop.md).
constexpr crash::ReplayFacts kReplay{
    .mainLoop = exe::Sys_MainLoop,
    .viewCall = exe::Sys_MainLoop + 0x368u,
    .objectsStop = exe::Sys_MainLoop + 0x580u,
    .drawObjects = exe::Sys_MainLoop + 0x594u,
    .endFrameStop = exe::Sys_MainLoop + 0x5B4u,
    .sampleStub = exe::Sys_BeforeDrawObjects,
    .objUpdateAll = exe::Obj_UpdateAll,
    .resetFrame = exe::Gfx_ResetFrame,
    .endFrame = exe::Gfx_EndFrame,
    .endFrameArgument = std::nullopt,
    .endFrameDeviceTail = exe::Gfx_EndFrame + 0x334u,
    .objectsFirst = std::nullopt,
    .buildBuffer = exe::g_BuildBuffer,
    .orderingTable = 0x18u,
    .orderingTableSlots = 0x800u,
    .packetHead = 0x2088u,
    .primitives = 0x4u,
    .primitiveBytes = 0x16400u,
    .paused = exe::g_Paused,
    .frameFlags = exe::g_FrameFlags,
    .objectLogic = 0x8u,
    .additiveFade = 0x800000u,
    .updateView = exe::Gfx_UpdateView,
    .screenShake = exe::g_ScreenShake,
    .streakScroll = exe::g_StreakScroll,
    .waves = exe::g_WaveHeights,
    .globals = exe::g_GoolGlobals,
    .lamps = {exe::g_GoolGlobals + 4u * 120u, exe::g_GoolGlobals + 4u * 54u},
    .drawFade = exe::Gfx_DrawFade,
    .objForEachList = exe::Obj_ForEachList,
    .objUpdate = exe::Obj_Update,
    .queueObject = exe::Gfx_QueueObject,
    .objInit = exe::Obj_Init,
    .farColour = crash::FarColourFacts{.shade = 0x122u, .tint = 0x26u, .farColour = 0x3Au, .packetWord = 0x44u},
    .tracks = {.camera = exe::g_CameraX,
               .objectPool = exe::g_ObjPool,
               .objectStride = 0x23Cu,
               .objectCount = 0x60u,
               .player = kPlayer,
               .object = {.exec = 0x0Cu,
                          .trans = 0x60u,
                          .rot = 0x6Cu,
                          .scale = 0x78u,
                          .anim = 0xE8u,
                          .animFrame = 0xECu,
                          .projection = {.offset = 0x120u, .mask = 0xFFu}}},
};

// The vertex poses and the unlit morph reader (crash2-decomp src/game/8001A014.c, docs/notes/frame-loop.md, Animation):
// the pose fetch func_8001A4A4, the reader func_8003ED14, the stream opener 0x80043658 and the morph draw steps
// (table 0x8005B708) that reach a reader.
constexpr crash::PoseFacts kPoses{
    .fetchPose = exe::Obj_FetchPose,
    .block = 0x08u,
    .scale = 0x78u,
    .anim = 0xE8u,
    .animFrame = 0xECu,
    .firstFrame = 0x20u,
    .secondFrame = 0x24u,
    .model = 0x28u,
    .frameSet = 0x04u,
    .vertexKind = 1,
    .reader =
        {.owner = "Crash 2 morph reader",
         .unlitReader = exe::func_8003ED14,
         .openStreams = exe::Gfx_MorphOpenStreams,
         .frameData = 0x14u,
         .packetFirstFrame = 0x28u,
         .packetSecondFrame = 0x2Cu,
         .steps = {exe::func_8003F1C8, exe::func_8003F1D8, exe::func_8003F410, exe::func_80040FC4, exe::func_800417B0},
         .stepCount = 5,
         .sumXyShift = 0,
         .sumZShift = 8},
};

// Cam_Update's mode 7 and 9 handlers, its go byte and Sys_LoadCheckpoint (crash2-decomp docs/notes/camera-cuts.md).
constexpr crash::CameraCutFacts kCameraCuts{
    .preparedCut = crash::CameraCutFacts::PreparedCut{.handler = exe::Cam_PreparedCut, .go = exe::g_CameraCutGo},
    .zoneWalk = exe::Cam_ZoneWalk,
    .loadCheckpoint = exe::Sys_LoadCheckpoint,
};

// Cam_Update's first test: square, cross or circle (0xE0) held while g_SceneFlags has 0x400, a boss's entrance.
constexpr crash::EntranceSkipFacts kEntranceSkip{
    .cameraUpdate = exe::Cam_Update,
    .held = exe::g_Pads + 0x28u,
    .buttons = 0xE0u,
    .levelId = exe::g_LevelId,
    .lateArena = crash::EntranceSkipFacts::LateArena{.level = 3u,
                                                     .sceneFlags = exe::g_SceneFlags,
                                                     .setupScene = exe::Gfx_SetupScene,
                                                     .broadcast = exe::Gool_BroadcastEvent}};

// TitOC: the Universal logo, the Naughty Dog logo and the flyby.
constexpr std::array<std::uint32_t, 3> kLogoSubtypes{2u, 6u, 15u};
// The title scene (scene 0x3C) and the warp room's save. TitOC's root spawns the Universal logo (subtype 2, state 7),
// the Naughty Dog logo (subtype 6, state 8) and the flyby (subtype 15, state 9); each trans takes Start (pad 0x083840)
// once its hold has run (data[44] 90, data[28] 60, data[83] 81 frames). Code word index * 4, as gool_lisp.py reads
// TitOC.gool.
constexpr std::array<crash::WordPatch, 3> kLogoHolds{{
    {0x1A6u * 4, 0x0C02CE1Fu, 0x0C800E1Fu}, // Universal, (lte data[44] ..) -> (lte 0 ..)
    {0x1ECu * 4, 0x0C01CE1Fu, 0x0C800E1Fu}, // Naughty Dog, data[28]
    {0x276u * 4, 0x0C053E1Fu, 0x0C800E1Fu}, // flyby, data[83]
}};
// The menu, TitOC state 30 (subtype 1): rows DispC 19 from loc_0715, Start's requests 512 NEW GAME (scene 0x1C), 768
// LOAD GAME (the warp room, its card screen opened), 0 the demo after the idle timeout (25600 in anim-counter).
constexpr std::array<crash::WordPatch, 14> kMenuCode{{
    // State 30's Start: (push fp[3]) (bnez tos ..) (push2 null 512) (spawn 62 1 1 1) (bra ..) (equ 256 fp[3]) ->
    // (equ -256 fp[3]) (beqz tos +1) (store-global 1536 4352) (add 256 fp[3]) (spawn 62 1 1 1) (bra loc_069D).
    {0x68Eu * 4, 0x11B03E1Fu, 0x049FFB03u},
    {0x68Fu * 4, 0x3317C003u, 0x3427C001u},
    {0x690u * 4, 0x16BE0802u, 0x20806811u},
    {0x691u * 4, 0x3F13E041u, 0x00801B03u},
    {0x692u * 4, 0x3209400Au, 0x3F13E041u},
    {0x693u * 4, 0x04801B03u, 0x32094009u},
    {0x6A9u * 4, 0x11802E3Du, 0x11803E3Du}, // trans: (move 512 path-radius) -> 768, three rows
    {0x6D8u * 4, 0x04801B03u, 0x09803B03u}, // Start's (equ 256 fp[3]) -> (lt fp[3] 768): every row
    {0x6E7u * 4, 0x04802E29u, 0x048FFE29u}, // the unused third row's language cycle: row 512 -> 65280, none
    {0x712u * 4, 0x11864E29u, 0x119FFE29u}, // the idle timeout's (move 25600 anim-counter) -> -256
    {0x716u * 4, 0x16E1F800u, 0x16E1F801u}, // loc_0715: NEW GAME's row 0 -> 256
    {0x718u * 4, 0x16800800u, 0x168009F0u}, // its offset 0 -> -4096
    {0x71Bu * 4, 0x16E1F801u, 0x16E1F802u}, // LOAD GAME's row 256 -> 512
    {0x71Du * 4, 0x168009F0u, 0x168009E0u}, // its offset -4096 -> -8192
}};
// GamOC's text animation at 0x298 (its load-anim 42496), ">" "CONTINUE?" "YES" "NO": its font word (Gfx_DrawObjectText,
// words into the drawing DispC's animations) -> the menu text's 0xF8, and "UE?\0" -> "UE \0".
constexpr std::uint32_t kContinueText = 0x298u;
constexpr std::array<crash::WordPatch, 2> kMenuText{{
    {kContinueText + 0x8u, 0x00000054u, 0x000000F8u},
    {kContinueText + 0x14u, 0x003F4555u, 0x00204555u},
}};
// The warp room's CardC: its loc_023D stores these globals into record words (data[254] -8 for the shifted ones),
// loc_02D9 loads them back (data[251] 8) and clears 56, 57, 48 and 49; Save_StoreSlot copies D_80069718 to 0x60,
// Save_SetSlotName the name to 0xC (crash2-decomp src/game/800345C8.c, four 0x2A4-byte slots in g_SaveState from
// 0x6F4).
constexpr std::array<crash::SavedGlobal, 29> kSavedGlobals{{
    {8, 20, false},    {11, 24, true},    {12, 26, true},    {13, 25, true},    {14, 150, false},  {15, 27, false},
    {16, 28, false},   {17, 141, false},  {18, 142, false},  {19, 46, false},   {20, 47, false},   {153, 63, false},
    {154, 64, false},  {156, 70, false},  {157, 71, false},  {21, 33, false},   {22, 34, false},   {23, 35, false},
    {159, 151, false}, {160, 152, false}, {161, 153, false}, {162, 154, false}, {163, 155, false}, {164, 156, false},
    {165, 157, false}, {166, 32, false},  {167, 91, false},  {168, 92, false},  {10, 159, false},
}};
constexpr std::array<std::uint32_t, 4> kClearedGlobals{56, 57, 48, 49};
// What a level won, which the warp room's Wil2C adds to the player's own once Crash is back in the room (global 10 at
// 768): crystals 48 and 49, gems 56 and 57.
constexpr std::array<crash::LevelAward, 4> kLevelAwards{
    {{.held = 46, .won = 48}, {.held = 47, .won = 49}, {.held = 141, .won = 56}, {.held = 142, .won = 57}}};

// CardC's save list (state 12): `(load-global 40704)`, the mark of the save last loaded or made, which let
// that save be written over unasked -> `(push 0)`; the format check (state 5) and the directory read (state 9) go
// to their waits past their messages: `(move 7936 ..)` -> `(bra ..)`.
constexpr std::array<crash::WordPatch, 3> kCardCode{{
    {0x8A2u * 4, 0x1FBE089Fu, 0x11800E1Fu},
    {0x508u * 4, 0x1181FE59u, 0x32094016u},
    {0x682u * 4, 0x1181FE59u, 0x3209402Au},
}};

// The box counter at a level's end (DispC subtype 17): in Turtle Woods, with the box gem held, the blue gem not and a
// box broken, `(store-global 0 37888)` makes the total 0, so it reads "5/0". The word before it again: the total stays.
constexpr std::array<crash::WordPatch, 1> kBoxTotalCode{{{0x8B3u * 4, 0x20800894u, 0x11800E3Du}}};

// IntOC's state 0 takes Start after data[33] 135 frames.
constexpr std::array<crash::WordPatch, 1> kOpeningHold{{{0xA4u * 4, 0x0C021E1Fu, 0x0C800E1Fu}}};

constexpr crash::FrontEndFacts kFrontEnd{
    .tag = "crash2",
    .objSpawn = exe::Obj_Spawn,
    .lookupEid = exe::Nsf_LookupEid,
    .titOC = 0x6E93B94Du,
    .gamOC = 0x5452D94Du,
    .dispCType = 4u,
    .menuRowSubtype = 19u,
    .logoHolds = kLogoHolds,
    .intOC = 0x58BBB94Du,
    .openingHold = kOpeningHold,
    .logoSubtypes = kLogoSubtypes,
    .menuSubtype = 1u,
    .requestSubtype = 1u,
    .menuCode = kMenuCode,
    .continueText = kContinueText,
    .continueFrame = 256u,
    .menuText = kMenuText,
    .menuRowGlobal = std::nullopt,
    .changeState = exe::Gool_ChangeState,
    .dispC = 0x4E938CCDu,
    .pauseRowsState = 14u,
    .optionsState = 15u,
    .boxTotalCode = kBoxTotalCode,
    .cardC = 0x4C5366CDu,
    .cardCode = kCardCode,
    .cardText = 0xEA8u,
    .openLevel = exe::Nsf_OpenLevel,
    .resetGameInfo = exe::Sys_ResetGameInfo,
    .hubLevel = 2u,
    .titleScene = 0x3Cu,
    .globals = exe::g_GoolGlobals,
    .progress = exe::g_LevelProgress,
    .progressBytes = 0x200u,
    .recordProgress = 0x60u,
    .name = exe::g_SaveName,
    .nameBytes = 0x14u,
    .recordName = 0xCu,
    .namePointerGlobal = 23u, // D_8006CBCC
    .recordBytes = 0x2A4u,
    .copyName = "BASCUS-94154",
    .savedGlobals = kSavedGlobals,
    .clearedGlobals = kClearedGlobals,
    .levelAwards = kLevelAwards,
    .awardsPending = {.global = 10, .value = 0x300u},
    .cardCommand = {.run = exe::Save_RunCommand, .commandRegister = 4u, .store = 13u},
};

// The HUD (crash2-decomp docs/notes/hud.md): DispC's lives and fruit (0, 1), crystals and gems (13, 14, the bonus
// round's fruit and lives too), the countdown (25) and their digits (10); BosBC's health bar (0) and its pieces (1, 2);
// FruiC state 13, a pickup flying to its counter. The crates (15, 22) and the bonus tokens (11) stand at the centre.
constexpr std::array<crash::HudFacts::Element, 2> kHudElements{{
    {.eid = 0x4E938CCDu, .standing = crash::subtypes({0, 1, 13, 14, 25, 27}), .following = crash::subtypes({10})},
    {.eid = 0x4AC392CDu, .standing = crash::subtypes({0}), .following = crash::subtypes({1, 2})},
}};
constexpr crash::HudFacts kHud{
    .exec = 0x0Cu,
    .creator = 0x50u,
    .parent = 0x44u,
    .state = 0x1Cu,
    .stateTime = 0xE0u,
    .subtype = 0xB4u,
    .position = 0x60u,
    .target = 0x90u,
    .elements = kHudElements,
    .pickup = {.eid = 0x52DBC94Du, .state = 13u},
    .arrival = std::nullopt,
};
constexpr crash::HudQueueFacts kHudQueue{
    .drawObjects = exe::Gfx_DrawObjects,
    .nodeStart = exe::func_80043074,
    .nodeReturn = exe::Gfx_DrawObjects + 0xDCu,
    .nodeObject = 0x10u,
    .frameCursor = 0x8u,
    .framePrimitives = kReplay.primitives,
    .primitiveBytes = kReplay.primitiveBytes,
    .drawCursor = 0x1F800014u,
    .orderingTable = kReplay.orderingTable,
    .drawText = 0u,
    .pause = {.paused = exe::g_Paused, .drawEnv = 0x202Cu, .cover = 0x80016C58u, .slots = kReplay.orderingTableSlots},
    .margins = {.mainReturn = exe::Sys_MainLoop + 0x5B4u,
                .boxTest = exe::Gfx_ObjectBoxTest,
                .boxExtent = 0x3FCu,
                .boxNear = 0u,
                .projection = 0x120u},
};

// IntOC's New Game film takes Start, Cortex's hologram in the warp room Triangle. The two endings' WinOC takes nothing
// and ends in the title or, with every gem, in the warp room.
constexpr crash::Film kFilms[]{{.scene = 0x1Cu, .button = psx::input::kButtonStart},
                               {.scene = 0x02u, .button = psx::input::kButtonTriangle},
                               {.scene = 0x28u, .button = psx::input::kButtonStart, .next = 0x3Cu},
                               {.scene = 0x29u, .button = psx::input::kButtonStart, .next = 0x02u}};
constexpr crash::FilmFacts kFilmFacts{.globals = exe::g_GoolGlobals,
                                      .pressed = exe::g_Pads + 0x24u,
                                      .titleScene = 0x3Cu,
                                      .films = kFilms,
                                      .holdsPause = true,
                                      .endSubstate = 0x300u,
                                      .clearsSpawn = true};

constexpr crash::TitleFacts kFacts{
    .crt0 = kCrt0,
    .staticConstructors = exe::__main,
    .useCdAddress = exe::g_UseCd,
    .init = exe::Sys_Init,
    .libcdInit = kLibcdInit,
    .stockLibcd = kStockLibcd,
    .callbackBoot = kCallbackBoot,
    .gpuWatchdog = kGpuWatchdog,
    .frame = kFrame,
    .lifeScript = {.player = kPlayer,
                   .objectEntry = crash::kObjectEntry,
                   .noLifeLeft = 0x3427C003u,
                   .takeLife = 0x009FFE41u},
    .options = {.mono = exe::g_MonoSound,
                .effectsVolume = exe::g_SfxVolume,
                .musicVolume = exe::g_MusicVolume,
                .fullVolume = 0x100u,
                .appliers = std::nullopt,
                .padOptions = exe::g_PadOptions,
                .pauseAllowed = exe::g_GoolGlobals + 74u * 4u},
    .vsync = {exe::VSync, exe::VSync + exe::VSync_size},
    .vsyncQueryCounter = exe::VsyncQueryCounter,
    .codeModuleArena = {0x0006F1F0u, 0x00200000u},
    .padBuffers = kPadBuffers,
    // The pad routine 0x800158E0 takes ID 0x73 (and 0x53) as analog and reads the sticks.
    .analogPad = true,
    .replay = kReplay,
    .hud = kHud,
    .hudQueue = kHudQueue,
    .boxCounter = crash::BoxCounterFacts{.drawText = exe::Gfx_DrawObjectText,
                                         .dispC = 0x4E938CCDu,
                                         .digitsSubtype = 10u,
                                         .boxesSubtype = 22u,
                                         .total = exe::g_GoolGlobals + 148u * 4u},
    .poses = kPoses,
    .cameraCuts = kCameraCuts,
    .entranceSkip = kEntranceSkip,
    .cameraFlight = crash::CameraFlightFacts{.moveCamera = exe::Cam_MoveAlongPath,
                                             .updateObject = exe::Obj_Update,
                                             .player = kPlayer,
                                             .openEntry = exe::Nsf_OpenEntry,
                                             .closeEntry = exe::Nsf_CloseEntry,
                                             .currentZone = exe::g_CurrentZone,
                                             .cameraPath = exe::g_CameraPath,
                                             .cameraNode = exe::g_CameraNode,
                                             .loadCheckpoint = exe::Sys_LoadCheckpoint,
                                             .checkpoint = exe::g_CurrentZone + 0x8Cu},
    .earlyFruit = crash::EarlyFruitFacts{.runQueue = exe::Zone_RunEntityQueue,
                                         .queue = exe::g_EntityQueue,
                                         .queueCount = exe::g_EntityQueueCount,
                                         .entityFlags = exe::g_EntityFlags,
                                         .currentZone = exe::g_CurrentZone,
                                         .cameraPath = exe::g_CameraPath,
                                         .cameraNode = exe::g_CameraNode,
                                         .freeList = exe::g_ObjFreeList + 4u,
                                         .openEntry = exe::Nsf_OpenEntry,
                                         .closeEntry = exe::Nsf_CloseEntry,
                                         .fruit = 3u},
    .effectVoices = crash::EffectVoiceFacts{.allocVoice = exe::Snd_AllocVoice,
                                            .closeLevel = exe::Nsf_CloseLevel,
                                            .records = exe::g_SndVoices,
                                            .firstVoice = 0x8005F304u},
    .frontEnd = kFrontEnd,
    .films = kFilmFacts,
};

static_assert(crash::isCoherent(kFacts));

} // namespace

const crash::TitleFacts &facts() {
  return kFacts;
}

const psx::host::TitleIdentity &identity() {
  return kIdentity;
}

} // namespace crash2
