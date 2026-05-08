
add_executable(Aloe.Tests)
    
target_link_libraries(Aloe.Tests PRIVATE Aloe.Vendor Aloe.Frontend Aloe.Backend)
target_include_directories(Aloe.Tests INTERFACE
    "include"
)

target_sources(Aloe.Tests PRIVATE
    src/main.c
)

set_target_properties(Aloe.Tests PROPERTIES OUTPUT_NAME "tests")
