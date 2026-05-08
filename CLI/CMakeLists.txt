
add_executable(Aloe.CLI)

target_link_libraries(Aloe.CLI PRIVATE Aloe.Vendor Aloe.Frontend Aloe.Backend)
target_include_directories(Aloe.CLI INTERFACE
    "include"
)

target_sources(Aloe.CLI PRIVATE
    src/main.c
)

set_target_properties(Aloe.CLI PROPERTIES OUTPUT_NAME "aloe")
