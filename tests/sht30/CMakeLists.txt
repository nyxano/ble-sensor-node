cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(sht30_core_test)

target_sources(app PRIVATE src/main.c ../../src/sht30_core.c)
target_include_directories(app PRIVATE ../../src)
target_sources(app PRIVATE
    src/main.c
    src/test_ble_payload.c
    ../../src/sht30_core.c
    ../../src/ble_payload.c
    ../../src/sensor_service.c
)
