cmake_minimum_required(VERSION 3.22.1)
project(spinwin_android LANGUAGES C CXX)

include(FetchContent)

# Build SDL2 from its official source for each Android ABI.
# SDL2's Android platform backend is enabled automatically by the NDK toolchain.
set(SDL_SHARED OFF CACHE BOOL "Build SDL2 as a static library" FORCE)
set(SDL_STATIC ON CACHE BOOL "Build SDL2 static library" FORCE)
set(SDL_TEST OFF CACHE BOOL "Do not build SDL2 test programs" FORCE)
set(SDL_TESTS OFF CACHE BOOL "Do not build SDL2 test programs" FORCE)
set(SDL2_DISABLE_INSTALL ON CACHE BOOL "Skip SDL2 install rules" FORCE)

FetchContent_Declare(
    SDL2
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG release-2.30.11
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(SDL2)

# SDL2_ttf supplies the font rendering used by the existing Win32 GDI layer.
# Build its FreeType dependency from the upstream submodule for Android.
set(SDL2TTF_VENDORED ON CACHE BOOL "Build FreeType from source" FORCE)
set(SDL2TTF_HARFBUZZ OFF CACHE BOOL "Disable optional text shaping" FORCE)
set(SDL2TTF_SAMPLES OFF CACHE BOOL "Do not build SDL_ttf samples" FORCE)
set(SDL2TTF_INSTALL OFF CACHE BOOL "Do not install SDL_ttf" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build SDL_ttf statically" FORCE)
FetchContent_Declare(
    SDL2_ttf
    GIT_REPOSITORY https://github.com/libsdl-org/SDL_ttf.git
    GIT_TAG release-2.22.0
    GIT_SHALLOW TRUE
    GIT_SUBMODULES external/freetype
    GIT_SUBMODULES_RECURSE TRUE
)
FetchContent_MakeAvailable(SDL2_ttf)

# The HLE sources include SDL_ttf using the conventional SDL2/ header path.
FetchContent_GetProperties(SDL2_ttf SOURCE_DIR SDL2_TTF_SOURCE_DIR)
set(SPINWIN_TTF_INCLUDE_DIR ${CMAKE_CURRENT_BINARY_DIR}/sdl2-ttf-include)
file(MAKE_DIRECTORY ${SPINWIN_TTF_INCLUDE_DIR}/SDL2)
configure_file(${SDL2_TTF_SOURCE_DIR}/SDL_ttf.h
               ${SPINWIN_TTF_INCLUDE_DIR}/SDL2/SDL_ttf.h COPYONLY)

add_library(spinwin_android SHARED native-lib.cpp)
target_compile_features(spinwin_android PRIVATE cxx_std_17)
target_include_directories(spinwin_android PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../runtime/win32hle
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../runtime/recomp32
)
target_link_libraries(spinwin_android PRIVATE SDL2-static)

# Compile and link the reconstructed Spin & Win machine-code translation.
set(SPINWIN_RECON_DIR ${CMAKE_CURRENT_SOURCE_DIR}/reconstructed)
# Compile the split translation units; the monolithic source exceeds practical
# source-reader/compiler limits and is not used by this Android build.
file(GLOB SPINWIN_RECOMP_SPLIT_SOURCES CONFIGURE_DEPENDS
    "${SPINWIN_RECON_DIR}/c/recomp_0000_split/recomp_0000_part*.c"
)
if(NOT SPINWIN_RECOMP_SPLIT_SOURCES)
    message(FATAL_ERROR "No split recomp_0000 source files found")
endif()
add_library(spinwin_reconstructed OBJECT
    ${SPINWIN_RECOMP_SPLIT_SOURCES}
    ${SPINWIN_RECON_DIR}/c/recomp_dispatch.c
)
target_include_directories(spinwin_reconstructed PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../runtime/recomp32
    ${SPINWIN_RECON_DIR}/c
    ${SPINWIN_RECON_DIR}/c/recomp_0000_split
)
target_compile_definitions(spinwin_reconstructed PRIVATE RECOMP_GENERATED_CODE)
# The generated function bodies call other lifted functions before their
# definitions; preload the generated prototypes to satisfy strict Clang C99.
target_compile_options(spinwin_reconstructed PRIVATE
    -include ${SPINWIN_RECON_DIR}/c/recomp_funcs.h
)

# Compile the portable Win32 HLE host used by the reconstructed PE.
set(SPINWIN_MANUAL_C_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../docs/analysis/manual_c)
set(SPINWIN_HLE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../runtime/win32hle)
add_library(spinwin_win32hle OBJECT
    ${SPINWIN_HLE_DIR}/host_lite.c
    ${SPINWIN_HLE_DIR}/guest_mem.c
    ${SPINWIN_HLE_DIR}/guest_seh.c
    ${SPINWIN_HLE_DIR}/pe_loader.c
    ${SPINWIN_HLE_DIR}/host.c
    ${SPINWIN_HLE_DIR}/hle_path.c
    ${SPINWIN_HLE_DIR}/module.c
    ${SPINWIN_HLE_DIR}/shell32.c
    ${SPINWIN_HLE_DIR}/fmod.c
    ${SPINWIN_HLE_DIR}/stb_vorbis.c
    ${SPINWIN_HLE_DIR}/kernel32.c
    ${SPINWIN_HLE_DIR}/kernel32_ext.c
    ${SPINWIN_HLE_DIR}/kernel32_crt.c
    ${SPINWIN_HLE_DIR}/user32.c
    ${SPINWIN_HLE_DIR}/gdi32.c
    ${SPINWIN_HLE_DIR}/winmm.c
    ${SPINWIN_HLE_DIR}/ddraw.c
    ${SPINWIN_HLE_DIR}/ddraw_bridge.c
    ${SPINWIN_HLE_DIR}/spinwin_surface_pool_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_surface_pool_release_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_surface_restore_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_rect_fill_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_opaque_bltfast_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_mask_blit_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_mask_extended_blit_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_frame_flip_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_text_out_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_text_measure_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_cursor_delta_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_cursor_release_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_cursor_recenter_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_context_state_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_text_input_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_frame_input_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_joystick_poll_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_random_seed_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_random_step_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_text_buffer_copy_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_escape_gate_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_timer_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_file_enumeration_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_display_transition_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_pixel_format.c
    ${SPINWIN_HLE_DIR}/spinwin_pixel_format_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_pixel_convert.c
    ${SPINWIN_HLE_DIR}/spinwin_pixel_convert_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_pixel_convert_one_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_planar_to_chunky.c
    ${SPINWIN_HLE_DIR}/spinwin_planar_to_chunky_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_byterun.c
    ${SPINWIN_HLE_DIR}/spinwin_byterun_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_runtime_helpers.c
    ${SPINWIN_HLE_DIR}/spinwin_runtime_helpers_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_rgb555_dither.c
    ${SPINWIN_HLE_DIR}/spinwin_rgb555_dither_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_rgb565_dither_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_resource_reader_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_window_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_windowed_present_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_extended_blit_entry.c
    ${SPINWIN_HLE_DIR}/spinwin_rect_border_entry.c
    ${SPINWIN_MANUAL_C_DIR}/spinwin_surface_pool.c
    ${SPINWIN_MANUAL_C_DIR}/spinwin_surface_pool_release.c
    ${SPINWIN_MANUAL_C_DIR}/spinwin_surface_restore.c
    ${SPINWIN_MANUAL_C_DIR}/spinwin_rect_fill.c
    ${SPINWIN_MANUAL_C_DIR}/spinwin_blit_clip.c
    ${SPINWIN_MANUAL_C_DIR}/spinwin_bltfast.c
    ${SPINWIN_MANUAL_C_DIR}/spinwin_mask_blit.c
    ${SPINWIN_MANUAL_C_DIR}/spinwin_extended_blit.c
    ${SPINWIN_MANUAL_C_DIR}/spinwin_mask_extended_blit.c
    ${SPINWIN_MANUAL_C_DIR}/spinwin_rect_border.c
    ${SPINWIN_MANUAL_C_DIR}/spinwin_directdraw_create_surface.c
    ${SPINWIN_HLE_DIR}/d3d.c
    ${SPINWIN_HLE_DIR}/d3d_raster.c
    ${SPINWIN_HLE_DIR}/screen.c
    ${SPINWIN_HLE_DIR}/gdidc.c
    ${SPINWIN_HLE_DIR}/dinput.c
    ${SPINWIN_HLE_DIR}/dsound.c
    ${SPINWIN_HLE_DIR}/advapi32.c
    ${SPINWIN_HLE_DIR}/storage.c
    ${SPINWIN_HLE_DIR}/lz32.c
    ${SPINWIN_HLE_DIR}/wsock32.c
    ${SPINWIN_HLE_DIR}/ole32.c
    ${SPINWIN_HLE_DIR}/mss.c
    ${SPINWIN_HLE_DIR}/bink.c
)
target_include_directories(spinwin_win32hle PRIVATE
    ${SPINWIN_HLE_DIR}
    ${SPINWIN_MANUAL_C_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../runtime/recomp32
    ${SPINWIN_TTF_INCLUDE_DIR}
)
target_link_libraries(spinwin_win32hle PRIVATE SDL2-static SDL2_ttf)
target_compile_features(spinwin_win32hle PRIVATE c_std_11)

# Compile the Android touch-to-Win32 input adapter used by the game host.
add_library(spinwin_android_input OBJECT android_input_bridge.c)
target_include_directories(spinwin_android_input PRIVATE
    ${SPINWIN_HLE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../runtime/recomp32
)
target_link_libraries(spinwin_android_input PRIVATE SDL2-static)
target_compile_features(spinwin_android_input PRIVATE c_std_11)

# This Android build targets arm64-v8a only; the 64-bit guest-memory window is used.
# Link the reconstructed engine and Win32 compatibility objects into the
# native library used by the SDL game activity.
target_link_libraries(spinwin_android PRIVATE
    spinwin_reconstructed
    spinwin_win32hle
    spinwin_android_input
    SDL2_ttf
)
