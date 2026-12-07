set(MIKKTSPACE_INCLUDE_DIR ${INCLUDES_BASE_DIR}/mikktspace)
set(SDL_SOUND_DIR ${INCLUDES_BASE_DIR}/sdl-sound)

add_library(fmt.hdll
    fmt.c
    sha1.c
    dxt.c
    mikkt.c
    ${MIKKTSPACE_INCLUDE_DIR}/mikktspace.c
    ${SDL_SOUND_DIR}/src/SDL_sound.c
    ${SDL_SOUND_DIR}/src/SDL_sound_aiff.c
    ${SDL_SOUND_DIR}/src/SDL_sound_au.c
    ${SDL_SOUND_DIR}/src/SDL_sound_flac.c
    ${SDL_SOUND_DIR}/src/SDL_sound_modplug.c
    ${SDL_SOUND_DIR}/src/SDL_sound_mp3.c
    ${SDL_SOUND_DIR}/src/SDL_sound_raw.c
    ${SDL_SOUND_DIR}/src/SDL_sound_shn.c
    ${SDL_SOUND_DIR}/src/SDL_sound_voc.c
    ${SDL_SOUND_DIR}/src/SDL_sound_vorbis.c
    ${SDL_SOUND_DIR}/src/SDL_sound_wav.c
    ${SDL_SOUND_DIR}/src/libmodplug/fastmix.c
    ${SDL_SOUND_DIR}/src/libmodplug/load_669.c
    ${SDL_SOUND_DIR}/src/libmodplug/load_amf.c
    ${SDL_SOUND_DIR}/src/libmodplug/load_ams.c
    ${SDL_SOUND_DIR}/src/libmodplug/load_dbm.c
    ${SDL_SOUND_DIR}/src/libmodplug/load_dmf.c
    ${SDL_SOUND_DIR}/src/libmodplug/load_dsm.c
    ${SDL_SOUND_DIR}/src/libmodplug/load_far.c
    ${SDL_SOUND_DIR}/src/libmodplug/load_gdm.c
    ${SDL_SOUND_DIR}/src/libmodplug/load_it.c
    ${SDL_SOUND_DIR}/src/libmodplug/load_mdl.c
    ${SDL_SOUND_DIR}/src/libmodplug/load_med.c
    ${SDL_SOUND_DIR}/src/libmodplug/load_mod.c
    ${SDL_SOUND_DIR}/src/libmodplug/load_mt2.c
    ${SDL_SOUND_DIR}/src/libmodplug/load_mtm.c
    ${SDL_SOUND_DIR}/src/libmodplug/load_okt.c
    ${SDL_SOUND_DIR}/src/libmodplug/load_psm.c
    ${SDL_SOUND_DIR}/src/libmodplug/load_ptm.c
    ${SDL_SOUND_DIR}/src/libmodplug/load_s3m.c
    ${SDL_SOUND_DIR}/src/libmodplug/load_stm.c
    ${SDL_SOUND_DIR}/src/libmodplug/load_ult.c
    ${SDL_SOUND_DIR}/src/libmodplug/load_umx.c
    ${SDL_SOUND_DIR}/src/libmodplug/load_xm.c
    ${SDL_SOUND_DIR}/src/libmodplug/mmcmp.c
    ${SDL_SOUND_DIR}/src/libmodplug/modplug.c
    ${SDL_SOUND_DIR}/src/libmodplug/snd_dsp.c
    ${SDL_SOUND_DIR}/src/libmodplug/snd_flt.c
    ${SDL_SOUND_DIR}/src/libmodplug/snd_fx.c
    ${SDL_SOUND_DIR}/src/libmodplug/sndfile.c
    ${SDL_SOUND_DIR}/src/libmodplug/sndmix.c
)

if (WIN32)
    set(ZLIB_INCLUDE_DIRS ${INCLUDES_BASE_DIR}/zlib)

    target_sources(fmt.hdll PRIVATE
        ${INCLUDES_BASE_DIR}/zlib/adler32.c
        ${INCLUDES_BASE_DIR}/zlib/crc32.c
        ${INCLUDES_BASE_DIR}/zlib/deflate.c
        ${INCLUDES_BASE_DIR}/zlib/inffast.c
        ${INCLUDES_BASE_DIR}/zlib/inflate.c
        ${INCLUDES_BASE_DIR}/zlib/inftrees.c
        ${INCLUDES_BASE_DIR}/zlib/trees.c
        ${INCLUDES_BASE_DIR}/zlib/zutil.c
    )
