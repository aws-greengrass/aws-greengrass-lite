// aws-greengrass-lite - AWS IoT Greengrass runtime for constrained devices
// Copyright Amazon.com, Inc. or its affiliates. All Rights Reserved.
// SPDX-License-Identifier: Apache-2.0

#include <errno.h>
#include <gg/cleanup.h>
#include <gg/error.h>
#include <gg/log.h>
#include <gg/types.h>
#include <gg/utils.h>
#include <ggl/core_bus/aws_iot_mqtt.h>
#include <iotcored-pkcs11-recovery-test.h>
#include <pthread.h>
#include <sys/types.h>
#include <time.h>
#include <stdbool.h>
#include <stdint.h>

static pthread_mutex_t mtx = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cond = PTHREAD_COND_INITIALIZER;
static bool connected = false;

static GgError connection_status_callback(
    void *ctx, uint32_t handle, GgObject data
) {
    (void) ctx;
    (void) handle;

    bool status = false;
    GgError ret = ggl_aws_iot_mqtt_connection_status_parse(data, &status);
    if (ret != GG_ERR_OK) {
        return ret;
    }

    GG_LOGI("iotcored connection status: %s.", status ? "connected" : "down");
    if (status) {
        GG_MTX_SCOPE_GUARD(&mtx);
        connected = true;
        pthread_cond_signal(&cond);
    }
    return GG_ERR_OK;
}

GgError run_iotcored_pkcs11_recovery_test(
    GgBuffer socket_name, uint32_t timeout_s
) {
    struct timespec deadline;
    clock_gettime(CLOCK_REALTIME, &deadline);
    deadline.tv_sec += (time_t) timeout_s;

    uint32_t sub_handle = 0;
    while (true) {
        GgError ret = ggl_aws_iot_mqtt_connection_status(
            socket_name, connection_status_callback, NULL, NULL, &sub_handle
        );
        if (ret == GG_ERR_OK) {
            break;
        }
        struct timespec now;
        clock_gettime(CLOCK_REALTIME, &now);
        if (now.tv_sec >= deadline.tv_sec) {
            GG_LOGE("FAIL: could not subscribe to iotcored connection status.");
            return GG_ERR_FAILURE;
        }
        (void) gg_sleep_ms(1000);
    }

    GG_MTX_SCOPE_GUARD(&mtx);
    while (!connected) {
        int ret = pthread_cond_timedwait(&cond, &mtx, &deadline);
        if ((ret != 0) && (ret != EINTR)) {
            GG_LOGE(
                "FAIL: iotcored did not connect within %u seconds.", timeout_s
            );
            return GG_ERR_FAILURE;
        }
    }

    GG_LOGI("PASS: iotcored connected.");
    return GG_ERR_OK;
}
