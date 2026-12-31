#include "crash1/entry/facts.h"

#include "crash1/entry/executable_symbols.h"
#include "crash1/frame/frame_facts.h"
#include "crash1/render/draw_context.h"
#include "host_input.h"

namespace crash1 {
namespace {

constexpr psx::game::Crt0Image kCrt0{.entry = exe::__SN_ENTRY_POINT};

// libcd state reset by CD_init 0x80044E8C (decompiled): callbacks, status, last command, 10-word workspace.
constexpr crash::libcd_init::Program kLibcdInit{
    .initialize = {exe::CD_reset, exe::CD_reset + exe::CD_reset_size},
    .lastSyncCallback = exe::g_cd_sync_cb,
    .lastReadyCallback = exe::g_cd_ready_cb,
    .lastStatus = exe::g_cd_read_sectors,
    .lastResult = exe::g_cd_read_buf_ptr,
    .lastCommand = exe::g_cd_read_mode_val,
    .pendingCommand = exe::g_cd_com_flags_tab,
    .commandWorkspace = exe::g_cd_read_state,
    .commandWorkspaceWords = 10u,
    .syncStatus = exe::g_cd_status,
};

constexpr psx::cd::StockLibcd::Entries kStockLibcd{
    .read = exe::CdRead,
    .readSync = exe::CdReadSync,
    .control = exe::CdControl,
    .controlFire = exe::CdControlF,
    .sync = exe::CD_sync,
};

// BIOS leaves FUN_8003CB9C calls: EnterCriticalSection, OpenEvent, ExitCriticalSection, CloseEvent,
// InitCARD(1), StartCARD, ChangeClearPad; the handles land in gp-relative slots.
constexpr crash::callback_boot::Program kCallbackBoot{
    .initialize = {exe::Card_Init, exe::Card_Init + exe::Card_Init_size},
    .enterCritical = exe::EnterCriticalSection,
    .openEvent = exe::OpenEvent,
    .exitCritical = exe::ExitCriticalSection,
    .closeEvent = exe::EnableEvent,
    .initializePad = exe::_card_auto,
    .startPad = exe::InitCARD,
    .changeClearPad = exe::_bu_init,
    .handleOffsets = {712u, 716u, 720u, 724u, 752u, 756u, 764u, 768u},
};

constexpr crash::gpu_watchdog::Program kGpuWatchdog{
    .start = {exe::set_alarm, exe::set_alarm + exe::set_alarm_size},
    .check = {exe::get_alarm, exe::get_alarm + exe::get_alarm_size},
    .deadline = exe::g_gpu_alarm_active,
    .pollCount = exe::g_gpu_alarm_timeout_cnt,
    .queueRead = exe::g_gpu_q_read,
    .queueWrite = exe::g_gpu_q_write,
    .statusPointer = exe::g_gpu_stat_reg,
    .dmaAddressPointer = exe::g_gpu_dma2_madr_reg,
    .dmaControlPointer = exe::g_gpu_dma2_chcr_reg,
    .dmaPriorityPointer = exe::g_gpu_dpcr_reg,
    .lastCallback = exe::g_gpu_queue_enabled,
    .lastPayload = exe::g_gpu_alarm_deadline,
    .lastArgument = exe::g_gpu_alarm_counters,
    .criticalToken = exe::g_gpu_reset_cnt,
    .diagnosticFormat = exe::g_str_timeout_init,
    .callbackFormat = exe::g_str_timeout_init_func_08x_08x_08x,
    .log = exe::BIOS_Printf,
    .critical = exe::SetIntrMask,
};

// S0000004.NSD is in an older format, without the loading picture's fields: Title_Loading reads its
// entry table as the picture's size and walks off the end of RAM (issue 0043).
constexpr std::uint32_t kLeftoverScenes[]{0x04u};

constexpr crash::FrameProgram kFrame{
    .coreLoop = {exe::CORE_Loop, exe::CORE_Loop + exe::CORE_Loop_size},
    .initialScene = 0x19u,
    .iteration = {exe::CORE_Loop + 0x6Cu, exe::CORE_Loop + 0x54Cu},
    .transition = {exe::CORE_Loop + 0x54Cu, exe::CORE_Loop + exe::CORE_Loop_size},
    .transitionReturn = exe::CORE_Loop + 0x54Cu,
    .gpuUpdate = {exe::Gpu_Update, exe::Gpu_Update + exe::Gpu_Update_size},
    .firstVSync = exe::Gpu_Update + 0x298u,
    .afterFirstVSync = exe::Gpu_Update + 0x2A0u,
    .secondVSync = exe::Gpu_Update + 0x2C8u,
    .afterVSync = exe::Gpu_Update + 0x2D0u,
    .limiter = std::nullopt,
    .loadingSwap =
        crash::DisplaySwap{
            .body = {exe::Gpu_SwapBuffers, exe::Gpu_SwapBuffers + exe::Gpu_SwapBuffers_size},
            .afterVSync = exe::Gpu_SwapBuffers + 0x40u,
        },
    .loaderPoll = std::nullopt,
    .doneAddress = exe::gp_bonus_return,
    .sceneIdAddress = exe::gp_pbak_mode,
    .sceneRequestAddress = exe::gp_pbak_frame_idx,
    .sceneTable = {exe::g_file_map, 0x3Du, 12u, 0x1FFFFu, kLeftoverScenes},
    .spawns = std::nullopt,
    .rootCounterIncrement = exe::RIncTickCount,
    .setRootCounter = exe::SetRCnt,
    .startRootCounter = exe::StartRCnt,
    .stopRootCounter = exe::StopRCnt,
};

constexpr psx::host::TitleIdentity kIdentity{
    .displayName = CRASH_EXE_TITLE,
    .serial = CRASH_EXE_NAME,
    .slug = "crash1",
    .fileSize = CRASH_EXE_EXPECTED_SIZE,
    .sha256 = CRASH_EXE_SHA256,
    .entry = CRASH_EXE_ENTRY,
    .globalPointer = CRASH_EXE_GP,
    .textAddress = CRASH_EXE_TEXT_ADDRESS,
    .textSize = CRASH_EXE_TEXT_SIZE,
    .stackAddress = CRASH_EXE_STACK_ADDRESS,
    .stackOffset = CRASH_EXE_STACK_OFFSET,
    .discEnvVar = "PSXPORT_CRASH1_DISC",
    .discExecutablePath = CRASH_EXE_NAME,
    .discCrc32 = "41B5F211",
};

// Level_Restart, the checkpoint restore a death's GOOL op and a bonus round's return call: its Level_Update puts the
// camera on the saved path in the tick it runs (crash-bandicoot-decomp src/main/level/checkpoint.c, update.c).
// Cam_Update has no prepared cut or zone walk mode.
constexpr crash::CameraCutFacts kCameraCuts{.loadCheckpoint = exe::Level_Restart};

// The HUD (crash-bandicoot-decomp docs/notes/hud.md): DispC's lives and fruit (0, 1, 12 as 0), their digits (10), the
// bonus tokens just collected (5, which blink by stepping off the screen) and held (11); ShadC's boss health bar (4)
// and its pieces (5); FruiC state 12, a pickup flying to its counter.
constexpr std::array<crash::HudFacts::Element, 2> kHudElements{{
    {.eid = 0x4E938CCDu, .standing = crash::subtypes({0, 1, 5, 11, 12}), .following = crash::subtypes({10})},
    {.eid = 0x6C8946CDu, .standing = crash::subtypes({4}), .following = crash::subtypes({5})},
}};
constexpr crash::HudFacts kHud{
    .exec = frame_facts::object::kExec,
    .creator = frame_facts::object::kCreator,
    .parent = frame_facts::object::kParent,
    .state = frame_facts::object::kState,
    .stateTime = frame_facts::object::kStateTime,
    .subtype = frame_facts::object::kSubtype,
    .position = frame_facts::object::kTrans,
    .target = frame_facts::object::kTarget,
    .elements = kHudElements,
    .pickup = {.eid = 0x52DBC94Du, .state = 12u},
    .arrival = std::nullopt,
};

// The buttons in the save screens' and the results screen's texts: "~c0~sx800~+~sx400~~c1 LOAD GAME".
constexpr std::array<crash::PromptFacts::ButtonGlyph, 3> kButtonGlyphs{{
    {'+', psx::input::kButtonCross},
    {'^', psx::input::kButtonTriangle},
    {'*', psx::input::kButtonCircle},
}};
constexpr crash::PromptFacts kPrompts{
    .drawString = exe::Gool_TextStringTransform,
    .drawGlyph = exe::Gfx_TransformFontChar,
    .glyphBytes = 12u,
    .buildBuffer = exe::g_ot_cur,
    .packetCursor = DrawContext::kPrimsTail,
    .buttons = kButtonGlyphs,
    .unshadedOnly = false,
};

// WinGC's story intro takes Start itself (state 16); the ending has no pad test. Both end with substate 6 and scene
// 0x19.
constexpr crash::Film kFilms[]{{.scene = 0x38u, .button = psx::input::kButtonStart},
                               {.scene = 0x39u, .button = psx::input::kButtonStart, .next = 0x19u}};
constexpr crash::FilmFacts kFilmFacts{.globals = exe::g_game_substate - 17u * 4u,
                                      .pressed = exe::g_gool_pads,
                                      .titleScene = 0x19u,
                                      .films = kFilms,
                                      .holdsPause = false,
                                      .endSubstate = 0x600u,
                                      .clearsSpawn = false};

constexpr crash::TitleFacts kFacts{
    .crt0 = kCrt0,
    .staticConstructors = exe::__main,
    .useCdAddress = exe::gp_use_cd,
    .init = exe::Core_Init,
    .libcdInit = kLibcdInit,
    .stockLibcd = kStockLibcd,
    .callbackBoot = kCallbackBoot,
    .gpuWatchdog = kGpuWatchdog,
    .frame = kFrame,
    .lifeScript = {.player = frame_facts::kPlayer,
                   .objectEntry = frame_facts::object::kExec,
                   .noLifeLeft = 0x8227C003u,
                   .takeLife = 0x01801E41u},
    // Upstream's names for the two volumes mislead (crash-bandicoot-decomp docs/our-names.md).
    .options = {.mono = exe::g_stereo_disabled,
                .effectsVolume = exe::g_cur_map_level,
                .musicVolume = exe::g_levels_unlocked,
                .fullVolume = 0xFFu,
                .appliers = crash::GameOptionFacts::Appliers{.effects = exe::Audio_SetVoiceMVol,
                                                             .music = exe::Midi_ResetSeqVol},
                .padOptions = std::nullopt,
                .pauseAllowed = std::nullopt,
                .noBoxCounter = true},
    .vsync = {exe::VSync, exe::VSync + exe::VSync_size},
    .vsyncQueryCounter = exe::g_vsync_cb_active_cnt,
    .codeModuleArena = {},
    .padBuffers = std::nullopt,
    // Crash 1 predates the DualShock: its pad routine reads the digital packet.
    .analogPad = false,
    .replay = std::nullopt,
    .hud = kHud,
    .hudQueue = std::nullopt,
    .poses = std::nullopt,
    .cameraCuts = kCameraCuts,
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

} // namespace crash1
