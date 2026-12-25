zephyr_library_named(nickey_azoteq)

zephyr_library_sources_ifdef(CONFIG_INPUT_TPS43 tps43.c)
target_sources_ifdef(CONFIG_INPUT_TPS43 app PRIVATE tps43_idle_sleeper.c)

if(CONFIG_INPUT_TPS43 AND CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
  target_sources(app PRIVATE input_processor_drag.c)
endif()
