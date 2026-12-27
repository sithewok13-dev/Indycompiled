# iOS: included from cmake/native.cmake. The game (Jones3D_DLL, an executable) is linked with UIKit's frameworks and
# ANGLE's libEGL, and packed after the build into Build/<dir>/InfernalMachine.app: the executable, Info.plist and
# ANGLE's two frameworks, signed ad hoc (players sign it again with their sideloading tool). No game data goes in.
#
# ANGLE (GLES on Metal) is prebuilt, as the owner's Jedi Knight port does it: ANGLE_ROOT holds include/ and
# out/ios/lib{EGL,GLESv2}.framework (.github/workflows/ios.yml builds and caches it).
set(INDY_IOS ON)
add_compile_definitions(INDY_IOS)

set(ANGLE_ROOT "$ENV{ANGLE_ROOT}" CACHE PATH "Prebuilt ANGLE: include/ and out/ios/lib{EGL,GLESv2}.framework")
set(ANGLE_FRAMEWORKS "${ANGLE_ROOT}/out/ios")
if(NOT EXISTS "${ANGLE_ROOT}/include/EGL/egl.h" OR NOT EXISTS "${ANGLE_FRAMEWORKS}/libEGL.framework/libEGL")
    message(FATAL_ERROR "ANGLE not found in ANGLE_ROOT='${ANGLE_ROOT}' (include/ and out/ios/libEGL.framework)")
endif()
message(STATUS "Using prebuilt ANGLE: ${ANGLE_ROOT}")
include_directories(AFTER SYSTEM "${ANGLE_ROOT}/include")

set(INDY_IOS_BUNDLE_ID "io.github.sithewok13.infernalmachine" CACHE STRING "Bundle identifier")
set(INDY_IOS_BUNDLE_VERSION "$ENV{IOS_BUNDLE_VERSION}")
if(NOT INDY_IOS_BUNDLE_VERSION)
    set(INDY_IOS_BUNDLE_VERSION 1)
endif()
set(INDY_IOS_BUILD_NUMBER "$ENV{SW_BUILD_NUMBER}")
set(INDY_IOS_BUILD_DATE "$ENV{SW_BUILD_DATE}")
execute_process(COMMAND git -C "${CMAKE_SOURCE_DIR}" rev-parse --short=8 HEAD
                OUTPUT_VARIABLE INDY_IOS_COMMIT OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)

# Called from Jones3D/CMakeLists.txt, where Jones3D_DLL is made: add_custom_command(TARGET) must be in its directory
function(indy_ios_package)
    set(app "${CMAKE_BINARY_DIR}/InfernalMachine.app")
    set_target_properties(Jones3D_DLL PROPERTIES OUTPUT_NAME InfernalMachine MACOSX_BUNDLE FALSE)
    target_link_libraries(Jones3D_DLL PRIVATE "${ANGLE_FRAMEWORKS}/libEGL.framework/libEGL")
    foreach(fw UIKit Foundation CoreGraphics QuartzCore Metal AudioToolbox AVFoundation CoreAudio CoreMedia CoreVideo
               CoreMotion CoreBluetooth CoreHaptics GameController UniformTypeIdentifiers)
        target_link_libraries(Jones3D_DLL PRIVATE "-framework ${fw}")
    endforeach()
    target_link_options(Jones3D_DLL PRIVATE "-Wl,-rpath,@executable_path/Frameworks")
    configure_file("${CMAKE_SOURCE_DIR}/packaging/ios/Info.plist.in" "${CMAKE_BINARY_DIR}/Info.plist" @ONLY)
    add_custom_command(TARGET Jones3D_DLL POST_BUILD
        COMMAND rm -rf "${app}"
        COMMAND mkdir -p "${app}/Frameworks"
        COMMAND cp "$<TARGET_FILE:Jones3D_DLL>" "${app}/InfernalMachine"
        COMMAND cp "${CMAKE_BINARY_DIR}/Info.plist" "${app}/Info.plist"
        COMMAND cp -R "${ANGLE_FRAMEWORKS}/libEGL.framework" "${ANGLE_FRAMEWORKS}/libGLESv2.framework" "${app}/Frameworks/"
        COMMAND chmod -R u+w "${app}/Frameworks"
        COMMAND codesign --force --sign - --timestamp=none "${app}/Frameworks/libEGL.framework"
        COMMAND codesign --force --sign - --timestamp=none "${app}/Frameworks/libGLESv2.framework"
        COMMAND codesign --force --sign - --timestamp=none "${app}"
        COMMAND ${CMAKE_COMMAND} -E echo "Built ${app}"
        VERBATIM)
endfunction()
