cmake_minimum_required(VERSION 3.16)
project(WebBlockerApp VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Tự động xử lý các macro của Qt (MOC, UIC, RCC)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Tìm gói thư viện Qt6 Widgets
find_package(Qt6 REQUIRED COMPONENTS Widgets Core Network)

# Liệt kê các file mã nguồn
set(PROJECT_SOURCES
    main.cpp
    MainWindow.cpp
    MainWindow.h
    KeywordSyncService.cpp
    KeywordSyncService.h
    MonitorThread.cpp
    MonitorThread.h
    app_icon.rc
    resources.qrc
)

# Tạo file thực thi (WIN32 để ẩn cửa sổ Console (CMD) khi chạy app)
add_executable(WebBlockerApp WIN32 ${PROJECT_SOURCES})

# Liên kết các thư viện
target_link_libraries(WebBlockerApp PRIVATE Qt6::Widgets Qt6::Core Qt6::Network)

# Liên kết thư viện Windows API để bắt phím và UIAutomation
if(WIN32)
    target_link_libraries(WebBlockerApp PRIVATE user32 ole32 oleaut32)
endif()
