# The console's extra modules: none on a DS. A build that includes dsi/ points this at twl_modules.cpp.
if(NOT NTR_CONSOLE_MODULES)
  set(NTR_CONSOLE_MODULES src/ds_modules.cpp)
endif()

add_library(ntr_recomp STATIC
  ${NTR_CONSOLE_MODULES}
  src/analysis.cpp
  src/decode.cpp
  src/emit.cpp
  src/program.cpp
)
target_include_directories(ntr_recomp PUBLIC include)
target_link_libraries(ntr_recomp PUBLIC ntr_common)

add_executable(ntr-recomp src/main.cpp)
target_link_libraries(ntr-recomp PRIVATE ntr_recomp)
