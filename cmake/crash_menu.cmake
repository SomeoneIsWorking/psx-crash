# The overlay menu of one game: the shared document and style of assets/menu with this game's name, rows and colours,
# beside its own frame and cursor (assets/menu/<title>).

# crash_menu(<title> NAME <heading> CHOSEN <colour> ROW <colour> HEADING <colour> NOTE <colour> OUTLINE <colour>
#            [CONTROLS_HELP <text>] [CONTROLS_ROWS <rml>])
function(crash_menu title)
  cmake_parse_arguments(PARSE_ARGV 1 MENU "" "NAME;CHOSEN;ROW;HEADING;NOTE;OUTLINE;CONTROLS_HELP;CONTROLS_ROWS" "")
  set(MENU_TITLE "${MENU_NAME}")
  if(NOT MENU_CONTROLS_HELP)
    set(MENU_CONTROLS_HELP "Keys, controller buttons, and buttons on a touch screen.")
  endif()
  set(art "${CMAKE_CURRENT_SOURCE_DIR}/assets/menu")
  set(folder "${CMAKE_CURRENT_BINARY_DIR}/menu/${title}")
  configure_file("${art}/menu.rml.in" "${folder}/menu.rml" @ONLY)
  configure_file("${art}/menu.rcss.in" "${folder}/menu.rcss" @ONLY)
  foreach(file "Skranji-Bold.ttf" "arrow_left.png" "arrow_right.png" "${title}/frame.png" "${title}/cursor.png")
    cmake_path(GET file FILENAME name)
    configure_file("${art}/${file}" "${folder}/${name}" COPYONLY)
  endforeach()
  psxport_add_menu_skin(${title}_runtime NAME ${title} DIR "${folder}")
endfunction()
