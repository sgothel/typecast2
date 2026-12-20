cmake_minimum_required (VERSION 3.21.0 FATAL_ERROR)

set(JAULIB_DIR "../jaulib")
set(CATCH2_DIR "${JAULIB_DIR}/include/catch2")

set(CMAKE_CXX_STANDARD 23 CACHE STRING "" FORCE)
# set(CMAKE_CXX_STANDARD 20 CACHE STRING "" FORCE)
set(USE_LIBCURL OFF CACHE BOOL "" FORCE)
set(BUILDJAVA OFF CACHE BOOL "" FORCE)
set(BUILD_TESTING ON CACHE BOOL "" FORCE)
# set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(DONT_USE_RTTI ON CACHE BOOL "" FORCE)
if (EMSCRIPTEN)
  set(USE_LIBUNWIND OFF CACHE BOOL "" FORCE)
endif()

# Enforce debug mode and disabled testing (low power machines, ..)
#
#set(CMAKE_BUILD_TYPE "Debug" CACHE STRING "" FORCE)
#set(CMAKE_C_COMPILER "gcc" CACHE STRING "" FORCE)
#set(CMAKE_CXX_COMPILER "g++" CACHE STRING "" FORCE)

file(REAL_PATH ${JAULIB_DIR} TEMPDIR0 BASE_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} EXPAND_TILDE)
if(IS_DIRECTORY ${TEMPDIR0})
    unset(JAULIB_DIR)
    set(JAULIB_DIR ${TEMPDIR0} CACHE PATH "jaulib dir" FORCE)
    message(STATUS "Using JAULIB_DIR @ ${JAULIB_DIR}")
else()
    message(FATAL_ERROR "JAULIB_DIR @ ${JAULIB_DIR} not existing")
endif()
unset(TEMPDIR0)

file(REAL_PATH ${CATCH2_DIR} TEMPDIR0 BASE_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} EXPAND_TILDE)
if(IS_DIRECTORY ${TEMPDIR0})
    unset(CATCH2_DIR)
    set(CATCH2_DIR ${TEMPDIR0} CACHE PATH "jaulib dir" FORCE)
    message(STATUS "Using CATCH2_DIR @ ${CATCH2_DIR}")
else()
    message(FATAL_ERROR "CATCH2_DIR @ ${CATCH2_DIR} not existing")
endif()
unset(TEMPDIR0)

include(${JAULIB_DIR}/JaulibSetup.cmake)
JaulibPreset()

project (typecast2 LANGUAGES C CXX)

set (THREADS_PREFER_PTHREAD_FLAG ON)
find_package (Threads REQUIRED)

if(NOT DEFINED DONT_USE_RTTI)
    set(DONT_USE_RTTI OFF)
    message(STATUS "${PROJECT_NAME} DONT_USE_RTTI ${DONT_USE_RTTI} (typecast2 default)")
else()
    message(STATUS "${PROJECT_NAME} DONT_USE_RTTI ${DONT_USE_RTTI} (user)")
endif()

if(EMSCRIPTEN)
    message(STATUS "Typecast2: EMSCRIPTEN (wasm)")
    # See https://emscripten.org/docs/tools_reference/settings_reference.html
    #
    set(typecast2_EMS_FLAGS "-Wno-unused-command-line-argument")
    # set(typecast2_EMS_FLAGS ${${PROJECT_NAME}_EMS_FLAGS} "SHELL:-s STANDALONE_WASM")
    set(typecast2_EMS_FLAGS ${${PROJECT_NAME}_EMS_FLAGS} "SHELL:-s WASM=1" "SHELL:-s LZ4=1" "SHELL:-s EXPORTED_RUNTIME_METHODS=cwrap")
    set(typecast2_EMS_FLAGS ${${PROJECT_NAME}_EMS_FLAGS} "SHELL:-s ALLOW_MEMORY_GROWTH=1")
    # GROWABLE_ARRAYBUFFERS=[1|2] not working: Uncaught TypeError: WebGL2RenderingContext.bufferData: Argument 2 can't be a resizable ArrayBuffer or ArrayBufferView
    # set(typecast2_EMS_FLAGS ${${PROJECT_NAME}_EMS_FLAGS} "SHELL:-s ALLOW_MEMORY_GROWTH=1" "SHELL:-s GROWABLE_ARRAYBUFFERS=2")
    # set(typecast2_EMS_FLAGS ${typecast2_EMS_FLAGS} "-pthread") # fights w/ ALLOW_MEMORY_GROWTH
    # set(typecast2_EMS_FLAGS ${typecast2_EMS_FLAGS} "SHELL:-s MEMORY64=1") # wasm64 end-to-end: wasm32 object file can't be linked in wasm64 mode
    # set(typecast2_EMS_FLAGS ${typecast2_EMS_FLAGS} "SHELL:-s ASSERTIONS=1")
    set(typecast2_EMS_FLAGS ${typecast2_EMS_FLAGS} "SHELL:-s STACK_OVERFLOW_CHECK=1") # cheap cockie magic, enables CHECK_NULL_WRITES
    #
    # #set(typecast2_EMS_FLAGS ${typecast2_EMS_FLAGS} "--use-port=sdl2" "--use-port=sdl2_image" "--use-port=sdl2_ttf")
    # #set(typecast2_EMS_FLAGS ${typecast2_EMS_FLAGS} "SHELL:-s FULL_ES2=1") # would use clientSHELL:-side memory like FULL_ES3 -> bad performance
    # #set(typecast2_EMS_FLAGS ${typecast2_EMS_FLAGS} "SHELL:-s USE_SDL=2" "SHELL:-s USE_SDL_IMAGE=2" "SHELL:-s USE_SDL_TTF=2")
    # set(typecast2_EMS_FLAGS ${typecast2_EMS_FLAGS} "SHELL:-s USE_SDL=2" "SHELL:-s USE_SDL_IMAGE=2")
    # set(typecast2_EMS_FLAGS ${typecast2_EMS_FLAGS} "SHELL:-s MAX_WEBGL_VERSION=2") # WebGL 2 -> ES3

    #
    # set(EMS_EXE_LD_FLAGS "SHELL:-s SIDE_MODULE=1")
    set(typecast2_EMS_EXE_LD_FLAGS ${typecast2_EMS_FLAGS})
    set(typecast2_EMS_STATIC_LD_FLAGS )
    message(STATUS "Typecast2: typecast2_EMS_FLAGS = ${typecast2_EMS_FLAGS}")
    message(STATUS "Typecast2: typecast2_EMS_EXE_LD_FLAGS = ${typecast2_EMS_EXE_LD_FLAGS}")
    message(STATUS "Typecast2: typecast2_EMS_STATIC_LD_FLAGS = ${typecast2_EMS_STATIC_LD_FLAGS}")
