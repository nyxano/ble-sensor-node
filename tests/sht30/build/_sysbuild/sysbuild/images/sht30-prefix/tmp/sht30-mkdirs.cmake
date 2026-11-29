# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file LICENSE.rst or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION ${CMAKE_VERSION}) # this file comes with cmake

# If CMAKE_DISABLE_SOURCE_CHANGES is set to true and the source directory is an
# existing directory in our source tree, calling file(MAKE_DIRECTORY) on it
# would cause a fatal error, even though it would be a no-op.
if(NOT EXISTS "C:/dev_nrf54/ble-sensor-node/tests/sht30")
  file(MAKE_DIRECTORY "C:/dev_nrf54/ble-sensor-node/tests/sht30")
endif()
file(MAKE_DIRECTORY
  "C:/dev_nrf54/ble-sensor-node/tests/sht30/build/sht30"
  "C:/dev_nrf54/ble-sensor-node/tests/sht30/build/_sysbuild/sysbuild/images/sht30-prefix"
  "C:/dev_nrf54/ble-sensor-node/tests/sht30/build/_sysbuild/sysbuild/images/sht30-prefix/tmp"
  "C:/dev_nrf54/ble-sensor-node/tests/sht30/build/_sysbuild/sysbuild/images/sht30-prefix/src/sht30-stamp"
  "C:/dev_nrf54/ble-sensor-node/tests/sht30/build/_sysbuild/sysbuild/images/sht30-prefix/src"
  "C:/dev_nrf54/ble-sensor-node/tests/sht30/build/_sysbuild/sysbuild/images/sht30-prefix/src/sht30-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "C:/dev_nrf54/ble-sensor-node/tests/sht30/build/_sysbuild/sysbuild/images/sht30-prefix/src/sht30-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "C:/dev_nrf54/ble-sensor-node/tests/sht30/build/_sysbuild/sysbuild/images/sht30-prefix/src/sht30-stamp${cfgdir}") # cfgdir has leading slash
endif()
