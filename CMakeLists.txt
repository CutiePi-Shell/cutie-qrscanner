cmake_minimum_required(VERSION 3.16)
project(cutie-qrscanner VERSION 1.0 LANGUAGES CXX)

set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_AUTOMOC ON)

include(GNUInstallDirs)

find_package(Qt6 REQUIRED COMPONENTS Core Quick Qml Multimedia)
find_package(PkgConfig QUIET)

# Prefer zxing-cpp (Debian package: libzxing-dev) for QR decoding.
if(PkgConfig_FOUND)
    pkg_check_modules(ZXING IMPORTED_TARGET zxing)
endif()
if(NOT ZXING_FOUND)
    find_package(ZXing QUIET)
endif()

qt_standard_project_setup()

set(cutie-qrscanner_SOURCES
    src/main.cpp
    src/qrscanner.h
    src/qrscanner.cpp
)

qt_add_resources(APP_RESOURCES
    ${CMAKE_SOURCE_DIR}/src/qml/qml.qrc
)

qt_add_executable(cutie-qrscanner ${cutie-qrscanner_SOURCES} ${APP_RESOURCES})

target_include_directories(cutie-qrscanner PUBLIC src)

target_link_libraries(cutie-qrscanner PUBLIC
    Qt::Core
    Qt::Quick
    Qt::Qml
    Qt::Multimedia
)

if(ZXING_FOUND)
    target_compile_definitions(cutie-qrscanner PRIVATE HAVE_ZXING)
    target_link_libraries(cutie-qrscanner PRIVATE PkgConfig::ZXING)
elseif(TARGET ZXing::ZXing)
    target_compile_definitions(cutie-qrscanner PRIVATE HAVE_ZXING)
    target_link_libraries(cutie-qrscanner PRIVATE ZXing::ZXing)
else()
    message(WARNING "zxing-cpp (libzxing-dev) not found; QR decoding will be disabled.")
endif()

install(TARGETS cutie-qrscanner RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
install(FILES cutie-qrscanner.desktop DESTINATION "${CMAKE_INSTALL_DATADIR}/applications")
install(FILES cutie-qrscanner.svg DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps")
