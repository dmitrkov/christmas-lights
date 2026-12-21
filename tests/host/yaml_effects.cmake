# Checks that garland-effects.yaml and garland-palettes.yaml in the repo are the exact output of dump_effects
# (effect names and numbers from names.cpp, palette names from palettes.cpp).
execute_process(COMMAND ${DUMP} ${OUT_DIR}/garland-effects.yaml ${OUT_DIR}/garland-palettes.yaml RESULT_VARIABLE rc)
if(NOT rc EQUAL 0)
  message(FATAL_ERROR "1 failed: dump_effects exited with code ${rc}")
endif()
foreach(name IN ITEMS garland-effects.yaml garland-palettes.yaml)
  if(NOT EXISTS ${REPO_ROOT}/${name})
    message(FATAL_ERROR "1 failed: ${name} is missing")
  endif()
  execute_process(COMMAND ${CMAKE_COMMAND} -E compare_files --ignore-eol ${OUT_DIR}/${name} ${REPO_ROOT}/${name}
                  RESULT_VARIABLE cmp_rc)
  if(NOT cmp_rc EQUAL 0)
    message(FATAL_ERROR "1 failed: ${name} is out of date, regenerate it with dump_effects")
  endif()
endforeach()
message(STATUS "1 passed: garland-effects.yaml, garland-palettes.yaml")
