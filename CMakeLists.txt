cmake_minimum_required(VERSION 3.24)
project(crash_port LANGUAGES C CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
find_package(Python3 REQUIRED COMPONENTS Interpreter)

# PSXPORT_DIR: the framework, a symlink to the workspace's live checkout or a clone of its main
# (psxport tools/psxport_fetch.py); defaults to external/psxport.
set(PSXPORT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/psxport" CACHE PATH
    "psxport framework source directory (default: external/psxport)")
if(NOT EXISTS "${PSXPORT_DIR}/cmake/psxport.cmake")
  message(FATAL_ERROR "PSXPORT_DIR=${PSXPORT_DIR} has no cmake/psxport.cmake — run "
                      "./run.sh once to fetch it, or point PSXPORT_DIR at a psxport checkout.")
endif()
include("${PSXPORT_DIR}/cmake/menu_skin.cmake")
add_subdirectory("${PSXPORT_DIR}" psxport_build)

# Each title's guest addresses, generated from its decomp's symbol map (docs/plans/0001).
include("${CMAKE_CURRENT_SOURCE_DIR}/external/symbol-constants/cmake/symbol_constants.cmake")
symbol_constants(crash1_symbols
  IMAGES "${CMAKE_CURRENT_SOURCE_DIR}/external/crash-bandicoot-decomp/config/images.toml"
  NAMESPACE crash1::symbols)
symbol_constants(crash2_symbols
  IMAGES "${CMAKE_CURRENT_SOURCE_DIR}/external/crash2-decomp/config/images.toml"
  NAMESPACE crash2::symbols)
symbol_constants(crash3_symbols
  IMAGES "${CMAKE_CURRENT_SOURCE_DIR}/external/crash3-decomp/config/images.toml"
  NAMESPACE crash3::symbols)

# Includes name the owning directory: "runtime/runtime.h" under game/, "crash1/entry/runtime.h" under titles/.
function(crash_include_roots target)
  target_include_directories(${target} PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/game" "${CMAKE_CURRENT_SOURCE_DIR}/titles")
endfunction()

# The serial-identified executable a title's catalog entry is built from.
function(configure_title_identity target title)
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/titles/${title}/executable.json" identity_manifest)
  foreach(fact
          "CRASH_EXE_ENTRY;header;entry"
          "CRASH_EXE_GP;header;gp"
          "CRASH_EXE_TEXT_ADDRESS;header;text_address"
          "CRASH_EXE_TEXT_SIZE;header;text_size"
          "CRASH_EXE_STACK_ADDRESS;header;stack_address"
          "CRASH_EXE_STACK_OFFSET;header;stack_offset")
    list(POP_FRONT fact definition)
    string(JSON value GET "${identity_manifest}" ${fact})
    target_compile_definitions(${target} PRIVATE "${definition}=${value}u")
  endforeach()
  string(JSON expected_size GET "${identity_manifest}" file_size)
  string(JSON exe_sha256 GET "${identity_manifest}" sha256)
  string(JSON exe_name GET "${identity_manifest}" executable)
  string(JSON exe_title GET "${identity_manifest}" title)
  target_compile_definitions(${target} PRIVATE
    "CRASH_EXE_EXPECTED_SIZE=${expected_size}u"
    "CRASH_EXE_SHA256=\"${exe_sha256}\""
    "CRASH_EXE_NAME=\"${exe_name}\""
    "CRASH_EXE_TITLE=\"${exe_title}\"")
endfunction()

# The title-independent owners: runtime, session, boot services, the frame turn, the world renderer and the draw replay.
add_library(
  crash_game STATIC
  "${CMAKE_CURRENT_SOURCE_DIR}/game/boot/callback_boot.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/boot/gpu_watchdog.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/boot/libcd_init.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/audio/effect_voices.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/frame/camera_cuts.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/frame/entrance_skip.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/gool/early_fruit.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/frame/frame_cut.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/debug/camera_flight.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/debug/debug_menu.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/frame/frame_driver.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/frame/frame_state.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/frame/scene_warp.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/load/load_removal.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/input/prompt_icons.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/runtime/guest_calls.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/options/game_options.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/runtime/runtime.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/runtime/session.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/runtime/warn_once.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/panel/art_stage.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/panel/level_file.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/panel/strip_model.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/render/edge_mirror.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/render/linked_worlds.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/render/far_colour.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/render/hud_queue.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/render/morph_reader.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/render/listed_cover.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/render/moved_margins.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/render/object_margins.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/render/pause_margins.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/render/world_default.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/render/world_margins.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/render/world_modes.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/render/world_pass.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/render/world_renderer.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/render/world_screen.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/replay/draw_replay.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/replay/draw_section.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/replay/fade_level.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/replay/object_walk.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/replay/pose_blend.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/replay/drawn_runs.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/replay/replay_tracks.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/replay/script_lines.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/replay/view_entry.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/gool/box_counter.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/gool/hud_placement.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/gool/text_change.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/gool/spare_life.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/gool/word_patch.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/front_end/game_save.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/front_end/film_skip.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/front_end/logo_skip.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/front_end/menu_continue.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/front_end/options_row.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/front_end/save_screens.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/game/front_end/title_objects.cpp"
)
crash_include_roots(crash_game)
target_compile_features(crash_game PUBLIC cxx_std_20)
# The world modes count Crash 2's instructions, so the shared renderer reads its map.
target_link_libraries(crash_game PUBLIC psxport PRIVATE crash2_symbols)

# One runtime library per title: its facts, its runtime and any title-only owners.
function(add_crash_title title)
  add_library(${title}_runtime STATIC
              "${CMAKE_CURRENT_SOURCE_DIR}/titles/${title}/entry/facts.cpp"
              "${CMAKE_CURRENT_SOURCE_DIR}/titles/${title}/entry/runtime.cpp"
              ${ARGN})
  target_compile_features(${title}_runtime PUBLIC cxx_std_20)
  target_link_libraries(${title}_runtime PUBLIC crash_game ${title}_symbols)
  configure_title_identity(${title}_runtime ${title})
endfunction()

add_crash_title(
  crash1
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/entry/session.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/frame/draw_replay.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/frame/draw_section.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/frame/frame_driver.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/frame/listed_polygons.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/frame/object_walk.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/frame/pose_blend.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/frame/screen_effects.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/hud/box_hud.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/hud/box_totals.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/input/bios_pad_input.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/input/controls.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/input/stick_walk.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/panel/object_model.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/panel/tile_picture.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/panel/title_art.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/render/beach_dunes.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/render/block_pool.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/render/draw_context.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/render/margin_clear.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/render/near_clip.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/render/vertex_views.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/render/screen_sprites.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/render/sky_mirror.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/render/object_cull.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/render/world_margins.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/save/game_save.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/save/save_screens.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/title/logo_skip.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/title/menu_continue.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/title/options_row.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/title/spare_column.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash1/title/title_screen.cpp"
)
add_crash_title(
  crash2
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash2/input/controls.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash2/panel/title_art.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash2/render/world_light.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash2/render/world_modes.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash2/render/world_renderer.cpp"
)
add_crash_title(
  crash3
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash3/input/controls.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash3/input/play_controls.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash3/panel/title_art.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash3/render/far_mirror.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash3/render/near_ground.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash3/render/scene_margins.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash3/render/water_grid.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash3/render/world_renderer.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/titles/crash3/render/world_underwater.cpp"
)

# Each game's menu, in the colours of its own pause menu.
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/crash_menu.cmake")
crash_menu(crash1 NAME "Crash Bandicoot" CHOSEN "#FF8A1E" ROW "#C9A06A" HEADING "#FFD23C" NOTE "#F2E3C4" OUTLINE "#2A0E02")
crash_menu(
  crash2
  NAME "Crash 2" CHOSEN "#FF6A14" ROW "#B98B4C" HEADING "#FF7A1A" NOTE "#DDD8B4" OUTLINE "#1C0C02"
  CONTROLS_HELP "Keys, controller buttons, the jetpack, and buttons on a touch screen."
  CONTROLS_ROWS [[				<select-button adjust="title:jetpack_steering" help="How up and down steer the jetpack."><key>Jetpack steering</key><value></value></select-button>
]])
crash_menu(crash3 NAME "Crash 3" CHOSEN "#FFB01E" ROW "#8FA6E0" HEADING "#FFD84A" NOTE "#CFE0FF" OUTLINE "#0A0630")

add_library(crash_catalog STATIC "${CMAKE_CURRENT_SOURCE_DIR}/product/catalog.cpp")
target_include_directories(crash_catalog PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/product")
target_compile_features(crash_catalog PUBLIC cxx_std_20)
target_link_libraries(crash_catalog PUBLIC crash1_runtime crash2_runtime crash3_runtime)

psxport_add_product(crash_port CATALOG crash::createCatalog HEADER catalog.h LIBRARIES crash_catalog)
psxport_add_first_run_page(crash_port DIR assets/first_run)
