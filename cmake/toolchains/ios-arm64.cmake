# iOS build (arm64 iPhone and iPad, iOS 18+), with Xcode's clang on macOS. The GLES 3 renderer runs on ANGLE's Metal
# backend (cmake/ios.cmake). Built by .github/workflows/ios.yml; locally:
#   cmake -S . -B Build/ios -G Ninja --toolchain cmake/toolchains/ios-arm64.cmake -DANGLE_ROOT=<prebuilt ANGLE>
#   cmake --build Build/ios
set(CMAKE_SYSTEM_NAME iOS)
set(CMAKE_SYSTEM_PROCESSOR arm64)
set(CMAKE_OSX_ARCHITECTURES arm64 CACHE STRING "" FORCE)
if(DEFINED ENV{IOS_DEPLOYMENT_TARGET})
    set(CMAKE_OSX_DEPLOYMENT_TARGET $ENV{IOS_DEPLOYMENT_TARGET} CACHE STRING "" FORCE)
else()
    set(CMAKE_OSX_DEPLOYMENT_TARGET 18.0 CACHE STRING "" FORCE)
endif()
set(CMAKE_OSX_SYSROOT iphoneos CACHE STRING "" FORCE)
set(CMAKE_XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED NO CACHE STRING "" FORCE)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
