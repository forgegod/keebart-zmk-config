if(CONFIG_ZMK_DISPLAY AND CONFIG_SHARP_MIP_WIDGET_STATUS)
  zephyr_library_include_directories(${CMAKE_SOURCE_DIR}/include)
  zephyr_library_sources(custom_status_screen.c)

  if((NOT CONFIG_ZMK_SPLIT OR CONFIG_ZMK_SPLIT_ROLE_CENTRAL) AND
     CONFIG_SHARP_MIP_CENTRAL_RGB_CONTROL_OVERLAY)
    function(sharp_mip_insert_rgb_control_overlay)
      get_target_property(app_sources app SOURCES)
      list(FIND app_sources "src/keymap.c" keymap_index)
      if(keymap_index EQUAL -1)
        get_target_property(app_source_dir app SOURCE_DIR)
        list(FIND app_sources "${app_source_dir}/src/keymap.c" keymap_index)
      endif()
      if(keymap_index EQUAL -1)
        message(FATAL_ERROR "Sharp MIP RGB overlay requires src/keymap.c in app SOURCES")
      endif()

      # ZMK_SUBSCRIPTION entries in .event_subscription follow object link order.
      list(INSERT app_sources ${keymap_index}
           "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/widgets/rgb_control_overlay.c")
      set_property(TARGET app PROPERTY SOURCES "${app_sources}")
    endfunction()

    # The shield can load before ZMK registers the app sources.
    cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL sharp_mip_insert_rgb_control_overlay)
  endif()

  # The upstream workflow packages only binaries. Inspect the final GNU map here.
  if(CONFIG_SHARP_MIP_CENTRAL_RGB_CONTROL_OVERLAY AND CONFIG_LD_LINKER_SCRIPT_SUPPORTED)
    set(overlay_role central)
    if(CONFIG_ZMK_SPLIT AND NOT CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
      set(overlay_role peripheral)
    endif()
    set_property(GLOBAL APPEND PROPERTY extra_post_build_commands
      COMMAND ${PYTHON_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/../../../scripts/check_rgb_overlay.py"
              "${KERNEL_MAP_NAME}" "${overlay_role}")
  endif()

  if(CONFIG_SHARP_MIP_KEEBART_PRESET)
    # v0.3 declares its 2048-byte thread default before shield Kconfig. Apply
    # the paired minimum only to the translation unit allocating that stack.
    if(CONFIG_ZMK_DISPLAY_DEDICATED_THREAD_STACK_SIZE LESS CONFIG_ZMK_DISPLAY_WORK_QUEUE_DEDICATED_STACK_SIZE)
      set(stack_header "${CMAKE_CURRENT_BINARY_DIR}/keebart_display_stack.h")
      file(CONFIGURE OUTPUT "${stack_header}" CONTENT [[
#ifdef SHARP_MIP_KEEBART_DISPLAY_MAIN
#undef CONFIG_ZMK_DISPLAY_DEDICATED_THREAD_STACK_SIZE
#define CONFIG_ZMK_DISPLAY_DEDICATED_THREAD_STACK_SIZE CONFIG_ZMK_DISPLAY_WORK_QUEUE_DEDICATED_STACK_SIZE
#endif
]])
      set_property(SOURCE "${CMAKE_SOURCE_DIR}/src/display/main.c" DIRECTORY "${CMAKE_SOURCE_DIR}"
                   APPEND PROPERTY COMPILE_DEFINITIONS SHARP_MIP_KEEBART_DISPLAY_MAIN)
      target_compile_options(app PRIVATE "SHELL:-include ${stack_header}")
    endif()

    zephyr_library_include_directories(keebart_presets)
    if(CONFIG_SHARP_MIP_KEEBART_PRESET_KEEBART_HORIZON)
      set(preset "${CMAKE_CURRENT_SOURCE_DIR}/keebart_presets/presets/keebart_horizon/preset.c")
    else()
      # The pinned data project has no zephyr/module.yml. West puts it at the workspace root.
      set(preset_root "${ZEPHYR_KEEBART_DISPLAY_PRESETS_MODULE_DIR}")
      if(NOT preset_root)
        set(preset_root "${WEST_TOPDIR}/keebart-display-presets")
      endif()
      foreach(id famyliar forest_friends frog_pond keebart_worldwave keebart_worldwave_crab
                 rolling unix vim z16068)
        string(TOUPPER "${id}" symbol)
        if(CONFIG_SHARP_MIP_KEEBART_PRESET_${symbol})
          set(preset "${preset_root}/presets/community/${id}/sharp_mip/preset.c")
          break()
        endif()
      endforeach()
    endif()
    if(NOT EXISTS "${preset}")
      message(FATAL_ERROR "Missing Sharp MiP source '${preset}'. "
              "Run west update keebart-display-presets or set ZEPHYR_KEEBART_DISPLAY_PRESETS_MODULE_DIR")
    endif()

    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${preset}")
    file(STRINGS "${preset}" first_line LIMIT_COUNT 1)
    set(animation EVENTS)
    if(first_line MATCHES "^//[ \t]*Animation:[ \t]*(events|balanced|always)[ \t]*$")
      string(TOUPPER "${CMAKE_MATCH_1}" animation)
    endif()
    if(CONFIG_ZMK_SPLIT AND NOT CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
      set(widget "${CMAKE_CURRENT_SOURCE_DIR}/widgets/keebart_preset_peripheral.c")
    else()
      set(widget "${CMAKE_CURRENT_SOURCE_DIR}/widgets/keebart_preset_central.c")
    endif()
    set_property(SOURCE "${widget}" TARGET_DIRECTORY ${ZEPHYR_CURRENT_LIBRARY}
                 APPEND PROPERTY COMPILE_DEFINITIONS "SHARP_MIP_KEEBART_ANIM_${animation}")
    zephyr_library_sources("${preset}" src/keebart_key_label.c "${widget}")
    return()
  endif()

  zephyr_library_sources(widgets/bolt.c)
  zephyr_library_sources(widgets/util.c)
  zephyr_library_sources_ifdef(CONFIG_SHARP_MIP_RUNTIME_ART_SWITCH src/sharp_mip_behavior.c)

  if(NOT CONFIG_ZMK_SPLIT OR CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    zephyr_library_sources_ifdef(CONFIG_SHARP_MIP_CENTRAL_RUNTIME_SWITCH
                                 src/sharp_mip_central_style_behavior.c)
    if(CONFIG_SHARP_MIP_CENTRAL_STYLE_DEFAULT OR CONFIG_SHARP_MIP_CENTRAL_RUNTIME_INCLUDE_DEFAULT)
      zephyr_library_sources(widgets/status.c)
    endif()
    if(CONFIG_SHARP_MIP_CENTRAL_STYLE_STRATA OR CONFIG_SHARP_MIP_CENTRAL_RUNTIME_INCLUDE_STRATA)
      zephyr_library_sources(widgets/central_styles/strata.c)
    endif()
    if(CONFIG_SHARP_MIP_CENTRAL_STYLE_COMPACT OR CONFIG_SHARP_MIP_CENTRAL_RUNTIME_INCLUDE_COMPACT)
      zephyr_library_sources(widgets/central_styles/compact.c)
    endif()
    if(CONFIG_SHARP_MIP_CENTRAL_STYLE_WPM_GAUGE OR CONFIG_SHARP_MIP_CENTRAL_RUNTIME_INCLUDE_WPM_GAUGE)
      zephyr_library_sources(widgets/central_styles/wpm_gauge.c
                             widgets/central_styles/fonts/pixel_operator_mono.c)
    endif()
    if(CONFIG_SHARP_MIP_CENTRAL_STYLE_BATTERY_MINIMAL OR CONFIG_SHARP_MIP_CENTRAL_RUNTIME_INCLUDE_BATTERY_MINIMAL)
      zephyr_library_sources(widgets/central_styles/battery_minimal.c
                             widgets/central_styles/fonts/pixel_operator_mono_bold.c)
    endif()
    if(CONFIG_SHARP_MIP_CENTRAL_STYLE_BOLD_TYPE OR CONFIG_SHARP_MIP_CENTRAL_RUNTIME_INCLUDE_BOLD_TYPE)
      zephyr_library_sources(widgets/central_styles/bold_type.c)
    endif()
    zephyr_library_sources_ifdef(CONFIG_SHARP_MIP_CENTRAL_BONGO_CAT widgets/bongo_cat_art.c)
    zephyr_library_sources_ifdef(CONFIG_SHARP_MIP_CENTRAL_MODIFIERS widgets/modifiers_status.c)
    zephyr_library_sources_ifdef(CONFIG_SHARP_MIP_CENTRAL_HID_INDICATORS widgets/hid_indicators_status.c)
    zephyr_library_sources_ifdef(CONFIG_SHARP_MIP_CENTRAL_RAW_HID src/raw_hid_telemetry.c)
    zephyr_library_sources_ifdef(CONFIG_SHARP_MIP_CENTRAL_RAW_HID widgets/raw_hid_status.c)
  else()
    zephyr_library_sources(widgets/art.c)
    if(CONFIG_SHARP_MIP_DISPLAY_PRESET_URCHIN_LOOP OR CONFIG_SHARP_MIP_RUNTIME_ART_ANIM)
      zephyr_library_sources(widgets/art_urchin.c)
    endif()
    zephyr_library_sources(widgets/peripheral_status.c)
  endif()
endif()
