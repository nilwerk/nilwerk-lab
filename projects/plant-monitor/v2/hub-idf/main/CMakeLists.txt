# Hub app: main.c plus the host-tested pure-C hub logic, compiled from the shared hub folder (v2/hub).
# The hub sources have no ESP-IDF dependency (see ../../hub/README.md). Only files under ../../hub/src are added here.
file(GLOB HUB_SRCS "${CMAKE_CURRENT_LIST_DIR}/../../hub/src/*.c")
idf_component_register(SRCS "main.c" ${HUB_SRCS}
                       INCLUDE_DIRS "." "${CMAKE_CURRENT_LIST_DIR}/../../hub/include")
