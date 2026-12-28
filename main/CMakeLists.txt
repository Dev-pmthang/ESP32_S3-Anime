idf_component_register(
    SRCS "main.cpp" "display.cpp" "gfx.cpp" "chibi.cpp" "chibi_anim.cpp" "chibi_fx.cpp" "chibi_show.cpp" "chibi_aura.cpp" "chibi_clip.cpp"
    INCLUDE_DIRS "."
    EMBED_FILES "chibi_art.bin"
    REQUIRES esp_lcd esp_driver_spi esp_driver_gpio esp_driver_ledc esp_timer
)
target_compile_options(${COMPONENT_LIB} PRIVATE -O3 -fno-math-errno -Wno-missing-field-initializers)
