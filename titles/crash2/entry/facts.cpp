#include "crash2/entry/facts.h"

#include "front_end/title_objects.h"

#include <array>

#ifndef CRASH_STATIC_CONSTRUCTORS_ENTRY
#error "Crash 2 native facts must come from titles/crash2/executable.json"
#endif

namespace crash2 {
namespace {

// The word holding the player's object.
constexpr std::uint32_t kPlayer = 0x8005F38Cu;

constexpr psx::game::Crt0Image kCrt0{.entry = 0x80049B2Cu};

// CD_init 0x800482BC (decompiled) resets the callbacks, status, last command and sync bytes; this libcd
// has no command workspace.
constexpr crash::libcd_init::Program kLibcdInit{
    .initialize = {CRASH_CD_INITIALIZE_ENTRY, CRASH_CD_INITIALIZE_END},
    .lastSyncCallback = 0x8005C7CCu,
    .lastReadyCallback = 0x8005C7D0u,
    .lastStatus = 0x8005C7DCu,
    .lastResult = 0x8005C7E0u,
    .lastCommand = 0x8005C7ECu,
    .pendingCommand = 0x8005C7EDu,
    .commandWorkspace = 0u,
    .commandWorkspaceWords = 0u,
    .syncStatus = 0x8005CAACu,
};

constexpr psx::cd::StockLibcd::Entries kStockLibcd{
    .read = CRASH_CD_READ_ENTRY,
    .readSync = CRASH_CD_READ_SYNC_ENTRY,
    .control = CRASH_CD_CONTROL_ENTRY,
    .controlFire = CRASH_CD_CONTROL_F_ENTRY,
    .sync = CRASH_CD_SYNC_ENTRY,
};

// FUN_80036164 calls the same BIOS leaves in the same order as Crash 1's initializer; its handles land
// in gp-relative slots 0x224..0x250.
constexpr crash::callback_boot::Program kCallbackBoot{
    .initialize = {CRASH_CALLBACK_INITIALIZE_ENTRY, CRASH_CALLBACK_INITIALIZE_END},
    .enterCritical = 0x80049D1Cu,
    .openEvent = 0x80049CCCu,
    .exitCritical = 0x80049D2Cu,
    .closeEvent = 0x80049CFCu,
    .initializePad = 0x8005B030u,
    .startPad = 0x8005B088u,
    .changeClearPad = 0x80049CACu,
    .handleOffsets = {0x224u, 0x228u, 0x22Cu, 0x230u, 0x240u, 0x244u, 0x24Cu, 0x250u},
};

constexpr crash::gpu_watchdog::Program kGpuWatchdog{
    .start = {CRASH_GPU_WATCHDOG_START_ENTRY, CRASH_GPU_WATCHDOG_START_END},
    .check = {CRASH_GPU_WATCHDOG_CHECK_ENTRY, CRASH_GPU_WATCHDOG_CHECK_END},
    .deadline = 0x8005DE34u,
    .pollCount = 0x8005DE38u,
    .queueRead = 0x8005DE24u,
    .queueWrite = 0x8005DE20u,
    .gp0Pointer = 0x8005DDF0u,
    .statusPointer = 0x8005DDF4u,
    .gp1Pointer = 0x8005DDFCu,
    .dmaControlPointer = 0x8005DE0Cu,
    .lastCallback = 0x8005DE10u,
    .lastPayload = 0x8005DE14u,
    .lastArgument = 0x8005DE18u,
    .criticalToken = 0x8005DE30u,
    .diagnosticFormat = 0x80011040u,
    .callbackFormat = 0x80011074u,
    .log = 0x80049244u,
    .critical = 0x8004A7F4u,
};

// The scene table is FUN_80014C68 and FUN_800123F0's row source: sector, byte size, end sector per id.
constexpr crash::FrameProgram kFrame{
    .coreLoop = {CRASH_CORE_LOOP_ENTRY, CRASH_CORE_LOOP_END},
    .initialScene = CRASH_INITIAL_SCENE,
    .iteration = {CRASH_FRAME_ITERATION_ENTRY, CRASH_FRAME_ITERATION_END},
    .transition = {CRASH_FRAME_TRANSITION_ENTRY, CRASH_FRAME_TRANSITION_END},
    .transitionReturn = CRASH_FRAME_TRANSITION_RETURN,
    .gpuUpdate = {CRASH_GPU_UPDATE_ENTRY, CRASH_GPU_UPDATE_END},
    .firstVSync = CRASH_FIRST_VSYNC,
    .afterFirstVSync = CRASH_AFTER_FIRST_VSYNC,
    .secondVSync = CRASH_SECOND_VSYNC,
    .afterVSync = CRASH_AFTER_VSYNC,
    .limiter = std::nullopt,
    .loadingSwap = std::nullopt,
    .loaderPoll = std::nullopt,
    .doneAddress = CRASH_DONE_ADDRESS,
    .sceneIdAddress = CRASH_SCENE_ID_ADDRESS,
    .sceneRequestAddress = CRASH_SCENE_REQUEST_ADDRESS,
    .sceneTable = {0x80069034u, 0x3Du, 12u, 0x1FFFFu},
    // g_LevelHeader (NsdLevel), the spawn index func_8001F9C4 starts the level at, its warp-room level and the
    // indices the C and GOOL code store for other levels (crash2-decomp docs/notes/spawn-index.md).
    .spawns = crash::SpawnPoints{.levelHeader = 0x8006759Cu,
                                 .spawnIndex = 0x8006CD7Cu,
                                 .levelIdOffset = 8u,
                                 .warpRoomLevel = 2u,
                                 .carriedSpawns = 2u},
    .rootCounterIncrement = CRASH_ROOT_COUNTER_INCREMENT,
    .setRootCounter = CRASH_SET_ROOT_COUNTER,
    .startRootCounter = CRASH_START_ROOT_COUNTER,
    .stopRootCounter = CRASH_STOP_ROOT_COUNTER,
};

// libpad InitPAD receive buffers, one per port.
constexpr psx::input::StockPadBuffers::Layout kPadBuffers{.slot0Buffer = 0x80069920u, .slot1Buffer = 0x8006996Cu};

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
    .mainLoop = 0x80011800u,
    .viewCall = 0x80011B68u,
    .objectsStop = 0x80011D80u,
    .drawObjects = 0x80011D94u,
    .endFrameStop = 0x80011DB4u,
    .sampleStub = 0x80011E88u,
    .objUpdateAll = 0x8001C29Cu,
    .resetFrame = 0x800163C4u,
    .endFrame = 0x8001645Cu,
    .endFrameArgument = std::nullopt,
    .endFrameDeviceTail = 0x80016790u,
    .buildBuffer = 0x80063458u,
    .orderingTable = 0x18u,
    .packetHead = 0x2088u,
    .paused = 0x8005F180u,
    .frameFlags = 0x8006CB94u,
    .objectLogic = 0x8u,
    .additiveFade = 0x800000u,
    .objectsFirst = 0u,
    .updateView = 0x80017BC4u,
    .screenShake = 0x8006CB78u,
    .streakScroll = 0x80062A6Cu,
    .drawFade = 0x80016B08u,
    .objForEachList = 0x80018DD0u,
    .objUpdate = 0x8001C718u,
    .queueObject = 0x8001ABF8u,
    .tracks =
        {.camera = 0x800607F4u,
         .objectPool = 0x8006CB14u,
         .objectStride = 0x23Cu,
         .objectCount = 0x60u,
         .player = kPlayer,
         .object = {.exec = 0x0Cu, .trans = 0x60u, .rot = 0x6Cu, .scale = 0x78u, .anim = 0xE8u, .animFrame = 0xECu}},
};

// The vertex poses and the unlit morph reader (crash2-decomp src/game/8001A014.c, docs/notes/frame-loop.md, Animation):
// the pose fetch func_8001A4A4, the reader func_8003ED14, the stream opener 0x80043658 and the morph draw steps
// (table 0x8005B708) that reach a reader.
constexpr crash::PoseFacts kPoses{
    .fetchPose = 0x8001A4A4u,
    .block = 0x08u,
    .scale = 0x78u,
    .anim = 0xE8u,
    .animFrame = 0xECu,
    .firstFrame = 0x20u,
    .secondFrame = 0x24u,
    .vertexKind = 1,
    .frameModel = 0x10u,
    .reader = {.owner = "Crash 2 morph reader",
               .unlitReader = 0x8003ED14u,
               .openStreams = 0x80043658u,
               .frameData = 0x14u,
               .packetFirstFrame = 0x28u,
               .packetSecondFrame = 0x2Cu,
               .steps = {0x8003F1C8u, 0x8003F1D8u, 0x8003F410u, 0x80040FC4u, 0x800417B0u},
               .stepCount = 5,
               .sumXyShift = 0,
               .sumZShift = 8},
};

// Cam_Update's mode 7 and 9 handlers, its go byte and Sys_LoadCheckpoint (crash2-decomp docs/notes/camera-cuts.md).
constexpr crash::CameraCutFacts kCameraCuts{
    .preparedCut = crash::CameraCutFacts::PreparedCut{.handler = 0x80022E74u, .go = 0x8005B99Bu},
    .zoneWalk = 0x80022F58u,
    .loadCheckpoint = 0x8002F6C8u,
};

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

// CardC's save list (state 12): `(load-global 40704)`, the mark of the save last loaded or made, which let
// that save be written over unasked -> `(push 0)`; the format check (state 5) and the directory read (state 9) go
// to their waits past their messages: `(move 7936 ..)` -> `(bra ..)`.
constexpr std::array<crash::WordPatch, 3> kCardCode{{
    {0x8A2u * 4, 0x1FBE089Fu, 0x11800E1Fu},
    {0x508u * 4, 0x1181FE59u, 0x32094016u},
    {0x682u * 4, 0x1181FE59u, 0x3209402Au},
}};

constexpr crash::FrontEndFacts kFrontEnd{
    .tag = "crash2",
    .objSpawn = 0x80019800u,
    .lookupEid = 0x80014B44u,
    .titOC = 0x6E93B94Du,
    .gamOC = 0x5452D94Du,
    .dispCType = 4u,
    .menuRowSubtype = 19u,
    .logoHolds = kLogoHolds,
    .menuSubtype = 1u,
    .requestSubtype = 1u,
    .menuCode = kMenuCode,
    .continueText = kContinueText,
    .continueFrame = 256u,
    .menuText = kMenuText,
    .menuRowGlobal = std::nullopt,
    .cardC = 0x4C5366CDu,
    .cardCode = kCardCode,
    .cardText = 0xEA8u,
    .openLevel = 0x80014C68u,     // Nsf_OpenLevel
    .resetGameInfo = 0x8002F0DCu, // Sys_ResetGameInfo
    .hubLevel = 2u,
    .titleScene = 0x3Cu,
    .globals = 0x8006CB70u,  // g_GoolGlobals
    .progress = 0x80069718u, // D_80069718
    .progressBytes = 0x200u,
    .recordProgress = 0x60u,
    .name = 0x8005C500u, // g_SaveName
    .nameBytes = 0x14u,
    .recordName = 0xCu,
    .namePointerGlobal = 23u, // D_8006CBCC
    .recordBytes = 0x2A4u,
    .copyName = "BASCUS-94154",
    .savedGlobals = kSavedGlobals,
    .clearedGlobals = kClearedGlobals,
};

constexpr crash::TitleFacts kFacts{
    .crt0 = kCrt0,
    .staticConstructors = CRASH_STATIC_CONSTRUCTORS_ENTRY,
    .useCdAddress = CRASH_USE_CD_ADDRESS,
    .init = CRASH_INIT_ENTRY,
    .libcdInit = kLibcdInit,
    .stockLibcd = kStockLibcd,
    .callbackBoot = kCallbackBoot,
    .gpuWatchdog = kGpuWatchdog,
    .frame = kFrame,
    .lifeScript = {.player = kPlayer,
                   .objectEntry = crash::kObjectEntry,
                   .noLifeLeft = 0x3427C003u,
                   .takeLife = 0x009FFE41u},
    .vsync = {CRASH_TITLE_VSYNC_ENTRY, CRASH_TITLE_VSYNC_END},
    .vsyncQueryCounter = CRASH_TITLE_VSYNC_QUERY_COUNTER,
    .codeModuleArena = {0x0006F1F0u, 0x00200000u},
    .padBuffers = kPadBuffers,
    // The pad routine 0x800158E0 takes ID 0x73 (and 0x53) as analog and reads the sticks.
    .analogPad = true,
    .replay = kReplay,
    .poses = kPoses,
    .cameraCuts = kCameraCuts,
    .frontEnd = kFrontEnd,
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
