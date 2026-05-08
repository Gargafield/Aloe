
add_library(Aloe.Backend)

target_link_libraries(Aloe.Backend PRIVATE Aloe.Vendor Aloe.Frontend)

target_include_directories(Aloe.Backend PUBLIC
    "include"
)

target_sources(Aloe.Backend PRIVATE
    src/vm.c
    src/compiler.c
    
    include/Aloe/VM.h
    include/Aloe/Compiler.h
)
