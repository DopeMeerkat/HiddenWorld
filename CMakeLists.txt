cmake_minimum_required(VERSION 3.16)

# Sets project name
project(projects_ray LANGUAGES CXX)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# Sets C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Specifies required Qt components
find_package(Qt6 REQUIRED COMPONENTS Concurrent)
find_package(Qt6 REQUIRED COMPONENTS Core)
find_package(Qt6 REQUIRED COMPONENTS Gui)
find_package(Qt6 REQUIRED COMPONENTS Xml)

# Allows you to include files from within those directories, without prefixing their filepaths
include_directories(src)

add_definitions(-DGLM_FORCE_SWIZZLE)

# Specifies .cpp and .h files to be passed to the compiler
add_executable(${PROJECT_NAME}
  src/main.cpp
  
  src/camera/camera.cpp
  src/raytracer/raytracer.cpp
  src/raytracer/raytracescene.cpp
  src/raytracer/environmentmap.cpp
  src/utils/scenefilereader.cpp
  src/utils/sceneparser.cpp

  src/camera/camera.h
  src/raytracer/raytracer.h
  src/raytracer/raytracescene.h
  src/raytracer/environmentmap.h
  src/utils/rgba.h
  src/utils/mippalette.h
  src/utils/scenedata.h
  src/utils/scenefilereader.h
  src/utils/sceneparser.h

  src/utils/imagereader.h src/utils/imagereader.cpp
  src/utils/ini_utils.h src/utils/ini_utils.cpp
  src/raytracer/ray.h
  src/raytracer/primitive.h
  src/raytracer/sphere.h
  src/raytracer/sphere.cpp
  src/raytracer/primitive.cpp
  src/raytracer/cube.h
  src/raytracer/cube.cpp
  src/raytracer/quadratic.h
  src/raytracer/cylinder.h
  src/raytracer/cylinder.cpp
  src/raytracer/cone.h
  src/raytracer/cone.cpp
  src/raytracer/aabb.h
  src/raytracer/bvh.h
  src/raytracer/bvh.cpp
  src/utils/imagefilter.cpp
  src/utils/imagefilter.h
  src/raytracer/terrain.h
  src/raytracer/terrain.cpp
  src/raytracer/fog.h
  src/raytracer/fog.cpp
  src/terrain/terraingenerator.h
  src/terrain/terraingenerator.cpp


 )

enable_testing()
add_executable(environmentmap_tests
  tests/environmentmap_tests.cpp
  src/raytracer/environmentmap.cpp
  src/raytracer/environmentmap.h
)
target_include_directories(environmentmap_tests PRIVATE src .)
add_test(NAME environmentmap_tests COMMAND environmentmap_tests)
set_tests_properties(environmentmap_tests PROPERTIES WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})

# GLM: this creates its library and allows you to `#include "glm/..."`
add_subdirectory(glm)

target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt::Concurrent
    Qt::Core
    Qt::Gui
    Qt::Xml
)

# Set this flag to silence warnings on Windows
if (MSVC OR MSYS OR MINGW)
  set(CMAKE_CXX_FLAGS "-Wno-volatile")
endif()

# Set this flag to silence warnings on MacOS
if (APPLE)
  set(CMAKE_CXX_FLAGS "-Wno-deprecated-volatile")
endif()
