# SlabBoard's own nice!view status screen (left half, BLE central).
#
# Replaces the stock nice_view central screen so it can show BOTH halves'
# battery and connection state. slabboard_left.conf turns the stock widget
# off (CONFIG_NICE_VIEW_WIDGET_STATUS=n) so its zmk_display_status_screen()
# does not collide with ours. The right half has no display and skips this.
if(CONFIG_ZMK_DISPLAY AND CONFIG_SHIELD_NICE_VIEW AND CONFIG_ZMK_SPLIT_ROLE_CENTRAL AND NOT CONFIG_NICE_VIEW_WIDGET_STATUS)
  zephyr_library_include_directories(${CMAKE_SOURCE_DIR}/include)
  zephyr_library_sources(status/status_screen.c)
  zephyr_library_sources(status/bolt.c)
endif()
