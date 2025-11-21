add_library(memory_resource_lib memory_resource.cpp)
target_include_directories(memory_resource_lib PUBLIC ../include)

set(SOURCES
    main.cpp
)

set(HEADERS
    custom_forward_list.hpp
)

add_executable(main ${SOURCES} ${HEADERS})
target_link_libraries(main memory_resource_lib)