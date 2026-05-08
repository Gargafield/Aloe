
add_library(Aloe.Frontend)

target_link_libraries(Aloe.Frontend PRIVATE Aloe.Vendor)

target_include_directories(Aloe.Frontend PUBLIC
    "include"
)

target_sources(Aloe.Frontend PRIVATE
    src/lexer.c
    src/parser.c

    include/Aloe/Lexer.h
    include/Aloe/Parser.h
)

