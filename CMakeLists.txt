cmake_minimum_required(VERSION 3.10)
project(dashboard-cpp CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 偵測架構以決定是否使用 OpenGL ES 3.0 (Raspberry Pi / ARM)
if(CMAKE_SYSTEM_PROCESSOR MATCHES "arm" OR CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64")
    message(STATUS "Detected ARM architecture, enabling OpenGL ES 3.0")
    add_definitions(-DIMGUI_IMPL_OPENGL_ES3)
endif()

# 尋找必要庫
find_package(OpenGL REQUIRED)
find_package(Threads REQUIRED)

# 尋找 GLFW (通常可以在系統路徑找到)
find_package(glfw3 QUIET)
if(NOT glfw3_FOUND)
    # 如果 find_package 找不到，嘗試使用 pkg-config
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(GLFW REQUIRED glfw3)
endif()

# ImGui 目錄設定
set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/includes/imgui)

# 原始碼清單
set(SOURCES
    main.cpp
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_demo.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)

# 執行檔設定
add_executable(${PROJECT_NAME} ${SOURCES})

# Include 路徑
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/includes
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
)

# 連結庫
if(glfw3_FOUND)
    target_link_libraries(${PROJECT_NAME} PRIVATE glfw OpenGL::GL Threads::Threads)
else()
    target_link_libraries(${PROJECT_NAME} PRIVATE ${GLFW_LIBRARIES} OpenGL::GL Threads::Threads)
    target_include_directories(${PROJECT_NAME} PRIVATE ${GLFW_INCLUDE_DIRS})
endif()

# 優化編譯參數 (與 Makefile 保持一致)
target_compile_options(${PROJECT_NAME} PRIVATE -g -Wall -Wformat -O3)
