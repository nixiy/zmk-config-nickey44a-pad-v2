# Bundled until the standalone touch-inertia module is published and SHA-pinned.
add_subdirectory(modules/zmk-input-processor-touch-inertia)
add_subdirectory(modules/zmk-input-processor-touch-swipe)

# ZMK v0.3 keeps behavior headers private to app, but the dial builds as a Zephyr library.
if(CONFIG_ZMK_HIRES_DIAL AND CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
  zephyr_include_directories(${APPLICATION_SOURCE_DIR}/include)
endif()
