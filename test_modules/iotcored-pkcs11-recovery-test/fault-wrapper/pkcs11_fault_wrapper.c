// aws-greengrass-lite - AWS IoT Greengrass runtime for constrained devices
// Copyright Amazon.com, Inc. or its affiliates. All Rights Reserved.
// SPDX-License-Identifier: Apache-2.0

// Test-only PKCS#11 module that forwards every call to the module named by
// FAULT_PKCS11_MODULE, and fails selected calls on demand:
// - C_GetAttributeValue for CKA_VALUE returns CKR_DEVICE_ERROR while the file
//   named by FAULT_CERT_READ_FILE exists.
// - C_SignInit returns CKR_DEVICE_ERROR while the file named by
//   FAULT_SIGN_FILE exists.

#include <dlfcn.h>
#include <p11-kit/pkcs11.h>
#include <unistd.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>

static CK_FUNCTION_LIST_PTR real_module = NULL;
static CK_FUNCTION_LIST wrapped_module;

static bool fault_active(const char *env_name) {
    // NOLINTNEXTLINE(concurrency-mt-unsafe)
    const char *path = getenv(env_name);
    return (path != NULL) && (access(path, F_OK) == 0);
}

static CK_RV fault_get_attribute_value(
    CK_SESSION_HANDLE session,
    CK_OBJECT_HANDLE object,
    CK_ATTRIBUTE_PTR template,
    CK_ULONG count
) {
    for (CK_ULONG i = 0; i < count; i++) {
        if ((template[i].type == CKA_VALUE)
            && fault_active("FAULT_CERT_READ_FILE")) {
            return CKR_DEVICE_ERROR;
        }
    }
    return real_module->C_GetAttributeValue(session, object, template, count);
}

static CK_RV fault_sign_init(
    CK_SESSION_HANDLE session, CK_MECHANISM_PTR mechanism, CK_OBJECT_HANDLE key
) {
    if (fault_active("FAULT_SIGN_FILE")) {
        return CKR_DEVICE_ERROR;
    }
    return real_module->C_SignInit(session, mechanism, key);
}

// The project builds with -fvisibility=hidden; this is the module entry point.
__attribute__((visibility("default"))) CK_RV
C_GetFunctionList(CK_FUNCTION_LIST_PTR_PTR list) {
    if (list == NULL) {
        return CKR_ARGUMENTS_BAD;
    }
    if (real_module == NULL) {
        // NOLINTNEXTLINE(concurrency-mt-unsafe)
        const char *path = getenv("FAULT_PKCS11_MODULE");
        if (path == NULL) {
            return CKR_GENERAL_ERROR;
        }
        void *lib = dlopen(path, RTLD_NOW | RTLD_LOCAL);
        if (lib == NULL) {
            return CKR_GENERAL_ERROR;
        }
        CK_RV (*get_list)(CK_FUNCTION_LIST_PTR_PTR)
            = (CK_RV(*)(CK_FUNCTION_LIST_PTR_PTR)
            ) dlsym(lib, "C_GetFunctionList");
        if ((get_list == NULL) || (get_list(&real_module) != CKR_OK)) {
            return CKR_GENERAL_ERROR;
        }
        wrapped_module = *real_module;
        wrapped_module.C_GetFunctionList = C_GetFunctionList;
        wrapped_module.C_GetAttributeValue = fault_get_attribute_value;
        wrapped_module.C_SignInit = fault_sign_init;
    }
    *list = &wrapped_module;
    return CKR_OK;
}
