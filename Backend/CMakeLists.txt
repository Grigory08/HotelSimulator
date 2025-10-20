cmake_minimum_required(VERSION 3.15)
project(HotelBackend)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Для Windows
if(WIN32)
    set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)
    set(BUILD_SHARED_LIBS OFF)
endif()

# Пути к библиотекам
set(BOOST_INCLUDE_DIR "${CMAKE_SOURCE_DIR}/lib/boost")

# Проверяем что библиотеки существуют
if(NOT EXISTS "${BOOST_INCLUDE_DIR}")
    message(FATAL_ERROR "Boost not found at: ${BOOST_INCLUDE_DIR}")
else()
    message(STATUS "Boost found at: ${BOOST_INCLUDE_DIR}")
endif()

if(NOT EXISTS "${CMAKE_SOURCE_DIR}/lib/json.hpp")
    message(FATAL_ERROR "json.hpp not found at: ${CMAKE_SOURCE_DIR}/lib/json.hpp")
else()
    message(STATUS "json.hpp found")
endif()

# Исходные файлы
set(SOURCES
    src/main.cpp
    src/services/ApiServer.cpp
    src/models/HotelSystem.cpp
    src/models/Room.cpp
)

# Исполняемый файл
add_executable(hotel-backend ${SOURCES})

# Инклюд директории
target_include_directories(hotel-backend PRIVATE 
    include
    include/models
    include/services
    include/utils
    ${BOOST_INCLUDE_DIR}
    lib  # Добавляем путь к lib для json.hpp
)

# Линковка с системными библиотеками Windows
target_link_libraries(hotel-backend 
    ws2_32
    wsock32
)

# Флаги компиляции для Windows
if(MSVC)
    target_compile_options(hotel-backend PRIVATE /W4 /EHsc)
else()
    target_compile_options(hotel-backend PRIVATE -Wall -Wextra)
endif()

message(STATUS "Project configured successfully!")