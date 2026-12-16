// aws-greengrass-lite - AWS IoT Greengrass runtime for constrained devices
// Copyright Amazon.com, Inc. or its affiliates. All Rights Reserved.
// SPDX-License-Identifier: Apache-2.0

// Checks that iotcored reconnects after a PKCS#11 credential read fails. See
// README.md for how to set up the token and inject the failure.

#include <gg/buffer.h>
#include <gg/error.h>
#include <gg/types.h>
#include <ggl/nucleus/init.h>
#include <iotcored-pkcs11-recovery-test.h>
#include <stdint.h>
#include <stdlib.h>

int main(int argc, char **argv) {
    ggl_nucleus_init();

    GgBuffer socket_name = GG_STR("aws_iot_mqtt");
    uint32_t timeout_s = 900;
    if (argc > 1) {
        socket_name = gg_buffer_from_null_term(argv[1]);
    }
    if (argc > 2) {
        timeout_s = (uint32_t) strtoul(argv[2], NULL, 10);
    }

    GgError ret = run_iotcored_pkcs11_recovery_test(socket_name, timeout_s);
    if (ret != GG_ERR_OK) {
        return 1;
    }
    return 0;
}
