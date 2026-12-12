cmake_minimum_required(VERSION 3.25)
project(AllegroProject LANGUAGES C CXX)

# Check for LunaSVG (optional, for SVG baking)
# Moved below add_library(engine_core) to avoid CMake errors
# set(HAVE_LUNASVG OFF)
# find_package(PkgConfig)
# if(PkgConfig_FOUND)
#   pkg_check_modules(LUNASVG lunasvg)
#   if(LUNASVG_FOUND)
#     set(HAVE_LUNASVG ON)
#     target_include_directories(engine_core PRIVATE ${LUNASVG_INCLUDE_DIRS})
#     target_link_libraries(engine_core PRIVATE ${LUNASVG_LIBRARIES})
#   endif()
# endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5 CACHE STRING "" FORCE)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()


include(FetchContent)

set(GH_HOST "https://github.com")

# 1. Fetch EnTT (Official skypjack archive)
FetchContent_Declare(
  entt
  URL "${GH_HOST}/skypjack/entt/archive/refs/tags/v3.14.0.tar.gz"
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

# 2. Fetch Allegro 5 (Official archive)
FetchContent_Declare(
  allegro5
  URL "${GH_HOST}/liballeg/allegro5/archive/refs/tags/5.2.10.0.tar.gz"
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

set(SHARED OFF CACHE BOOL "" FORCE)
set(WANT_TESTS OFF CACHE BOOL "" FORCE)
set(WANT_EXAMPLES OFF CACHE BOOL "" FORCE)
set(WANT_DEMO OFF CACHE BOOL "" FORCE)
set(WANT_DOCS OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(entt allegro5)

# 3. Fetch KTX-Software (Official archive)
FetchContent_Declare(
  KTX-Software
  URL "https://github.com/KhronosGroup/KTX-Software/archive/refs/heads/main.tar.gz"
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

set(KTX_FEATURE_TOOLS        OFF CACHE BOOL "" FORCE)
set(KTX_FEATURE_TESTS        OFF CACHE BOOL "" FORCE)
set(KTX_FEATURE_LOADTEST_APPS "" CACHE STRING "" FORCE)
set(KTX_FEATURE_DOC          OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(KTX-Software)

if(APPLE)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "" FORCE)

  if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "15.0" CACHE STRING "" FORCE)
    set(IPHONE ON CACHE BOOL "" FORCE)
  elseif(CMAKE_SYSTEM_NAME STREQUAL "tvOS")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "15.0" CACHE STRING "" FORCE)
    set(IPHONE ON CACHE BOOL "" FORCE)
  else()
    set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "" FORCE)
  endif()
elseif(WIN32)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>" CACHE STRING "" FORCE)
endif()


if(EMSCRIPTEN)
  set(WANT_ALLOW_SSE OFF CACHE BOOL "" FORCE)
  set(WANT_X11 OFF CACHE BOOL "" FORCE)
  set(WANT_NATIVE_DIALOG OFF CACHE BOOL "" FORCE)
  set(WANT_FLAC OFF CACHE BOOL "" FORCE)
  set(WANT_OPUS OFF CACHE BOOL "" FORCE)
  set(WANT_DUMB OFF CACHE BOOL "" FORCE)
  # Route allegro_audio through SDL2 WebAudio (disable desktop drivers)
  set(WANT_OPENAL OFF CACHE BOOL "" FORCE)
  set(WANT_PULSEAUDIO OFF CACHE BOOL "" FORCE)
  set(WANT_ALSA OFF CACHE BOOL "" FORCE)
  # Enable SDL for Emscripten - Emscripten's -sUSE_SDL=2 provides its own SDL2
  set(ALLEGRO_SDL ON CACHE BOOL "" FORCE)
  # Enable TTF for Emscripten (FreeType port now works with al_load_ttf_font)
  set(ALLEGRO_TTF ON CACHE BOOL "" FORCE)
  set(WANT_TTF ON CACHE BOOL "" FORCE)

  set(ALLEGRO_HAVE_STDINT_H 1 CACHE INTERNAL "" FORCE)
  set(ALLEGRO_HAVE_STDBOOL_H 1 CACHE INTERNAL "" FORCE)
  set(ALLEGRO_HAVE_INTTYPES_H 1 CACHE INTERNAL "" FORCE)
  set(ALLEGRO_HAVE_SYS_TYPES_H 1 CACHE INTERNAL "" FORCE)
  set(ALLEGRO_CFG_OPENGL 1 CACHE INTERNAL "" FORCE)
  set(ALLEGRO_CFG_OPENGL_ES2 1 CACHE INTERNAL "" FORCE)
  set(ALLEGRO_CFG_OPENGL_ES3 1 CACHE INTERNAL "" FORCE)
  set(ALLEGRO_CFG_SHADER_GLSL 1 CACHE INTERNAL "" FORCE)

  # Use Emscripten's official built-in SDL2 port (provides SDL_GetBasePath)
  add_compile_options("-sUSE_SDL=2")
endif()

# 3. Reusable Engine Core Static Library
file(GLOB_RECURSE ENGINE_SOURCES CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/*.hpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/video/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/video/*.hpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/examples/13_cinema/video_feeder.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/examples/13_cinema/video_feeder.hpp"
)
list(REMOVE_ITEM ENGINE_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")

add_library(engine_core STATIC ${ENGINE_SOURCES})

target_include_directories(engine_core PUBLIC
  "${CMAKE_CURRENT_SOURCE_DIR}/src"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/mesh_gen"
  "${CMAKE_CURRENT_BINARY_DIR}/src/mesh_gen"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/video"
  "${entt_SOURCE_DIR}/src"
  "${allegro5_SOURCE_DIR}/include"
  "${allegro5_BINARY_DIR}/include"
  "${allegro5_SOURCE_DIR}/addons/font"
  "${allegro5_SOURCE_DIR}/addons/ttf"
  "${allegro5_SOURCE_DIR}/addons/primitives"
  "${allegro5_SOURCE_DIR}/addons/audio"
  "${allegro5_SOURCE_DIR}/addons/acodec"
  "${allegro5_SOURCE_DIR}/addons/image"
)

target_link_libraries(engine_core PUBLIC
  allegro
  allegro_main
  allegro_font
  allegro_audio
  allegro_acodec
  allegro_image
)

if(TARGET allegro_primitives)
  target_link_libraries(engine_core PUBLIC allegro_primitives)
endif()

if(TARGET allegro_ttf)
  target_link_libraries(engine_core PUBLIC allegro_ttf)
endif()

# Enable TTF addon if FreeType is available (native builds)
find_package(PkgConfig)
if(PkgConfig_FOUND)
  pkg_check_modules(FREETYPE freetype2)
  if(FREETYPE_FOUND)
    set(ALLEGRO_TTF ON CACHE BOOL "" FORCE)
    set(WANT_TTF ON CACHE BOOL "" FORCE)
    target_include_directories(engine_core PRIVATE ${FREETYPE_INCLUDE_DIRS})
    target_link_libraries(engine_core PRIVATE ${FREETYPE_LIBRARIES})
  endif()
endif()

if(TARGET ktx)
  target_link_libraries(engine_core PUBLIC ktx)
endif()


if(MSVC)
  target_compile_options(engine_core PUBLIC /W4 /O2)
else()
  target_compile_options(engine_core PUBLIC -Wall -Wextra -O3)
endif()

# 4. Helper Function to Package App + Assets per Platform
function(add_allegro_app TARGET_NAME ENTRY_CPP)
  get_filename_component(APP_DIR "${ENTRY_CPP}" DIRECTORY)
  set(GAME_ASSETS_DIR "${APP_DIR}/assets")

  file(GLOB_RECURSE SHARED_ASSETS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/*")
  set(LOCAL_ASSETS "")
  if(EXISTS "${GAME_ASSETS_DIR}")
    file(GLOB_RECURSE LOCAL_ASSETS CONFIGURE_DEPENDS "${GAME_ASSETS_DIR}/*")
  endif()

  if(WIN32)
    add_executable(${TARGET_NAME} WIN32 ${ENTRY_CPP} ${SHARED_ASSETS} ${LOCAL_ASSETS})
  elseif(APPLE)
    add_executable(${TARGET_NAME} MACOSX_BUNDLE ${ENTRY_CPP} ${SHARED_ASSETS} ${LOCAL_ASSETS})
  else()
    add_executable(${TARGET_NAME} ${ENTRY_CPP} ${SHARED_ASSETS} ${LOCAL_ASSETS})
  endif()

  target_include_directories(${TARGET_NAME} PRIVATE "${APP_DIR}")
  target_link_libraries(${TARGET_NAME} PRIVATE engine_core)


  if(APPLE)
    # Works for macOS, iOS, and tvOS Xcode/Ninja bundles
    set_target_properties(${TARGET_NAME} PROPERTIES
      MACOSX_BUNDLE ON
      BUILD_WITH_INSTALL_RPATH ON
      MACOSX_BUNDLE_GUI_IDENTIFIER "com.allegro.dod.${TARGET_NAME}"
      MACOSX_BUNDLE_BUNDLE_NAME "${TARGET_NAME}"
    )

    foreach(ASSET ${SHARED_ASSETS})
      file(RELATIVE_PATH REL_PATH "${CMAKE_CURRENT_SOURCE_DIR}" "${ASSET}")
      get_filename_component(REL_DIR "${REL_PATH}" DIRECTORY)
      set_source_files_properties("${ASSET}" PROPERTIES MACOSX_PACKAGE_LOCATION "Resources/${REL_DIR}")
    endforeach()

    foreach(ASSET ${LOCAL_ASSETS})
      file(RELATIVE_PATH REL_PATH "${APP_DIR}" "${ASSET}")
      get_filename_component(REL_DIR "${REL_PATH}" DIRECTORY)
      set_source_files_properties("${ASSET}" PROPERTIES MACOSX_PACKAGE_LOCATION "Resources/${REL_DIR}")
    endforeach()

  elseif(EMSCRIPTEN)
    set_target_properties(${TARGET_NAME} PROPERTIES SUFFIX ".html")

    set(PRELOAD_FLAGS "--preload-file=${CMAKE_CURRENT_SOURCE_DIR}/assets@/assets")
    if(EXISTS "${GAME_ASSETS_DIR}")
      list(APPEND PRELOAD_FLAGS "--preload-file=${GAME_ASSETS_DIR}@/assets")
    endif()


    target_link_options(${TARGET_NAME} PRIVATE
      "-O2"
      "-sUSE_SDL=2"
      "-sUSE_FREETYPE=1"
      "-sUSE_VORBIS=1"
      "-sUSE_OGG=1"
      "-sUSE_LIBJPEG=1"
      "-sUSE_LIBPNG=1"
      "-sMAX_WEBGL_VERSION=2"
      "-sFULL_ES3=1"
      "-sASYNCIFY=1"
      "-sALLOW_MEMORY_GROWTH=1"
      "-sINITIAL_MEMORY=134217728"
      "--shell-file=${CMAKE_CURRENT_SOURCE_DIR}/web/shell.html"
      ${PRELOAD_FLAGS}      
    )
  else()
    # Linux & Windows: Copy shared assets first, then overlay per-game assets
    add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:${TARGET_NAME}>/assets"
    )
    if(EXISTS "${GAME_ASSETS_DIR}")
      add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
          "${GAME_ASSETS_DIR}"
          "$<TARGET_FILE_DIR:${TARGET_NAME}>/assets"
      )
    endif()
  endif()
endfunction()

# 5. Build Framework Demo + Auto-Discover all examples/*/main.cpp
add_allegro_app(framework_demo "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")

# 5.1 Auto-Discover all examples/*/main.cpp
file(GLOB EXAMPLE_MAINS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/examples/*/main.cpp")
foreach(EX_MAIN ${EXAMPLE_MAINS})
  get_filename_component(EX_DIR "${EX_MAIN}" DIRECTORY)
  get_filename_component(EX_NAME "${EX_DIR}" NAME)
  # Strip leading digits + underscore only (e.g. "03_fallen_walls" -> "fallen_walls", "11_allegro5entt" -> "allegro5entt")
  string(REGEX REPLACE "^[0-9]+_" "" EX_NAME "${EX_NAME}")
  string(TOLOWER "${EX_NAME}" EX_NAME)
  add_allegro_app("${EX_NAME}" "${EX_MAIN}")
endforeach()


# 5.2 Auto-Discover all games/*/main.cpp
file(GLOB GAME_MAINS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/games/*/main.cpp")
foreach(GAME_MAIN ${GAME_MAINS})
  get_filename_component(GAME_DIR "${GAME_MAIN}" DIRECTORY)
  get_filename_component(GAME_NAME "${GAME_DIR}" NAME)
  string(REGEX REPLACE "^[0-9]+_" "" GAME_NAME "${GAME_NAME}")
  string(TOLOWER "${GAME_NAME}" GAME_NAME)
  add_allegro_app("${GAME_NAME}" "${GAME_MAIN}")
endforeach()



# 6. On-Demand Web Launcher Generator Target (runs only when needed or requested)
set(WEB_BG "#F4F4F0" CACHE STRING "Web launcher background color")
set(WEB_FG "#111111" CACHE STRING "Web launcher foreground/ink color")

file(GLOB EXAMPLE_FILES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/examples/*/main.cpp")

add_custom_command(
  OUTPUT "${CMAKE_CURRENT_SOURCE_DIR}/dist_web/index.html"
  COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/host_tools"
  COMMAND c++ -std=c++23 -O2 -I"${CMAKE_CURRENT_SOURCE_DIR}/src"
          "${CMAKE_CURRENT_SOURCE_DIR}/tools/gen_web_index.cpp"
          -o "${CMAKE_CURRENT_BINARY_DIR}/host_tools/gen_web_index"
  COMMAND "${CMAKE_CURRENT_BINARY_DIR}/host_tools/gen_web_index"
          "${CMAKE_CURRENT_SOURCE_DIR}"
          "${CMAKE_CURRENT_SOURCE_DIR}/dist_web"
          "${WEB_BG}"
          "${WEB_FG}"
  DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/tools/gen_web_index.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/web/theme.css"
    "${CMAKE_CURRENT_SOURCE_DIR}/web/index.template.html"
    "${CMAKE_CURRENT_SOURCE_DIR}/web/partials/launch_box.html"
    ${EXAMPLE_FILES}
  COMMENT "Generating dist_web/index.html from C++23 templates"
  VERBATIM
)

add_custom_target(web_index DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/dist_web/index.html")

# Docs target (generate API docs from src/**/*.hpp)
add_custom_target(docs DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/dist_web/docs/index.html")
