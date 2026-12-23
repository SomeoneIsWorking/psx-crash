#include "crash3/entry/facts.h"

#include "front_end/title_objects.h"

#include <array>

#ifndef CRASH_STATIC_CONSTRUCTORS_ENTRY
#error "Crash 3 native facts must come from titles/crash3/executable.json"
#endif

namespace crash3 {
namespace {

// The word holding the player's object.
constexpr std::uint32_t kPlayer = 0x80060A90u;

constexpr psx::game::Crt0Image kCrt0{.entry = 0x800489F8u};

// CD_init 0x80047188 is word-for-word Crash 2's: callbacks, status, last command, sync bytes, no workspace.
constexpr crash::libcd_init::Program kLibcdInit{
    .initialize = {CRASH_CD_INITIALIZE_ENTRY, CRASH_CD_INITIALIZE_END},
    .lastSyncCallback = 0x8005DE4Cu,
    .lastReadyCallback = 0x8005DE50u,
    .lastStatus = 0x8005DE5Cu,
    .lastResult = 0x8005DE60u,
    .lastCommand = 0x8005DE6Cu,
    .pendingCommand = 0x8005DE6Du,
    .commandWorkspace = 0u,
    .commandWorkspaceWords = 0u,
    .syncStatus = 0x8005E12Cu,
};

constexpr psx::cd::StockLibcd::Entries kStockLibcd{
    .read = CRASH_CD_READ_ENTRY,
    .readSync = CRASH_CD_READ_SYNC_ENTRY,
    .control = CRASH_CD_CONTROL_ENTRY,
    .controlFire = CRASH_CD_CONTROL_F_ENTRY,
    .sync = CRASH_CD_SYNC_ENTRY,
};

// FUN_80017AE8 has Crash 2's initializer layout: the same BIOS leaves and gp-relative handle slots.
constexpr crash::callback_boot::Program kCallbackBoot{
    .initialize = {CRASH_CALLBACK_INITIALIZE_ENTRY, CRASH_CALLBACK_INITIALIZE_END},
    .enterCritical = 0x80048C38u,
    .openEvent = 0x80048BE8u,
    .exitCritical = 0x80048C48u,
    .closeEvent = 0x80048C18u,
    .initializePad = 0x8005B6A0u,
    .startPad = 0x8005B6F8u,
    .changeClearPad = 0x80048B98u,
    .handleOffsets = {0x1F0u, 0x1F4u, 0x1F8u, 0x1FCu, 0x200u, 0x204u, 0x208u, 0x20Cu},
};

// GpuUpdate 0x80016A8C: `gp+0x70 - displayed->0x1C < 2` guards both waits; the VSync callback 0x80017AD0
// bumps gp+0x70, and a frame after a load (0x80061054 non-zero) keeps the displayed record's stale stamp.
constexpr crash::FrameLimiter kLimiter{
    .vblankCounter = 0x800608E8u,
    .displayedFrame = 0x80061A7Cu,
    .stampOffset = 0x1Cu,
    .skipAfterFields = 2u,
};

// The level loader's wait FUN_80012EAC: page-load service FUN_80012CBC(-1) returning to 0x80012F08, then
// GpuUpdate(1) once gp+0x70 differs from displayed->0x1C; 0x800691FC counts loading frames, -1 when done.
constexpr crash::LoaderPoll kLoaderPoll{
    .service = 0x80012CBCu,
    .afterService = 0x80012F08u,
    .loadingFrames = 0x800691FCu,
};

// The scene table at 0x8006C4D8 has Crash 2's row layout.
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
    .limiter = kLimiter,
    .loadingSwap = std::nullopt,
    .loaderPoll = kLoaderPoll,
    .doneAddress = CRASH_DONE_ADDRESS,
    .sceneIdAddress = CRASH_SCENE_ID_ADDRESS,
    .sceneRequestAddress = CRASH_SCENE_REQUEST_ADDRESS,
    .sceneTable = {0x8006C4D8u, 0x3Du, 12u, 0x1FFFFu},
    .spawns = std::nullopt,
    .rootCounterIncrement = CRASH_ROOT_COUNTER_INCREMENT,
    .setRootCounter = CRASH_SET_ROOT_COUNTER,
    .startRootCounter = CRASH_START_ROOT_COUNTER,
    .stopRootCounter = CRASH_STOP_ROOT_COUNTER,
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
    .mainLoop = 0x8001166Cu,
    .viewCall = 0x80011A4Cu,
    .objectsStop = 0x8001D16Cu,
    .drawObjects = 0x80011D98u,
    .endFrameStop = 0x80016634u,
    .sampleStub = 0x80011FC0u,
    .objUpdateAll = 0x8001D16Cu,
    .resetFrame = 0x8001660Cu,
    .endFrame = 0x80016634u,
    .endFrameArgument = 0u,
    .endFrameDeviceTail = 0x800169ECu,
    .buildBuffer = 0x80061A84u,
    .orderingTable = 0x20u,
    .packetHead = 0x2090u,
    .paused = 0x8006087Cu,
    .frameFlags = 0x80068F1Cu,
    .objectLogic = 0x8u,
    .additiveFade = 0x800000u,
    .objectsFirst = 0x40000000u,
    .updateView = 0x80018A54u,
    .screenShake = 0x80068F00u,
    .streakScroll = std::nullopt,
    .drawFade = 0x800176A0u,
    .objForEachList = 0x80019A38u,
    .objUpdate = 0x8001D674u,
    .queueObject = 0x8001B7A0u,
    .tracks =
        {.camera = 0x80065CF0u,
         .objectPool = 0x80068E9Cu,
         .objectStride = 0x23Cu,
         .objectCount = 0x60u,
         .player = kPlayer,
         .object = {.exec = 0x0Cu, .trans = 0x60u, .rot = 0x6Cu, .scale = 0x78u, .anim = 0xE8u, .animFrame = 0xECu}},
};

// The vertex poses and the unlit morph reader (crash3-decomp docs/notes/frame-loop.md, Animation): the pose fetch
// 0x8001B0BC, the reader 0x8003E0FC (Crash 2's, its sum scaled 8x), the stream opener 0x8003F63C and the morph draw
// steps (table 0x8005C270's second entries).
constexpr crash::PoseFacts kPoses{
    .fetchPose = 0x8001B0BCu,
    .block = 0x08u,
    .scale = 0x78u,
    .anim = 0xE8u,
    .animFrame = 0xECu,
    .firstFrame = 0x20u,
    .secondFrame = 0x24u,
    .vertexKind = 1,
    .frameModel = 0x0Cu,
    .reader = {.owner = "Crash 3 morph reader",
               .unlitReader = 0x8003E0FCu,
               .openStreams = 0x8003F63Cu,
               .frameData = 0x18u,
               .packetFirstFrame = 0x30u,
               .packetSecondFrame = 0x34u,
               .steps = {0x8003D36Cu, 0x8003D748u, 0x8003D788u, 0x8003D80Cu, 0x8003D8F8u, 0x8003E39Cu, 0x8003F2FCu},
               .stepCount = 7,
               .sumXyShift = 3,
               .sumZShift = 5},
};

// Cam_Update's mode 0x40 and 0x100 handlers (Crash 2's 7 and 9), its go byte and Sys_LoadCheckpoint (crash3-decomp
// docs/notes/frame-loop.md, Camera modes).
constexpr crash::CameraCutFacts kCameraCuts{
    .preparedCut = crash::CameraCutFacts::PreparedCut{.handler = 0x80024E80u, .go = 0x8005C63Fu},
    .zoneWalk = 0x80024F54u,
    .loadCheckpoint = 0x80030388u,
};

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

// CardC's save list (state 12): `(load-global 40704)`, the mark of the save last loaded or made, which let
// that save be written over unasked -> `(push 0)`; the format check (state 5) and the directory read (state 9) go
// to their waits past their messages: `(move 7936 ..)` -> `(bra ..)`.
constexpr std::array<crash::WordPatch, 3> kCardCode{{
    {0x9C0u * 4, 0x1FBE089Fu, 0x11800E1Fu},
    {0x63Eu * 4, 0x1181FE3Eu, 0x32094016u},
    {0x7B5u * 4, 0x1181FE3Eu, 0x32094029u},
}};

constexpr crash::FrontEndFacts kFrontEnd{
    .tag = "crash3",
    .objSpawn = 0x8001A42Cu,
    .lookupEid = 0x80014B04u,
    .titOC = 0x6E93B94Du,
    .gamOC = 0x5452D94Du,
    .dispCType = 4u,
    .menuRowSubtype = 19u,
    .logoHolds = kLogoHolds,
    .menuSubtype = 7u,
    .requestSubtype = 1u,
    .menuCode = kMenuCode,
    .continueText = kContinueText,
    .continueFrame = 256u,
    .menuText = kMenuText,
    .menuRowGlobal = 109u, // set, loc_0642 leaves LOAD GAME out
    .cardC = 0x4C5366CDu,
    .cardCode = kCardCode,
    .cardText = 0xAC0u,
    .openLevel = 0x80014BC8u,     // Nsf_OpenLevel
    .resetGameInfo = 0x8002FCA0u, // Sys_ResetGameInfo
    .hubLevel = 2u,
    .titleScene = 0x3Cu,
    .globals = 0x80068EF8u, // g_GoolGlobals
    .progress = 0x8006C2D8u,
    .progressBytes = 0x200u,
    .recordProgress = 0x78u,
    .name = 0x8005C014u,
    .nameBytes = 0x14u,
    .recordName = 0xCu,
    .namePointerGlobal = 23u,
    .recordBytes = 0x58Cu,
    .copyName = "BASCUS-94244",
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
    .gpuWatchdog = std::nullopt,
    .frame = kFrame,
    .lifeScript = {.player = kPlayer,
                   .objectEntry = crash::kObjectEntry,
                   .noLifeLeft = 0x3427C003u,
                   .takeLife = 0x009FFE41u},
    .vsync = {CRASH_TITLE_VSYNC_ENTRY, CRASH_TITLE_VSYNC_END},
    .vsyncQueryCounter = CRASH_TITLE_VSYNC_QUERY_COUNTER,
    .codeModuleArena = {0x0006EA78u, 0x00200000u},
    .padBuffers = std::nullopt,
    // Its pad routine (0x8001587C) reads ID 0x73 and the sticks, from its own SIO exchange: libpad switches the
    // controller port's DualShock to analog itself.
    .analogPad = false,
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

} // namespace crash3
