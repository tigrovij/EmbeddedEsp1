idf_build_get_property(EXERCISE EXERCISE)

if("${EXERCISE}" STREQUAL "")
    idf_component_register(SRCS "main.c" INCLUDE_DIRS "")
else()
    include("${CMAKE_CURRENT_LIST_DIR}/../Exercises/CMakeLists.txt")
endif()
