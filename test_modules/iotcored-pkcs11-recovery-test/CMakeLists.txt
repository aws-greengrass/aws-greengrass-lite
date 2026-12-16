# aws-greengrass-lite - AWS IoT Greengrass runtime for constrained devices
# Copyright Amazon.com, Inc. or its affiliates. All Rights Reserved.
# SPDX-License-Identifier: Apache-2.0

ggl_init_module(iotcored-pkcs11-recovery-test LIBS gg-sdk ggl-common core-bus
                                                   core-bus-aws-iot-mqtt)

# PKCS#11 fault-injection module used by this test. It needs the PKCS#11 header
# from p11-kit, so it is only built when p11-kit is available.
pkg_search_module(p11kit IMPORTED_TARGET p11-kit-1)
if(p11kit_FOUND)
  add_library(pkcs11-fault-wrapper MODULE fault-wrapper/pkcs11_fault_wrapper.c)
  target_link_libraries(pkcs11-fault-wrapper PRIVATE PkgConfig::p11kit
                                                     ${CMAKE_DL_LIBS})
  # The project-wide link options (-pie, -z nodlopen) would make the module
  # impossible to load with dlopen.
  set_target_properties(pkcs11-fault-wrapper PROPERTIES LINK_OPTIONS "")
endif()
