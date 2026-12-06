cmake_minimum_required(VERSION 3.16)

set(PROJECT_NAME CryptoPocketKnife)
project(${PROJECT_NAME} DESCRIPTION "Crypto Pocket Knife" VERSION 0.1.0 LANGUAGES CXX C)
set(PROJECT_APP_COMPANY "SparkyByte")
set(PROJECT_APP_WEBSITE "www.sparkybyte.com")
set(PROJECT_APP_ID ${PROJECT_NAME})
set(PROJECT_APP_BACKEND_API_URL "https://sparkybyte.com/api/v1")
set(PROJECT_APP_PRODUCT_URL ${PROJECT_APP_WEBSITE}/${PROJECT_NAME})

# Put all the artifacts on a single place so they can be easily copied when application is deployed
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/output_lib")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/output_bin")
SET(CMAKE_EXTRA_OUTPUT_DIRECTORY   "${CMAKE_BINARY_DIR}/output_extra" CACHE INTERNAL "CMAKE_EXTRA_OUTPUT_DIRECTORY")
set(CMAKE_OUTPUT_TESTS_REPORTS     "${CMAKE_BINARY_DIR}/output_tests_reports")
set(CMAKE_OUTPUT_TESTS_BIN         "${CMAKE_BINARY_DIR}/output_tests_bin")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Assume error console to print out data always
set(QT_ASSUME_STDERR_HAS_CONSOLE 1)
# To be able to build also statically linked libs inside the packages
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Base libs directory
SET(BASE_LIBS_DIR ${PROJECT_SOURCE_DIR}/libs/QBaseLibs)
# Libraries to be included from base library
SET(BASE_LIB_DEPENDENCIES
        QDataStructures
        fmt
        QLogger
        QUtils
        Utils
        QTls
        QHttp
        QSecurity
        QLicenseWidget
        QGlobals
        QAppStartup
        QWidgets
        QWidgetAppElements
        QWidgetHelp
        QWidgetsThemes
        QBackendServer
        QAppPreferences
        QWorkspaceWidget
        QAsn1
        QX509
        QWidgetModels
        QGeoIP
        BigNum
        QMathEvaluatorWidget
)

# Add base dependencies
include(${BASE_LIBS_DIR}/cmake/CMakeUtils.cmake)
qbase_add_libraries(${BASE_LIBS_DIR} ${BASE_LIB_DEPENDENCIES})


# Default build release
if(NOT CMAKE_BUILD_TYPE)
    message(STATUS "Building ${PROJECT_NAME} by default in Release mode unless a different mode is specified")
    set(CMAKE_BUILD_TYPE Release)
endif()

# Enable Qt MOC
set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# Find Qt dependency
find_package(Qt6 COMPONENTS Widgets Network Core Gui Xml Concurrent REQUIRED)

# Include thirdparty libs
include(thirdparty/thirdparty_dependencies.cmake)

# Create config file based on CMake definitions
string(TIMESTAMP PROJECT_BUILD_TIME "%Y-%m-%d %H:%M:%S UTC" UTC)
configure_file("res/img/icon.ico" "${CMAKE_EXTRA_OUTPUT_DIRECTORY}/icon.ico" COPYONLY)

# Generate the Config.h file with app info populated
qbase_generate_config_file()

# Add the include directories
include_directories(${PROJECT_SOURCE_DIR}/src/gendata)
include_directories(${PROJECT_SOURCE_DIR}/src)
# include all ui dirs recursively
file(GLOB_RECURSE TMP_UI_HEADERS "ui/*.h")
foreach (_headerFile ${TMP_UI_HEADERS})
    get_filename_component(_dir ${_headerFile} PATH)
    list (APPEND UI_HEADERS ${_dir})
endforeach()
list(REMOVE_DUPLICATES UI_HEADERS)
include_directories(${UI_HEADERS})

# All source code files (including generated resources)
file(GLOB_RECURSE ALL_SOURCES "src/*.c" "src/*.cpp" "ui/*.cpp" "ui/*.ui" "res/main.qrc" ${THIRD_PARTY_SRC} )
# main() apart: the code of the application is built once, for the executable and for its tests
set(APP_MAIN_SOURCE ${PROJECT_SOURCE_DIR}/src/main.cpp)
list(REMOVE_ITEM ALL_SOURCES ${APP_MAIN_SOURCE})
set(APP_CODE_TARGET ${PROJECT_NAME}Code)
add_library(${APP_CODE_TARGET} OBJECT ${ALL_SOURCES})
# Its headers include each other from the project root ("ui/..."): so does the code linking it
target_include_directories(${APP_CODE_TARGET} PUBLIC ${PROJECT_SOURCE_DIR})

