# 1. Create the target and list it's src files;
add_library(VerceBase STATIC
    Exception.cpp)

# 2. namespaced alias;
add_library(Verce::Base ALIAS VerceBase)

# 3. Headers location /VerceEngine/src/base/;
target_include_directories(VerceBase PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# 4. What it depends on (public, private);
target_link_libraries(VerceBase
    PRIVATE
    $<$<CXX_COMPILER_ID:GNU>:stdc++exp>) # for stacktrace in exception class;