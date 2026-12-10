// aws-greengrass-lite - AWS IoT Greengrass runtime for constrained devices
// Copyright Amazon.com, Inc. or its affiliates. All Rights Reserved.
// SPDX-License-Identifier: Apache-2.0

#ifndef IOTCORED_PKCS11_RECOVERY_TEST_H
#define IOTCORED_PKCS11_RECOVERY_TEST_H

#include <gg/error.h>
#include <gg/types.h>
#include <stdint.h>

/// Waits until iotcored on `socket_name` reports an MQTT connection, or
/// `timeout_s` seconds pass. Returns GG_ERR_OK if it connected.
GgError run_iotcored_pkcs11_recovery_test(
    GgBuffer socket_name, uint32_t timeout_s
);

#endif
