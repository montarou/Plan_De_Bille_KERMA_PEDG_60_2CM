cmake_minimum_required(VERSION 3.16...3.21)
project(Billes)

find_package(Geant4 REQUIRED ui_all vis_all)
include(${Geant4_USE_FILE})

file(GLOB sources ${PROJECT_SOURCE_DIR}/src/*.cc)
file(GLOB headers ${PROJECT_SOURCE_DIR}/include/*.hh)

include_directories(${PROJECT_SOURCE_DIR}/include)

add_executable(billes billes.cc ${sources} ${headers})
target_link_libraries(billes ${Geant4_LIBRARIES})

# Copy macros
file(GLOB MACRO_FILES "*.mac")
foreach(_file ${MACRO_FILES})
    configure_file(${_file} ${PROJECT_BINARY_DIR} COPYONLY)
endforeach()