else()
    message(STATUS "Typecast2: No EMSCRIPTEN (wasm)")
endif()

JaulibSetup()

# Fixup clangd w/ absolute path
set (typecast2_clangd_source_args "-I, ${JAULIB_DIR}/include, -I, ${JAULIB_DIR}/src")
set (typecast2_clangd_source_args "${typecast2_clangd_source_args}, -I, ${CATCH2_DIR}/, -I ${JAULIB_DIR}/include/catch2_jau, -I, ${JAULIB_DIR}/test")
set (typecast2_clangd_source_args "${typecast2_clangd_source_args}, -I, ${CMAKE_CURRENT_SOURCE_DIR}/include, -I, ${CMAKE_CURRENT_SOURCE_DIR}/src, -I, ${CMAKE_CURRENT_SOURCE_DIR}/test")
configure_file (${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules/clangd.in
                ${CMAKE_CURRENT_BINARY_DIR}/.clangd)
file(COPY_FILE ${CMAKE_CURRENT_BINARY_DIR}/.clangd ${CMAKE_CURRENT_SOURCE_DIR}/.clangd)

# this is the library version, derived from git tag and revision
set (typecast2_VERSION_MAJOR      ${VERSION_MAJOR})
set (typecast2_VERSION_MINOR      ${VERSION_MINOR})
set (typecast2_VERSION_PATCH      ${VERSION_PATCH})
set (typecast2_VERSION_COMMITS    ${VERSION_COMMITS})
set (typecast2_VERSION_SHA1       ${VERSION_SHA1})
set (typecast2_VERSION_SHA1_SHORT ${VERSION_SHA1_SHORT})
set (typecast2_GIT_DIRTY          ${GIT_WORKDIR_DIRTY})
set (typecast2_VERSION_LONG       ${VERSION_LONG})
set (typecast2_VERSION_SHORT      ${VERSION_SHORT})
set (typecast2_VERSION_API        ${VERSION_API})

configure_file (${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules/Version.cpp.in
                ${CMAKE_CURRENT_BINARY_DIR}/src/Version.cpp)

set (typecast2_DOCS_DIR documentation)

if (EMSCRIPTEN)
    message(STATUS "${PROJECT_NAME} EMSCRIPTEN build")
else()
    message(STATUS "${PROJECT_NAME} Native build")
endif()

find_path (SYSTEM_USR_DIR "stdlib.h")
include_directories (${SYSTEM_USR_DIR})

message(STATUS "${PROJECT_NAME} SYSTEM_USR_DIR ${SYSTEM_USR_DIR}")
message(STATUS "${PROJECT_NAME} SYS_INCLUDE_DIRS ${SYS_INCLUDE_DIRS}")
message(STATUS "${PROJECT_NAME} CMAKE_CXX_STANDARD_LIBRARIES = ${CMAKE_CXX_STANDARD_LIBRARIES}")

# add a target to generate API documentation with Doxygen
find_package (Doxygen)
if (DOXYGEN_FOUND)
  configure_file (${CMAKE_CURRENT_SOURCE_DIR}/doc/Doxyfile.cpp.in ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile.cpp.out @ONLY)
  file (COPY ${JAULIB_DIR}/doc/doxygen-awesome.css DESTINATION ${CMAKE_CURRENT_BINARY_DIR})
  add_custom_command (OUTPUT ${typecast2_DOCS_DIR}/cpp
    COMMAND ${CMAKE_COMMAND} -E make_directory ${typecast2_DOCS_DIR}
    COMMAND ${DOXYGEN_EXECUTABLE} ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile.cpp.out
    # DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/include/ ${CMAKE_CURRENT_SOURCE_DIR}/test/ ${CMAKE_CURRENT_SOURCE_DIR}/examples/
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/include/ ${CMAKE_CURRENT_SOURCE_DIR}/test/
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    COMMENT "Generating API documentation with Doxygen" VERBATIM
  )
  add_custom_target(doc DEPENDS ${typecast2_DOCS_DIR}/cpp)
endif (DOXYGEN_FOUND)

if (BUILD_TESTING)
  enable_testing ()
  add_subdirectory (test)
endif(BUILD_TESTING)

add_subdirectory (src)
# add_subdirectory (examples)


