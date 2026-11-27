add_library(stb STATIC src/stb_image.c)
target_include_directories(stb SYSTEM PUBLIC include)
set_target_properties(stb PROPERTIES FOLDER "tplibs")