# SPDX-License-Identifier: MIT

if(CONFIG_KEEBART_SPATIAL_RGB)
  function(keebart_install_spatial_underglow)
    get_target_property(sources app SOURCES)
    list(FILTER sources EXCLUDE REGEX "(^|/)src/rgb_underglow\\.c$")
    # Reactive observers must run before the keymap consumes position events.
    list(INSERT sources 0 "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/src/rgb/spatial_underglow.c")
    set_property(TARGET app PROPERTY SOURCES "${sources}")
  endfunction()
  cmake_language(DEFER DIRECTORY ${APPLICATION_SOURCE_DIR} CALL keebart_install_spatial_underglow)

  if(BOARD MATCHES "^sofle_choc_pro(_de(_art)?)?_(left|right)$")
    set(geometry SOFLE)
  elseif(BOARD MATCHES "^piantor_pro_bt(_de)?(_5col)?_(left|right)$")
    set(geometry PIANTOR)
  elseif(BOARD MATCHES "^corne_choc_pro(_de)?(_5col)?_(left|right)$")
    set(geometry CORNE)
  else()
    message(FATAL_ERROR "Keebart spatial RGB has no geometry for ${BOARD}")
  endif()

  target_compile_definitions(app PRIVATE KEEBART_RGB_GEOMETRY_${geometry})
  if(BOARD MATCHES "_right$")
    target_compile_definitions(app PRIVATE KEEBART_RGB_RIGHT)
  endif()
  # ZMK v0.3 declares its default before module Kconfig. Floor the stack at
  # its allocation site to cover the SPI call chain and an FP exception frame.
  set(keebart_rgb_stack_min 1024)
  if(CONFIG_ZMK_LOW_PRIORITY_THREAD_STACK_SIZE LESS keebart_rgb_stack_min)
    set(stack_header "${CMAKE_CURRENT_BINARY_DIR}/spatial_rgb_workqueue_stack.h")
    file(CONFIGURE OUTPUT "${stack_header}" CONTENT
      "#undef CONFIG_ZMK_LOW_PRIORITY_THREAD_STACK_SIZE
#define CONFIG_ZMK_LOW_PRIORITY_THREAD_STACK_SIZE @keebart_rgb_stack_min@
"
      @ONLY)
    set_property(SOURCE "${APPLICATION_SOURCE_DIR}/src/workqueue.c"
      DIRECTORY "${APPLICATION_SOURCE_DIR}" APPEND PROPERTY COMPILE_OPTIONS -include "${stack_header}")
  endif()

  zephyr_include_directories(src/rgb)
  target_sources(app PRIVATE
    src/rgb/render.c
    src/rgb/slots.c
  )
endif()
