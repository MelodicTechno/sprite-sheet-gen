cmake_minimum_required(VERSION 3.25)

project(sprite-sheet-gen VERSION 0.1.0 LANGUAGES CXX)

# Qt 6 是项目依赖：默认开启。现有 Clang preset 显式关掉它（Qt 的 mingw_64 二进制与 Clang 的 MSVC ABI 不兼容）。
option(SPRITE_SHEET_GEN_WITH_QT "Build the Qt 6 Widgets GUI target" ON)

# Qt 安装根目录的解析顺序：-DQT_ROOT=<path> > 环境变量 QT_ROOT > 默认本地安装。
# QT_ROOT 是包含 lib/cmake/Qt6 的目录（例如 E:/qt/6.10.2/mingw_64）。
if(WIN32)
    set(_sprite_sheet_gen_qt_root_default "E:/qt/6.10.2/mingw_64")
else()
    set(_sprite_sheet_gen_qt_root_default "")
endif()
set(QT_ROOT "$ENV{QT_ROOT}" CACHE PATH "Qt 6 installation root (the directory containing lib/cmake/Qt6)")
if(NOT QT_ROOT)
    set(QT_ROOT "${_sprite_sheet_gen_qt_root_default}" CACHE PATH "Qt 6 installation root (the directory containing lib/cmake/Qt6)" FORCE)
endif()
message(STATUS "QT_ROOT: ${QT_ROOT}")

if(SPRITE_SHEET_GEN_WITH_QT)
    if(NOT EXISTS "${QT_ROOT}/lib/cmake/Qt6/Qt6Config.cmake")
        message(FATAL_ERROR
            "Qt 6 not found: '${QT_ROOT}/lib/cmake/Qt6/Qt6Config.cmake' does not exist.\n"
            "Point the build at a Qt 6 installation root (the directory containing lib/cmake/Qt6) by either:\n"
            "  - passing -DQT_ROOT=<path> to cmake, or\n"
            "  - setting the QT_ROOT environment variable.\n"
            "Default on Windows: E:/qt/6.10.2/mingw_64")
    endif()
    list(PREPEND CMAKE_PREFIX_PATH "${QT_ROOT}")
    find_package(Qt6 6.10 REQUIRED COMPONENTS Core Gui Widgets)
    message(STATUS "Qt6 ${Qt6_VERSION} found (Core, Gui, Widgets)")
endif()

# 目标名与项目名一致。所有编译设置都通过 target_* 命令表达：
# 不使用全局的 include/link 目录命令，也不追写全局编译选项变量。
if(SPRITE_SHEET_GEN_WITH_QT)
    # Qt 目标：qt_add_executable 会接手入口点（Qt6::EntryPoint）等 Qt 相关细节。
    qt_add_executable(sprite-sheet-gen
        src/main.cpp
        src/main_window.hpp
        src/main_window.cpp
        src/sheet_preview_widget.hpp
        src/sheet_preview_widget.cpp
        src/native_folder_dialog.hpp
        src/native_folder_dialog.cpp
        src/spritesheet/compose.hpp
        src/spritesheet/compose.cpp
    )
    set_target_properties(sprite-sheet-gen PROPERTIES
        WIN32_EXECUTABLE TRUE
        AUTOMOC ON
    )
else()
    add_executable(sprite-sheet-gen
        src/main.cpp
    )
endif()

# 公开头文件登记为 FILE_SET HEADERS：随目标安装，下游可直接 #include。
target_sources(sprite-sheet-gen
    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS include
        FILES
            include/sprite-sheet-gen/version.hpp
)

