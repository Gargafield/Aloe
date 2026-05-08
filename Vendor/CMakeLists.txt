
add_library(Aloe.Vendor)
    
target_include_directories(Aloe.Vendor PUBLIC
    "include"
)

target_sources(Aloe.Vendor PRIVATE
    src/main.c

    include/Aloe/stb_ds.h
    include/Aloe/strndup.h
)
