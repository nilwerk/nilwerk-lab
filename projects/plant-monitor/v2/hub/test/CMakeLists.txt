# Host unit tests for the V2 hub logic (task 7.4). No ESP-IDF, no board: gcc/clang + cmake.
# CI: cmake -S projects/plant-monitor/v2/hub/test -B build-hub-host && cmake --build build-hub-host && ctest --test-dir build-hub-host --output-on-failure
cmake_minimum_required(VERSION 3.16)
project(nw_hub_host C)
set(CMAKE_C_STANDARD 11)
set(HUB ${CMAKE_CURRENT_SOURCE_DIR}/..)
add_executable(test_hub
  test_hub.c
  ${HUB}/src/hub_pairing.c
  ${HUB}/src/hub_pair_cmd.c
  ${HUB}/src/hub_poll.c
  ${HUB}/src/hub_reading_json.c
  ${HUB}/src/hub_forecast.c
  ${HUB}/src/hub_ui_fsm.c
  ${HUB}/src/hub_ui_view.c
  ${HUB}/src/hub_ingest.c
  ${HUB}/src/hub_claim.c
  ${HUB}/src/hub_claim_cmd.c
  ${HUB}/src/hub_http_policy.c
  ${HUB}/src/hub_link.c
  ${HUB}/src/hub_sync.c)
target_include_directories(test_hub PRIVATE ${HUB}/include ${HUB}/../../firmware/components/upload/include)
target_compile_options(test_hub PRIVATE -Wall -Wextra -Werror)
if(NOT MSVC)
  target_compile_options(test_hub PRIVATE -fsanitize=address,undefined -fno-sanitize-recover=undefined)
  target_link_options(test_hub PRIVATE -fsanitize=address,undefined)
endif()
enable_testing()
add_test(NAME hub_host COMMAND test_hub)