# include 路径用生成器表达式区分构建期与安装后，避免把构建机器的绝对路径写进安装产物。
target_include_directories(sprite-sheet-gen
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_compile_features(sprite-sheet-gen PRIVATE cxx_std_20)
set_target_properties(sprite-sheet-gen PROPERTIES
    CXX_EXTENSIONS OFF
    CXX_STANDARD_REQUIRED ON
)

if(SPRITE_SHEET_GEN_WITH_QT)
    target_link_libraries(sprite-sheet-gen PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
    )
    target_compile_definitions(sprite-sheet-gen PRIVATE SPRITE_SHEET_GEN_WITH_QT=1)

    if(WIN32)
        # native_folder_dialog.cpp 用到 IFileOpenDialog / SHCreateItemFromParsingName。
        target_link_libraries(sprite-sheet-gen PRIVATE ole32 shell32 uuid)
    endif()

    # 把 Qt 运行时（DLL + platforms 插件）与 MinGW 运行时拷到 exe 旁，
    # 这样可直接运行 build/<qt-preset>/sprite-sheet-gen.exe，无需先在 PATH 里加 Qt 的 bin。
    if(WIN32)
        find_program(SPRITE_SHEET_GEN_WINDEPLOYQT windeployqt HINTS "${QT_ROOT}/bin" NO_DEFAULT_PATH)
        if(SPRITE_SHEET_GEN_WINDEPLOYQT)
            # 不传 --debug/--release：让 windeployqt 自己探测 exe（官方 MinGW Qt 只有 release 插件，
            # 显式传 --debug 会因找不到 debug 平台插件而失败）。
            add_custom_command(TARGET sprite-sheet-gen POST_BUILD
                COMMAND "${SPRITE_SHEET_GEN_WINDEPLOYQT}"
                    --no-translations
                    --compiler-runtime
                    "$<TARGET_FILE:sprite-sheet-gen>"
                COMMENT "Deploy Qt runtime next to sprite-sheet-gen.exe"
                VERBATIM
            )
        else()
            message(WARNING "windeployqt not found under ${QT_ROOT}/bin; the executable will need Qt's bin directory on PATH")
        endif()

        # 打包：把 exe 与已部署的运行时装进 dist/sprite-sheet-gen/，再压成 win64 zip。
        if(SPRITE_SHEET_GEN_WINDEPLOYQT)
            set(SPRITE_SHEET_GEN_DIST_DIR "${CMAKE_BINARY_DIR}/dist")
            set(SPRITE_SHEET_GEN_STAGE_DIR "${SPRITE_SHEET_GEN_DIST_DIR}/sprite-sheet-gen")
            set(SPRITE_SHEET_GEN_ZIP "${SPRITE_SHEET_GEN_DIST_DIR}/sprite-sheet-gen-${PROJECT_VERSION}-win64.zip")
            add_custom_target(package
                COMMAND "${CMAKE_COMMAND}" -E rm -rf "${SPRITE_SHEET_GEN_STAGE_DIR}"
                COMMAND "${CMAKE_COMMAND}" -E make_directory "${SPRITE_SHEET_GEN_STAGE_DIR}"
                COMMAND "${CMAKE_COMMAND}" -E copy "$<TARGET_FILE:sprite-sheet-gen>" "${SPRITE_SHEET_GEN_STAGE_DIR}/"
                COMMAND "${SPRITE_SHEET_GEN_WINDEPLOYQT}"
                    --no-translations
                    --compiler-runtime
                    "${SPRITE_SHEET_GEN_STAGE_DIR}/$<TARGET_FILE_NAME:sprite-sheet-gen>"
                COMMAND "${CMAKE_COMMAND}" -E make_directory "${SPRITE_SHEET_GEN_DIST_DIR}"
                COMMAND "${CMAKE_COMMAND}" -E rm -f "${SPRITE_SHEET_GEN_ZIP}"
                COMMAND "${CMAKE_COMMAND}" -E chdir "${SPRITE_SHEET_GEN_DIST_DIR}"
                    "${CMAKE_COMMAND}" -E tar cf "${SPRITE_SHEET_GEN_ZIP}" --format=zip -- sprite-sheet-gen
                DEPENDS sprite-sheet-gen
                COMMENT "Package release zip: ${SPRITE_SHEET_GEN_ZIP}"
                VERBATIM
            )
        endif()
    endif()
else()
    target_compile_definitions(sprite-sheet-gen PRIVATE SPRITE_SHEET_GEN_WITH_QT=0)
endif()



# 让 clangd / 编辑器在项目根目录就能找到编译数据库。
# 构建时复制一份到根目录：不依赖符号链接权限，也不在 configure 阶段提前链接（那时文件还不存在）。
if(CMAKE_EXPORT_COMPILE_COMMANDS)
    add_custom_command(TARGET sprite-sheet-gen POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_BINARY_DIR}/compile_commands.json"
            "${CMAKE_CURRENT_SOURCE_DIR}/compile_commands.json"
        COMMENT "Sync compile_commands.json to project root"
        VERBATIM
    )
endif()

install(TARGETS sprite-sheet-gen
    RUNTIME DESTINATION bin
    FILE_SET HEADERS DESTINATION include
)
