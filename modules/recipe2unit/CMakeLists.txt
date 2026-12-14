# aws-greengrass-lite - AWS IoT Greengrass runtime for constrained devices
# Copyright Amazon.com, Inc. or its affiliates. All Rights Reserved.
# SPDX-License-Identifier: Apache-2.0

ggl_init_module(
  recipe2unit
  LIBS gg-sdk
       ggl-constants
       ggl-yaml
       ggl-recipe
       ggl-semver
       core-bus
       core-bus-gg-config)
