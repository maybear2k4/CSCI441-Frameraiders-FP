cmake_minimum_required(VERSION 3.14)
project(A4)
set(CMAKE_CXX_STANDARD 17)
set(SOURCE_FILES main.cpp A4Engine.cpp A4Engine.h ArcballCam.hpp
        Hero.cpp
        Hero.h
        Ghost.cpp
        Ghost.h
        Ghost.cpp
        EnemyFrog.h
        EnemyFrog.cpp
        Skull.h
        Skull.cpp
        Particle.h
        Particle.cpp
        Star.h
        Star.cpp
)
add_executable(${PROJECT_NAME} ${SOURCE_FILES})

# Windows with MinGW Installations
# Windows with MinGW Installations
if( ${CMAKE_SYSTEM_NAME} MATCHES "Windows" AND MINGW )
    # if working on Windows but not in the lab
    # update the include directory location
    include_directories("Z:/CSCI441/include")
    # update the lib directory location
    target_link_directories(${PROJECT_NAME} PUBLIC "Z:/CSCI441/lib")
    target_link_libraries(${PROJECT_NAME} opengl32 glfw3 glad gdi32 freetype)
# OS X Installations
elseif( APPLE AND ${CMAKE_SYSTEM_NAME} MATCHES "Darwin" )
    # update the include directory location
    include_directories("/usr/local/include")
    # update the lib directory location
    target_link_directories(${PROJECT_NAME} PUBLIC "/usr/local/lib")
    target_link_libraries(${PROJECT_NAME} freetype "-framework OpenGL" "-framework Cocoa" "-framework IOKit" "-framework CoreVideo" "-framework QuartzCore" glfw3 glad)
# Blanket *nix Installations
elseif( UNIX AND ${CMAKE_SYSTEM_NAME} MATCHES "Linux" )
    # update the include directory location
    include_directories("/usr/local/include")
    # update the lib directory location
    target_link_directories(${PROJECT_NAME} PUBLIC "/usr/local/lib")
    target_link_libraries(${PROJECT_NAME} GL glfw glad freetype)
endif()
