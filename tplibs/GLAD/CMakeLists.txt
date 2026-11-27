add_library(glad STATIC src/gl.c)
target_include_directories(glad PUBLIC include)
set_target_properties(glad PROPERTIES FOLDER "tplibs")