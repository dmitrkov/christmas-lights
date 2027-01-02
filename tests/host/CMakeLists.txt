cmake_minimum_required(VERSION 3.20)
project(christmas_lights_host_tests CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(REPO_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../..)
set(NOTAMESH_DIR ${REPO_ROOT}/components/notamesh)

enable_testing()

# Vendored FastLED 3.2.1 math.
file(GLOB FL_SOURCES CONFIGURE_DEPENDS ${NOTAMESH_DIR}/fl_*.cpp)
add_library(fl STATIC ${FL_SOURCES})
target_include_directories(fl PUBLIC ${NOTAMESH_DIR})

add_executable(fl_smoke fl_smoke.cpp)
target_link_libraries(fl_smoke PRIVATE fl)
target_compile_options(fl_smoke PRIVATE -Wall -Wextra)
add_test(NAME fl_smoke COMMAND fl_smoke)

# Reference run of notamesh 4.3. Two builds: MAX_LEDS 254 for the 8-bit branches of the original (N < 255),
# MAX_LEDS 300 for the 16-bit ones (N >= 255).
set(REF_DIR ${REPO_ROOT}/tests/reference)
foreach(variant IN ITEMS 8 16)
  add_executable(ref_runner${variant} ${REF_DIR}/ref_runner.cpp)
  target_include_directories(ref_runner${variant} PRIVATE ${REF_DIR} ${REF_DIR}/notamesh43 ${CMAKE_CURRENT_SOURCE_DIR})
  target_link_libraries(ref_runner${variant} PRIVATE fl)
  if(variant EQUAL 8)
    target_compile_definitions(ref_runner${variant} PRIVATE MAX_LEDS=254)
  else()
    target_compile_definitions(ref_runner${variant} PRIVATE MAX_LEDS=300)
  endif()
endforeach()

# notamesh port: everything except the vendored fl_* and the ESPHome files (notamesh_*).
file(GLOB NOTAMESH_SOURCES CONFIGURE_DEPENDS ${NOTAMESH_DIR}/*.cpp)
list(FILTER NOTAMESH_SOURCES EXCLUDE REGEX "/(fl_[^/]*|notamesh_[^/]*)\\.cpp$")
add_library(notamesh_core STATIC ${NOTAMESH_SOURCES})
target_include_directories(notamesh_core PUBLIC ${NOTAMESH_DIR})
target_link_libraries(notamesh_core PUBLIC fl)
target_compile_options(notamesh_core PRIVATE -Wall -Wno-parentheses)

add_executable(port_runner port_runner.cpp)
target_link_libraries(port_runner PRIVATE notamesh_core)

set(RUN_DIR ${CMAKE_CURRENT_BINARY_DIR}/runs)

# Reference comparison of each effect alone (no transition, no overlays) at typical garland lengths.
set(COMPARE_MODES)
foreach(m RANGE 0 41)
  list(APPEND COMPARE_MODES ${m})
endforeach()
# Running fire: the first number of each of the 30 distinct pairs (program 0..9 x variant 0..2).
foreach(p RANGE 0 9)
  foreach(off IN ITEMS 0 2 4)
    math(EXPR m "42 + ${p} * 8 + ${off}")
    list(APPEND COMPARE_MODES ${m})
  endforeach()
endforeach()
foreach(m IN LISTS COMPARE_MODES)
  foreach(len IN ITEMS 100 150 200)
    add_test(NAME compare_mode_${m}_${len}
      COMMAND ${CMAKE_COMMAND} -DREF=$<TARGET_FILE:ref_runner8> -DPORT=$<TARGET_FILE:port_runner>
              -DOUT=${RUN_DIR}/mode_${m}_${len}
              "-DARGS=--mode;${m};--change;0;--glitter;0;--background;0;--run-fire;1;--blackstart;0;--ms;60000;--leds;${len}"
              -P ${CMAKE_CURRENT_SOURCE_DIR}/compare.cmake)
  endforeach()
endforeach()
# The light effect list in garland-effects.yaml must match names.cpp.
add_executable(dump_effects dump_effects.cpp)
target_link_libraries(dump_effects PRIVATE notamesh_core)
add_test(NAME yaml_effects_match
  COMMAND ${CMAKE_COMMAND} -DDUMP=$<TARGET_FILE:dump_effects> -DOUT_DIR=${CMAKE_CURRENT_BINARY_DIR}
          -DREPO_ROOT=${REPO_ROOT} -P ${CMAKE_CURRENT_SOURCE_DIR}/yaml_effects.cmake)

# Engine.
add_executable(engine_tests engine_tests.cpp)
target_link_libraries(engine_tests PRIVATE notamesh_core)
add_test(NAME engine_tests COMMAND engine_tests)

# Night light.
add_executable(night_tests night_tests.cpp)
target_link_libraries(night_tests PRIVATE notamesh_core)
add_test(NAME night_tests COMMAND night_tests)

# Smooth transition between effects.
add_executable(fade_tests fade_tests.cpp)
target_link_libraries(fade_tests PRIVATE notamesh_core)
add_test(NAME fade_tests COMMAND fade_tests)

# Star.
add_executable(star_tests star_tests.cpp)
target_link_libraries(star_tests PRIVATE notamesh_core)
add_test(NAME star_tests COMMAND star_tests)

# iDeal Led strip.
add_executable(strip_tests strip_tests.cpp)
target_link_libraries(strip_tests PRIVATE notamesh_core)
add_test(NAME strip_tests COMMAND strip_tests)

# iDeal Led curtain.
add_executable(curtain_tests curtain_tests.cpp)
target_link_libraries(curtain_tests PRIVATE notamesh_core)
add_test(NAME curtain_tests COMMAND curtain_tests)

# Gallery and night light of the curtain.
add_executable(gallery_tests gallery_tests.cpp)
target_link_libraries(gallery_tests PRIVATE notamesh_core)
add_test(NAME gallery_tests COMMAND gallery_tests)
add_executable(curtain_night_tests curtain_night_tests.cpp)
target_link_libraries(curtain_night_tests PRIVATE notamesh_core)
add_test(NAME curtain_night_tests COMMAND curtain_night_tests)

# New Year show.
add_executable(new_year_tests new_year_tests.cpp)
target_link_libraries(new_year_tests PRIVATE notamesh_core)
add_test(NAME new_year_tests COMMAND new_year_tests)

# Scenario comparisons with the reference: demo, smooth transition, transition effects, black start, overlays.
set(MY_MODE "0,1,2,4,5,9,10,11,14,16,17,18,19,21,22,28,30,32,34,36,37,38")
function(add_compare name ref)
  add_test(NAME ${name}
    COMMAND ${CMAKE_COMMAND} -DREF=$<TARGET_FILE:${ref}> -DPORT=$<TARGET_FILE:port_runner>
            -DOUT=${RUN_DIR}/${name} "-DARGS=${ARGN}" -P ${CMAKE_CURRENT_SOURCE_DIR}/compare.cmake)
endfunction()
foreach(seed IN ITEMS 1 2 3)
  foreach(fire IN ITEMS 0 1)
    foreach(len IN ITEMS 100 150 200)
      add_compare(compare_demo2_s${seed}_f${fire}_${len} ref_runner8
        --demo 2 --seed ${seed} --run-fire ${fire} --leds ${len} --ms 900000 --sample 50)
    endforeach()
  endforeach()
endforeach()
add_compare(compare_demo3 ref_runner8 --demo 3 --my ${MY_MODE} --ms 900000 --sample 50)
add_compare(compare_demo4 ref_runner8 --demo 4 --my ${MY_MODE} --ms 900000 --sample 50)
foreach(spark RANGE 0 4)
  add_compare(compare_spark${spark} ref_runner8 --demo 1 --spark ${spark} --demo-time 20 --ms 400000 --sample 20)
endforeach()
add_compare(compare_blackstart ref_runner8 --blackstart 1 --demo 2 --ms 30000)
add_compare(compare_overlays_demo ref_runner8 --demo 2 --glitter 1 --background 1 --candle 1 --ms 900000 --sample 50)
add_compare(compare_wide_300 ref_runner16 --demo 2 --run-fire 1 --leds 300 --ms 900000 --sample 50)

# Overlays (glitter, background, candles) on top of an effect: the 10 ms tick is the same in both runs, so the
# frames must match.
add_test(NAME compare_mode_overlays
  COMMAND ${CMAKE_COMMAND} -DREF=$<TARGET_FILE:ref_runner8> -DPORT=$<TARGET_FILE:port_runner>
          -DOUT=${RUN_DIR}/mode_overlays
          "-DARGS=--mode;17;--change;0;--glitter;1;--background;1;--candle;1;--blackstart;0;--ms;60000;--leds;150"
          -P ${CMAKE_CURRENT_SOURCE_DIR}/compare.cmake)
file(MAKE_DIRECTORY ${RUN_DIR})
add_test(NAME ref_deterministic
  COMMAND ${CMAKE_COMMAND} -DREF=$<TARGET_FILE:ref_runner8> -DPORT=$<TARGET_FILE:ref_runner8>
          -DOUT=${RUN_DIR}/ref_deterministic "-DARGS=--demo;2;--ms;300000"
          -P ${CMAKE_CURRENT_SOURCE_DIR}/compare.cmake)
