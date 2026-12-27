if(CONFIG_ZMK_DISPLAY AND CONFIG_SHARP_MIP_WIDGET_STATUS)
  zephyr_library_include_directories(${CMAKE_SOURCE_DIR}/include)
  zephyr_library_sources(custom_status_screen.c)
  zephyr_library_sources(widgets/bolt.c)
  zephyr_library_sources(widgets/util.c)
  zephyr_library_sources_ifdef(CONFIG_SHARP_MIP_RUNTIME_ART_SWITCH src/sharp_mip_behavior.c)

  if(NOT CONFIG_ZMK_SPLIT OR CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    if(CONFIG_SHARP_MIP_CENTRAL_RUNTIME_SWITCH)
      zephyr_library_sources(
        src/sharp_mip_central_style_behavior.c
        widgets/status.c
        widgets/central_styles/strata.c
        widgets/central_styles/compact.c
        widgets/central_styles/wpm_gauge.c
        widgets/central_styles/battery_minimal.c
        widgets/central_styles/bold_type.c
        widgets/central_styles/fonts/pixel_operator_mono.c
        widgets/central_styles/fonts/pixel_operator_mono_bold.c
      )
    elseif(CONFIG_SHARP_MIP_CENTRAL_STYLE_STRATA)
      zephyr_library_sources(widgets/central_styles/strata.c)
    elseif(CONFIG_SHARP_MIP_CENTRAL_STYLE_COMPACT)
      zephyr_library_sources(widgets/central_styles/compact.c)
    elseif(CONFIG_SHARP_MIP_CENTRAL_STYLE_WPM_GAUGE)
      zephyr_library_sources(widgets/central_styles/wpm_gauge.c
                             widgets/central_styles/fonts/pixel_operator_mono.c)
    elseif(CONFIG_SHARP_MIP_CENTRAL_STYLE_BATTERY_MINIMAL)
      zephyr_library_sources(widgets/central_styles/battery_minimal.c
                             widgets/central_styles/fonts/pixel_operator_mono_bold.c)
    elseif(CONFIG_SHARP_MIP_CENTRAL_STYLE_BOLD_TYPE)
      zephyr_library_sources(widgets/central_styles/bold_type.c)
    else()
      zephyr_library_sources(widgets/status.c)
    endif()
    zephyr_library_sources_ifdef(CONFIG_SHARP_MIP_CENTRAL_BONGO_CAT widgets/bongo_cat_art.c)
    zephyr_library_sources_ifdef(CONFIG_SHARP_MIP_CENTRAL_MODIFIERS widgets/modifiers_status.c)
    zephyr_library_sources_ifdef(CONFIG_SHARP_MIP_CENTRAL_HID_INDICATORS widgets/hid_indicators_status.c)
    zephyr_library_sources_ifdef(CONFIG_SHARP_MIP_CENTRAL_RAW_HID src/raw_hid_telemetry.c)
    zephyr_library_sources_ifdef(CONFIG_SHARP_MIP_CENTRAL_RAW_HID widgets/raw_hid_status.c)
    if(CONFIG_SHARP_MIP_CENTRAL_RGB_CONTROL_OVERLAY)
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
        # Verify the final order in the CI linker map.
        list(INSERT app_sources ${keymap_index}
             "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/widgets/rgb_control_overlay.c")
        set_property(TARGET app PROPERTY SOURCES "${app_sources}")
      endfunction()

      # The shield can load before ZMK registers the app sources.
      cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL sharp_mip_insert_rgb_control_overlay)
    endif()
  else()
    zephyr_library_sources(widgets/art.c)
    if(CONFIG_SHARP_MIP_DISPLAY_PRESET_URCHIN_LOOP OR CONFIG_SHARP_MIP_RUNTIME_ART_ANIM)
      zephyr_library_sources(widgets/art_urchin.c)
    endif()
    zephyr_library_sources(widgets/peripheral_status.c)
  endif()
endif()