target_link_libraries(${APP_CODE_TARGET} PUBLIC
        Qt${QT_VERSION_MAJOR}::Core
        Qt${QT_VERSION_MAJOR}::Gui
        Qt${QT_VERSION_MAJOR}::Network
        Qt${QT_VERSION_MAJOR}::Widgets
        Qt${QT_VERSION_MAJOR}::Xml
        Qt${QT_VERSION_MAJOR}::Concurrent
        ${THIRD_PARTY_LIBS})

# Link base dependencies
foreach(subdirectory ${BASE_LIB_DEPENDENCIES})
    target_link_libraries(${APP_CODE_TARGET} PUBLIC Base::${subdirectory})
endforeach()

# Include the executable setup module
include(${BASE_LIBS_DIR}/cmake/executable_config.cmake)
# Setup platform-specific executable configuration
setup_executable_config(GLOBAL_EXE_FLAGS GLOBAL_EXE_RESOURCES)

# Add executable with the needed lags
add_executable(${PROJECT_NAME} ${GLOBAL_EXE_FLAGS} ${APP_MAIN_SOURCE} ${GLOBAL_EXE_RESOURCES})
target_link_libraries(${PROJECT_NAME} PUBLIC ${APP_CODE_TARGET})

# Licenses of the third-party code shipped with the application (qbase_collect_licenses)
qbase_declare_license(${PROJECT_NAME} NAME "Qt-AES" FILE thirdparty/Qt-AES/LICENSE)
qbase_declare_license(${PROJECT_NAME} NAME "plusaes" FILE thirdparty/Qt-AES/LICENSE_1_0.txt)
qbase_declare_license(eddsa-lib NAME "libeddsa" FILE thirdparty/libeddsa/LICENSE)
qbase_declare_license(RandomTest NAME "ENT - Fourmilab Random Sequence Tester" FILE thirdparty/random_test/LICENSE.md)

# The root public key license files are checked with, hidden in the executable (res/license/README.md). Without a real
# one, Debug builds use the demo key. Whoever has its private key can make licenses for them: a Release build never
# uses it, nor does a multi-configuration generator, where one configuration builds both
set(LICENSE_ROOT_KEY "${PROJECT_SOURCE_DIR}/res/license/root_key.spki.der")
set(LICENSE_DEMO_ROOT_KEY "${PROJECT_SOURCE_DIR}/res/license/demo_only_root_key.spki.der")
get_property(IS_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(EXISTS "${LICENSE_ROOT_KEY}")
    # A copy of the demo key as the real one would be in Release builds
    if(EXISTS "${LICENSE_DEMO_ROOT_KEY}")
        file(SHA256 "${LICENSE_ROOT_KEY}" LICENSE_ROOT_KEY_HASH)
        file(SHA256 "${LICENSE_DEMO_ROOT_KEY}" LICENSE_DEMO_ROOT_KEY_HASH)
        if(LICENSE_ROOT_KEY_HASH STREQUAL LICENSE_DEMO_ROOT_KEY_HASH)
            message(FATAL_ERROR "${LICENSE_ROOT_KEY} is the demo key: make a real one (res/license/README.md)")
        endif()
    endif()
    set(LICENSE_EMBEDDED_KEY "${LICENSE_ROOT_KEY}")
elseif(CMAKE_BUILD_TYPE STREQUAL "Debug" AND NOT IS_MULTI_CONFIG AND EXISTS "${LICENSE_DEMO_ROOT_KEY}")
    set(LICENSE_EMBEDDED_KEY "${LICENSE_DEMO_ROOT_KEY}")
else()
    set(LICENSE_EMBEDDED_KEY "")
    message(WARNING "No license root key (${LICENSE_ROOT_KEY}): this build refuses every license")
endif()

if(LICENSE_EMBEDDED_KEY)
    qlicense_embed_root_keys(${PROJECT_NAME} AppLicenseRootKeys "${LICENSE_EMBEDDED_KEY}")
    target_compile_definitions(${PROJECT_NAME} PRIVATE LICENSE_ROOT_KEY_EMBEDDED)
endif()
# User guide of the application: the top of its help, above the guides of the libraries it links
qbase_declare_docs(${PROJECT_NAME} DIRECTORY docs/source)
# Copy logo to the output for LINUX OS, so that it can be used as an icon
if(UNIX AND NOT APPLE)
    configure_file("res/img/logo.png" "${CMAKE_EXTRA_OUTPUT_DIRECTORY}/${PROJECT_NAME}.png" COPYONLY)
endif()

# Tests
if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()

# Include relevant deployment modules
include(${BASE_LIBS_DIR}/DeploySupport/deploy_app.cmake)
include(${BASE_LIBS_DIR}/DeploySupport/create_deliverables.cmake)

