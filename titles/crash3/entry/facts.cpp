#include "crash3/entry/facts.h"

#include "crash3/entry/executable_symbols.h"
#include "crash3/input/play_controls.h"
#include "crash3/render/far_mirror.h"
#include "front_end/title_objects.h"
#include "host_input.h"

#include <array>

namespace crash3 {
namespace {

// The word holding the player's object.
constexpr std::uint32_t kPlayer = exe::g_Player;

constexpr psx::game::Crt0Image kCrt0{.entry = exe::__SN_ENTRY_POINT};

// CD_init 0x80047188 is word-for-word Crash 2's: callbacks, status, last command, sync bytes, no workspace.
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

// FUN_80017AE8 has Crash 2's initializer layout: the same BIOS leaves and gp-relative handle slots.
constexpr crash::callback_boot::Program kCallbackBoot{
    .initialize = {exe::Save_InitCard, exe::Save_InitCard + exe::Save_InitCard_size},
    .enterCritical = exe::EnterCriticalSection,
    .openEvent = exe::OpenEvent,
    .exitCritical = exe::ExitCriticalSection,
    .closeEvent = exe::EnableEvent,
    .initializePad = exe::InitCARD,
    .startPad = exe::StartCARD,
    .changeClearPad = exe::_bu_init,
    .handleOffsets = {0x1F0u, 0x1F4u, 0x1F8u, 0x1FCu, 0x200u, 0x204u, 0x208u, 0x20Cu},
};

// GpuUpdate 0x80016A8C: `gp+0x70 - displayed->0x1C < 2` guards both waits; the VSync callback 0x80017AD0
// bumps gp+0x70, and a frame after a load (0x80061054 non-zero) keeps the displayed record's stale stamp.
constexpr crash::FrameLimiter kLimiter{
    .vblankCounter = exe::g_VblankCount,
    .displayedFrame = exe::g_DisplayBuffer,
    .stampOffset = 0x1Cu,
    .skipAfterFields = 2u,
};

// The level loader's wait FUN_80012EAC: page-load service FUN_80012CBC(-1) returning to 0x80012F08, then
// GpuUpdate(1) once gp+0x70 differs from displayed->0x1C; 0x800691FC counts loading frames, -1 when done.
constexpr crash::LoaderPoll kLoaderPoll{
    .service = exe::Nsf_UpdatePaging,
    .afterService = exe::Nsf_WaitForPages + 0x5Cu,
    .loadingFrames = exe::g_LoadingFrames,
};

// The scene table at 0x8006C4D8 has Crash 2's row layout.
constexpr crash::FrameProgram kFrame{
    .coreLoop = {exe::Sys_MainLoop, exe::Sys_MainLoop + exe::Sys_MainLoop_size},
    .initialScene = 0x3Cu,
    .iteration = {exe::Sys_MainLoop + 0x6Cu, exe::Sys_MainLoop + 0x898u},
    .transition = {exe::Sys_MainLoop + 0x898u, exe::Sys_MainLoop + 0x8ACu},
    .transitionReturn = exe::Sys_MainLoop + 0x898u,
    .gpuUpdate = {exe::Gfx_EndFrame, exe::Gfx_EndFrame + exe::Gfx_EndFrame_size},
    .firstVSync = exe::Gfx_EndFrame + 0x474u,
    .afterFirstVSync = exe::Gfx_EndFrame + 0x47Cu,
    .secondVSync = exe::Gfx_EndFrame + 0x4A0u,
    .afterVSync = exe::Gfx_EndFrame + 0x4A8u,
    .limiter = kLimiter,
    .loadingSwap = std::nullopt,
    .loaderPoll = kLoaderPoll,
    .doneAddress = exe::g_Quit,
    .sceneIdAddress = exe::g_LevelId,
    .sceneRequestAddress = exe::g_LevelRequest,
    .sceneTable = {exe::g_LevelFiles, 0x3Du, 12u, 0x1FFFFu},
    .spawns = std::nullopt,
    .rootCounterIncrement = exe::Sys_TimerHandler,
    .setRootCounter = exe::SetRCnt,
    .startRootCounter = exe::StartRCnt,
    .stopRootCounter = exe::StopRCnt,
};

constexpr psx::host::TitleIdentity kIdentity{
    .displayName = CRASH_EXE_TITLE,
    .serial = CRASH_EXE_NAME,
    .slug = "crash3",
    .fileSize = CRASH_EXE_EXPECTED_SIZE,
    .sha256 = CRASH_EXE_SHA256,
    .entry = CRASH_EXE_ENTRY,
    .globalPointer = CRASH_EXE_GP,
    .textAddress = CRASH_EXE_TEXT_ADDRESS,
    .textSize = CRASH_EXE_TEXT_SIZE,
    .stackAddress = CRASH_EXE_STACK_ADDRESS,
    .stackOffset = CRASH_EXE_STACK_OFFSET,
    .discEnvVar = "PSXPORT_CRASH3_DISC",
    .discExecutablePath = CRASH_EXE_NAME,
    .discCrc32 = "05E3012B",
};

// The draw replay, read from the retail executable's disassembly (crash3-decomp docs/notes/frame-loop.md): the same
// engine as Crash 2's, GpuUpdate as its end of frame, gp 0x80060878.
constexpr crash::ReplayFacts kReplay{
    .mainLoop = exe::Sys_MainLoop,
    .viewCall = exe::Sys_MainLoop + 0x3E0u,
    .objectsStop = exe::Obj_UpdateAll,
    .drawObjects = exe::Sys_MainLoop + 0x72Cu,
    .endFrameStop = exe::Gfx_EndFrame,
    .sampleStub = exe::Sys_BeforeDrawObjects,
    .objUpdateAll = exe::Obj_UpdateAll,
    .resetFrame = exe::Gfx_ResetFrame,
    .endFrame = exe::Gfx_EndFrame,
    .endFrameArgument = 0u,
    .endFrameDeviceTail = exe::Gfx_EndFrame + 0x3B8u,
    .objectsFirst = crash::ObjectsFirst{.flag = 0x40000000u,
                                        .begin = exe::Sys_MainLoop + 0x3B4u,
                                        .world = exe::Sys_MainLoop + 0x41Cu},
    .buildBuffer = exe::g_BuildBuffer,
    .orderingTable = 0x20u,
    .orderingTableSlots = 0x800u,
    .packetHead = 0x2090u,
    .primitives = 0x4u,
    .primitiveBytes = 0x16400u,
    .paused = exe::g_Paused,
    .frameFlags = exe::g_FrameFlags,
    .objectLogic = 0x8u,
    .additiveFade = 0x800000u,
    .updateView = exe::Gfx_UpdateView,
    .screenShake = exe::g_ScreenShake,
    .streakScroll = exe::g_StreakScroll,
    .wake = crash::WakeFacts{.points = exe::g_WakePoints, .flags = exe::g_SceneFlags, .flag = 0x1000000u},
    .waves = std::nullopt,
    .globals = exe::g_GoolGlobals,
    .lamps = {exe::g_GoolGlobals + 4u * 120u, exe::g_GoolGlobals + 4u * 54u},
    .drawFade = exe::Gfx_DrawFade,
    .objForEachList = exe::Obj_ForEachList,
    .objUpdate = exe::Obj_Update,
    .queueObject = exe::Gfx_QueueObject,
    .objInit = 0x8001A5C8u, // Obj_Spawn's second call, Crash 2's Obj_Init
    .scriptLines = crash::ScriptLineFacts{.interpreter = exe::Gool_Run,
                                          .operandAddress = exe::Gool_OperandAddress,
                                          .drawn = exe::Gool_OpLine + 0x1Cu,
                                          .done = exe::Gool_Run + 0x58u,
                                          .colours = 0x28u},
    .tracks = {.camera = exe::g_Camera,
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

// The vertex poses and the unlit morph reader (crash3-decomp docs/notes/frame-loop.md, Animation): the pose fetch
// 0x8001B0BC, the reader 0x8003E0FC (Crash 2's, its sum scaled 8x), the stream opener 0x8003F63C and the morph draw
// steps (table 0x8005C270's second entries).
constexpr crash::PoseFacts kPoses{
    .fetchPose = exe::Obj_FetchPose,
    .block = 0x08u,
    .scale = 0x78u,
    .anim = 0xE8u,
    .animFrame = 0xECu,
    .firstFrame = 0x20u,
    .secondFrame = 0x24u,
    .model = 0x28u,
    .frameSet = 0x10u,
    .vertexKind = 1,
    .reader = {.owner = "Crash 3 morph reader",
               .unlitReader = exe::Gfx_MorphReadUnlit,
               .openStreams = exe::Gfx_MorphOpenStreams,
               .frameData = 0x18u,
               .packetFirstFrame = 0x30u,
               .packetSecondFrame = 0x34u,
               .steps = {exe::Gfx_MorphStepA,
                         exe::Gfx_MorphStepB,
                         exe::Gfx_MorphStepC,
                         exe::Gfx_MorphStepD,
                         exe::Gfx_MorphStepE,
                         exe::Gfx_MorphStepF,
                         exe::Gfx_MorphStepG},
               .stepCount = 7,
               .sumXyShift = 3,
               .sumZShift = 5},
};

// Cam_Update's mode 0x40 and 0x100 handlers (Crash 2's 7 and 9), its go byte and Sys_LoadCheckpoint (crash3-decomp
// docs/notes/frame-loop.md, Camera modes).
constexpr crash::CameraCutFacts kCameraCuts{
    .preparedCut = crash::CameraCutFacts::PreparedCut{.handler = exe::Cam_PreparedCut, .go = exe::g_CameraCutGo},
    .zoneWalk = exe::Cam_ZoneWalk,
    .loadCheckpoint = exe::Sys_LoadCheckpoint,
};

// Cam_Update's first test: triangle (0x10) held while g_SceneFlags has 0x400, a boss's entrance.
constexpr crash::EntranceSkipFacts kEntranceSkip{
    .cameraUpdate = exe::Cam_Update, .held = 0x80065BF4u, .buttons = 0x10u, .levelId = exe::g_LevelId};

// TitOC: the Universal logo, the Naughty Dog crate and the clock.
constexpr std::array<std::uint32_t, 3> kLogoSubtypes{2u, 3u, 5u};
// The GPU watchdog check differs from Crash 1 and 2's, so it runs as guest code. libpad PadInitDirect
// reads the pad through the title's own SIO code, so no receive buffers are published.
// The title scene (scene 0x3C) and the time twister's save (crash3-decomp docs/notes/front-end.md). TitOC's root
// spawns the Universal logo (subtype 2, state 6), the Naughty Dog crate (3, state 10), the clock (5, state 12) and the
// title (6, state 35); each trans takes Start once its hold has run. The clock and the title keep theirs, data[83] and
// data[101]: the camera and the title's pieces move into place meanwhile, and left early they stay where they are under
// the menu (issue 0059). The SCEA text
// before them (subtype 8, states 2 and 3) is a load hold with no Start test. Code word index * 4, as gool_lisp.py reads
// TitOC.gool.
constexpr std::array<crash::WordPatch, 2> kLogoHolds{{
    {0x102u * 4, 0x0C093E1Fu, 0x0C800E1Fu}, // Universal, (lte data[147] ..) -> (lte 0 ..)
    {0x181u * 4, 0x0C093E1Fu, 0x0C800E1Fu}, // Naughty Dog, data[147]
}};
// The menu, TitOC state 56 (subtype 7): rows DispC 19 from loc_0642, Start's requests 512 NEW GAME (scene 0x28), 768
// LOAD GAME (the time twister, its card screen opened), 0 the demo after the idle timeout (25600 in anim-counter); a
// row at path-radius (512) for the cheat when global 189 holds its bit.
constexpr std::array<crash::WordPatch, 15> kMenuCode{{
    // State 56's Start: (push fp[3]) (bnez tos ..) (push2 null 512) (spawn 28 1 1 1) (bra ..) (equ 256 fp[3]) ->
    // (equ -256 fp[3]) (beqz tos +1) (store-global 1536 4352) (add 256 fp[3]) (spawn 28 1 1 1) (bra loc_058F).
    {0x580u * 4, 0x11B03E1Fu, 0x049FFB03u},
    {0x581u * 4, 0x3317C003u, 0x3427C001u},
    {0x582u * 4, 0x16BE0802u, 0x20806811u},
    {0x583u * 4, 0x3F11C041u, 0x00801B03u},
    {0x584u * 4, 0x3209400Au, 0x3F11C041u},
    {0x585u * 4, 0x04801B03u, 0x32094009u},
    {0x59Fu * 4, 0x11802E3Du, 0x11803E3Du}, // trans: (move 512 path-radius) -> 768, three rows
    {0x5C1u * 4, 0x04801B03u, 0x09803B03u}, // Start's (equ 256 fp[3]) -> (lt fp[3] 768): every row
    {0x5C6u * 4, 0x04802B03u, 0x04803B03u}, // the cheat row's (equ 512 fp[3]) -> 768
    {0x63Fu * 4, 0x11864E29u, 0x119FFE29u}, // the idle timeout's (move 25600 anim-counter) -> -256
    {0x643u * 4, 0x16E1F800u, 0x16E1F801u}, // loc_0642: NEW GAME's row 0 -> 256
    {0x645u * 4, 0x16800800u, 0x168009F0u}, // its offset 0 -> -4096
    {0x647u * 4, 0x11802E3Du, 0x11803E3Du}, // (move 512 path-radius) -> 768, the cheat row below
    {0x64Bu * 4, 0x16E1F801u, 0x16E1F802u}, // LOAD GAME's row 256 -> 512
    {0x64Du * 4, 0x168009F0u, 0x168009E0u}, // its offset -4096 -> -8192
}};
// GamOC's text animation at 0x1E8 (its load-anim 31232), ">" "CONTINUE?" "YES" "NO": its font word -> the menu text's
// 0x12D (TitOC data[165]), and "UE?\0" -> "UE \0".
constexpr std::uint32_t kContinueText = 0x1E8u;
constexpr std::array<crash::WordPatch, 2> kMenuText{{
    {kContinueText + 0x8u, 0x00000028u, 0x0000012Du},
    {kContinueText + 0x14u, 0x003F4555u, 0x00204555u},
}};
// The time twister's CardC: its loc_0334 stores these globals into record words (data[252] -8 for the shifted ones),
// loc_03EE loads them back (data[242] 8) and clears 56, 57, 48, 49 and 179 to 182; the card code's commands 13 and
// 14 (0x80071C8C, 0x80072094, in the hub's code module) copy the progress table 0x8006C2D8 to 0x78 and the name to
// 0xC, its slots 0x58C bytes apart in the save state from 0x6F4.
constexpr std::array<crash::SavedGlobal, 35> kSavedGlobals{{
    {8, 20, false},    {11, 24, true},    {12, 26, true},    {13, 25, true},    {14, 160, false},  {15, 189, false},
    {16, 150, false},  {17, 27, false},   {18, 28, false},   {19, 141, false},  {20, 142, false},  {21, 46, false},
    {22, 47, false},   {23, 175, false},  {24, 176, false},  {25, 177, false},  {26, 178, false},  {159, 63, false},
    {160, 64, false},  {162, 70, false},  {163, 71, false},  {27, 33, false},   {28, 34, false},   {29, 35, false},
    {165, 151, false}, {166, 152, false}, {167, 153, false}, {168, 154, false}, {169, 155, false}, {170, 156, false},
    {171, 157, false}, {172, 32, false},  {173, 91, false},  {174, 92, false},  {10, 159, false},
}};
constexpr std::array<std::uint32_t, 8> kClearedGlobals{56, 57, 48, 49, 179, 180, 181, 182};
// What a level won, which the time twister's Wil2C adds to the player's own once Crash is back in the room (global 10
// at 768): crystals 48 and 49, gems 56 and 57, and the relics 179 to 182, of which a better one takes a lesser's
// place.
constexpr std::array<crash::LevelAward, 8> kLevelAwards{{
    {.held = 46, .won = 48},
    {.held = 47, .won = 49},
    {.held = 141, .won = 56},
    {.held = 142, .won = 57},
    {.held = 175, .won = 179, .replacing = 181},
    {.held = 176, .won = 180, .replacing = 182},
    {.held = 177, .won = 181, .replacing = 179},
    {.held = 178, .won = 182, .replacing = 180},
}};

// CardC's save list (state 12): `(load-global 40704)`, the mark of the save last loaded or made, which let
// that save be written over unasked -> `(push 0)`; the format check (state 5) and the directory read (state 9) go
// to their waits past their messages: `(move 7936 ..)` -> `(bra ..)`.
constexpr std::array<crash::WordPatch, 3> kCardCode{{
    {0x9C0u * 4, 0x1FBE089Fu, 0x11800E1Fu},
    {0x63Eu * 4, 0x1181FE3Eu, 0x32094016u},
    {0x7B5u * 4, 0x1181FE3Eu, 0x32094029u},
}};

// IntOC's states take Triangle after data[40] 135 frames.
constexpr std::array<crash::WordPatch, 1> kOpeningHold{{{0x2Au * 4, 0x0C028E1Fu, 0x0C800E1Fu}}};

constexpr crash::FrontEndFacts kFrontEnd{
    .tag = "crash3",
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
    .menuSubtype = 7u,
    .requestSubtype = 1u,
    .menuCode = kMenuCode,
    .continueText = kContinueText,
    .continueFrame = 256u,
    .menuText = kMenuText,
    .menuRowGlobal = 109u, // set, loc_0642 leaves LOAD GAME out
    .changeState = exe::Gool_ChangeState,
    .dispC = 0x4E938CCDu,
    .pauseRowsState = 14u,
    .optionsState = 15u,
    .cardC = 0x4C5366CDu,
    .cardCode = kCardCode,
    .cardText = 0xAC0u,
    .openLevel = exe::Nsf_OpenLevel,
    .resetGameInfo = exe::Sys_ResetGameInfo,
    .hubLevel = 2u,
    .titleScene = 0x3Cu,
    .globals = exe::g_GoolGlobals,
    .progress = exe::g_LevelProgress,
    .progressBytes = 0x200u,
    .recordProgress = 0x78u,
    .name = exe::g_SaveName,
    .nameBytes = 0x14u,
    .recordName = 0xCu,
    .namePointerGlobal = 23u,
    .recordBytes = 0x58Cu,
    .copyName = "BASCUS-94244",
    .savedGlobals = kSavedGlobals,
    .clearedGlobals = kClearedGlobals,
    .levelAwards = kLevelAwards,
    .awardsPending = {.global = 10, .value = 0x300u},
    .cardCommand = {.run = exe::Save_RunCommand, .commandRegister = 5u, .store = 13u},
};

// The HUD (crash3-decomp docs/notes/hud.md): DispC's lives and fruit (0, 1), crystals and gems (13, 14, the bonus
// round's fruit and lives too) and their digits (10); BosBC's health bar (0) and its pieces (1); the plane levels'
// target count and health (BarOC 8, 9, their parts 10, 11, 12 and 14; BaROC 2, 3); the motorcycle races' place (HRdOC
// 3, 5); FruiC state 12, a pickup flying to its counter; the time trial clock (DispC 25), which flies from the level
// to the right. The crates (15, 22) and the bonus tokens (11) stand at the centre.
constexpr std::array<crash::HudFacts::Element, 5> kHudElements{{
    {.eid = 0x4E938CCDu, .standing = crash::subtypes({0, 1, 13, 14, 32}), .following = crash::subtypes({10})},
    {.eid = 0x4AC392CDu, .standing = crash::subtypes({0}), .following = crash::subtypes({1})},
    {.eid = 0x4A53794Du, .standing = crash::subtypes({8, 9}), .following = crash::subtypes({10, 11, 12, 14})},
    {.eid = 0x4A56B94Du, .standing = crash::subtypes({2, 3}), .following = 0u},
    {.eid = 0x57A9B94Du, .standing = crash::subtypes({3, 5}), .following = 0u},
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
    .pickup = {.eid = 0x52DBC94Du, .state = 12u},
    .arrival =
        crash::HudFacts::Arrival{
            .eid = 0x4E938CCDu, .subtype = 25u, .projection = 0x120u, .screenProjection = 6u, .restY = -22016},
};
constexpr crash::HudQueueFacts kHudQueue{
    .drawObjects = exe::Gfx_DrawObjects,
    .nodeStart = exe::Gfx_LoadRotation,
    .nodeReturn = exe::Gfx_DrawObjects + 0xD8u,
    .nodeObject = 0x10u,
    .frameCursor = 0x8u,
    .framePrimitives = kReplay.primitives,
    .primitiveBytes = kReplay.primitiveBytes,
    .drawCursor = 0x1F800014u,
    .orderingTable = kReplay.orderingTable,
    .drawText = exe::Gfx_DrawText,
    .pause = {.paused = exe::g_Paused, .drawEnv = 0x2034u, .cover = 0x80017834u, .slots = kReplay.orderingTableSlots},
    .margins = {.mainReturn = exe::Sys_MainLoop + 0x76Cu,
                .boxTest = exe::Gfx_ObjectBoxTest,
                .boxExtent = 0x1FE0u,
                .boxNear = 0xC8u,
                .projection = 0x120u},
    .afterObjects = mirrorSky,
};

// The buttons in a boss's reward page (crash3-decomp docs/notes/controls.md, "Text").
constexpr std::array<crash::PromptFacts::ButtonGlyph, 4> kButtonGlyphs{{
    {'(', psx::input::kButtonCross},
    {')', psx::input::kButtonTriangle},
    {'*', psx::input::kButtonCircle},
    {';', psx::input::kButtonSquare},
}};
constexpr crash::PromptFacts kPrompts{
    .drawString = exe::Gfx_DrawString,
    .drawGlyph = exe::Gfx_DrawGlyph,
    .glyphBytes = 20u,
    .buildBuffer = exe::g_BuildBuffer,
    .packetCursor = 0x8u,
    .buttons = kButtonGlyphs,
    .unshadedOnly = true, // '*' small is half of the percent sign
    .nameButtons = nameButtons,
};

// IntOC's opening takes Triangle, and so do HeadC's talking heads (scene 0x3A). The two endings' CredC takes nothing
// and ends in the warp room.
constexpr crash::Film kFilms[]{{.scene = 0x28u, .button = psx::input::kButtonTriangle},
                               {.scene = 0x3Au, .button = psx::input::kButtonTriangle},
                               {.scene = 0x29u, .button = psx::input::kButtonStart, .next = 0x02u},
                               {.scene = 0x2Au, .button = psx::input::kButtonStart, .next = 0x02u}};
constexpr crash::FilmFacts kFilmFacts{.globals = exe::g_GoolGlobals,
                                      .pressed = 0x80065BF0u, // Sys_MainLoop's Start test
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
    .gpuWatchdog = std::nullopt,
    .frame = kFrame,
    .lifeScript = {.player = kPlayer,
                   .objectEntry = crash::kObjectEntry,
                   .noLifeLeft = 0x3427C003u,
                   .takeLife = 0x009FFE41u},
    .options = {.mono = exe::g_MonoSound,
                .effectsVolume = exe::g_SfxVolume,
                .musicVolume = exe::g_MusicVolume,
                .fullVolume = 0x100u,
                .quieterMusic = true,
                .appliers = std::nullopt,
                .padOptions = std::nullopt,
                .pauseAllowed = exe::g_GoolGlobals + 74u * 4u},
    .vsync = {exe::VSync, exe::VSync + exe::VSync_size},
    .vsyncQueryCounter = exe::VsyncQueryCounter,
    .codeModuleArena = {0x0006EA78u, 0x00200000u},
    .padBuffers = std::nullopt,
    // Its pad routine (0x8001587C) reads ID 0x73 and the sticks, from its own SIO exchange: libpad switches the
    // controller port's DualShock to analog itself.
    .analogPad = false,
    .replay = kReplay,
    .hud = kHud,
    .hudQueue = kHudQueue,
    .poses = kPoses,
    .cameraCuts = kCameraCuts,
    .entranceSkip = kEntranceSkip,
    // Crash 2's Snd_AllocVoice, Nsf_CloseLevel, g_SndVoices and first effect voice.
    .effectVoices =
        crash::EffectVoiceFacts{
            .allocVoice = 0x8003359Cu, .closeLevel = 0x80015110u, .records = 0x8006C7D8u, .firstVoice = 0x80060B04u},
    .frontEnd = kFrontEnd,
    .films = kFilmFacts,
    .prompts = kPrompts,
};

static_assert(crash::isCoherent(kFacts));

} // namespace

const crash::TitleFacts &facts() {
  return kFacts;
}

const psx::host::TitleIdentity &identity() {
  return kIdentity;
}

} // namespace crash3