else()
    find_package(ZLIB REQUIRED)
endif()

# --- SDL3 & SDL3_image ---
set(SDL3_IMAGE_INCLUDE_DIRS "")
set(SDL3_IMAGE_LIBRARIES "")

if(TARGET SDL3::SDL3)
    list(APPEND SDL3_IMAGE_LIBRARIES SDL3::SDL3)
else()
    find_package(SDL3 QUIET)
    if(SDL3_FOUND)
        list(APPEND SDL3_IMAGE_LIBRARIES SDL3::SDL3)
    elseif(WIN32)
        set(SDL_ARCH_DIR ${INCLUDES_BASE_DIR}/sdl/lib/$<IF:$<EQUAL:${CMAKE_SIZEOF_VOID_P},8>,x64,x86>)
        find_library(SDL3_LIB NAMES SDL3 PATHS
            ${INCLUDES_BASE_DIR}/sdl/lib/x64
            ${INCLUDES_BASE_DIR}/sdl/lib/x86
            ${INCLUDES_BASE_DIR}/sdl/lib
            NO_DEFAULT_PATH
        )
        if(NOT SDL3_LIB)
            find_library(SDL3_LIB NAMES SDL3 REQUIRED)
        endif()
        list(APPEND SDL3_IMAGE_INCLUDE_DIRS
            ${INCLUDES_BASE_DIR}/sdl
            ${INCLUDES_BASE_DIR}/sdl/include
        )
        list(APPEND SDL3_IMAGE_LIBRARIES ${SDL3_LIB})
    else()
        pkg_check_modules(SDL3 REQUIRED sdl3)
        list(APPEND SDL3_IMAGE_INCLUDE_DIRS ${SDL3_INCLUDE_DIRS})
        list(APPEND SDL3_IMAGE_LIBRARIES ${SDL3_LIBRARIES})
    endif()
endif()

if(TARGET SDL3_image::SDL3_image)
    list(APPEND SDL3_IMAGE_LIBRARIES SDL3_image::SDL3_image)
else()
    find_package(SDL3_image QUIET)
    if(SDL3_image_FOUND)
        list(APPEND SDL3_IMAGE_LIBRARIES SDL3_image::SDL3_image)
    elseif(WIN32)
        find_library(SDL3_IMAGE_LIB NAMES SDL3_image PATHS
            ${INCLUDES_BASE_DIR}/sdl-image/lib/x64
            ${INCLUDES_BASE_DIR}/sdl-image/lib/x86
            ${INCLUDES_BASE_DIR}/sdl-image/lib
            NO_DEFAULT_PATH
        )
        if(NOT SDL3_IMAGE_LIB)
            find_library(SDL3_IMAGE_LIB NAMES SDL3_image REQUIRED)
        endif()
        list(APPEND SDL3_IMAGE_INCLUDE_DIRS
            ${INCLUDES_BASE_DIR}/sdl-image
            ${INCLUDES_BASE_DIR}/sdl-image/include
        )
        list(APPEND SDL3_IMAGE_LIBRARIES ${SDL3_IMAGE_LIB})
    else()
        pkg_check_modules(SDL3_IMG REQUIRED sdl3-image)
        list(APPEND SDL3_IMAGE_INCLUDE_DIRS ${SDL3_IMG_INCLUDE_DIRS})
        list(APPEND SDL3_IMAGE_LIBRARIES ${SDL3_IMG_LIBRARIES})
    endif()
endif()

set_as_hdll(fmt)

target_include_directories(fmt.hdll
    PRIVATE
    ${ZLIB_INCLUDE_DIRS}
    ${SDL3_IMAGE_INCLUDE_DIRS}
    ${MIKKTSPACE_INCLUDE_DIR}
    ${SDL_SOUND_DIR}/include
    ${SDL_SOUND_DIR}/src
)

target_compile_definitions(fmt.hdll
    PRIVATE
    SOUND_SUPPORTS_MIDI=0
    SOUND_SUPPORTS_COREAUDIO=0
)

target_link_libraries(fmt.hdll
    libhl
    ${ZLIB_LIBRARIES}
    ${SDL3_IMAGE_LIBRARIES}
)

if(UNIX)
    target_link_libraries(fmt.hdll m)
endif()

install(
    TARGETS
        fmt.hdll
    DESTINATION ${HDLL_DESTINATION}
)