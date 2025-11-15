idf_component_register(
    SRCS "src/fried_esp_cyd_screen.c" "src/lcd.c" "src/touch.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_lcd driver esp_timer
)
