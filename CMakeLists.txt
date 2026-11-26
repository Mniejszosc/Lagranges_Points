cmake_minimum_required(VERSION 3.16)
project(TwojProjekt LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# QOpenGLWidget jest w Qt6::OpenGLWidgets, a QOpenGLFunctions_3_3_Core w Qt6::OpenGL
find_package(Qt6 REQUIRED COMPONENTS Widgets OpenGL OpenGLWidgets)

# GLM - matematyka 3D (tylko naglowki), pobierana z GitHuba
include(FetchContent)
FetchContent_Declare(glm GIT_REPOSITORY https://github.com/g-truc/glm.git GIT_TAG 1.0.1)
FetchContent_MakeAvailable(glm)

add_executable(TwojProjekt
    main.cpp
    main.h
    mainframe.cpp
    StartFrame.h
    StartFrame.cpp
    SecondFrame.h
    SecondFrame.cpp
    Style.h
    Translations.h
    Translations.cpp
    SettingsFile.h
    SettingsFile.cpp
    GLWidget.h
    GLWidget.cpp
    Lagrange_system.h
    Lagrange_system.cpp
    Camera.h
    Mesh.h
    Shader.h
    SpaceModel.h
    SpaceModel.cpp
    RocheMessage.h
    SpaceBackground.h
    SpaceBackground.cpp
)

# macOS oznacza OpenGL jako przestarzaly - to tylko ciche ostrzezenia
target_compile_definitions(TwojProjekt PRIVATE GL_SILENCE_DEPRECATION)

target_include_directories(TwojProjekt PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(TwojProjekt PRIVATE
    Qt6::Widgets
    Qt6::OpenGL
    Qt6::OpenGLWidgets
    glm::glm
)