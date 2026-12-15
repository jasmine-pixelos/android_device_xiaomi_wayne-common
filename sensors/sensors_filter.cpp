/*
 * SPDX-FileCopyrightText: 2026 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * Multihal sub-HAL that wraps the Qualcomm sensors.ssc.so module and hides
 * its device orientation sensors (TYPE_DEVICE_ORIENTATION, wakeup and
 * non-wakeup). When such a sensor exists, WindowOrientationListener follows
 * its decision with no hysteresis or settle time of its own, and the SSC
 * algorithm rotates on a slight tilt. Without it, the framework uses its
 * accelerometer-based judge (AccelSensorJudge).
 *
 * Every other sensor is passed through unchanged, with its original handle,
 * and the device is the vendor module's own, so poll, batch, flush and
 * direct channels go straight to the vendor code.
 */

#define LOG_TAG "sensors.wayne_filter"

#include <dlfcn.h>
#include <errno.h>
#include <pthread.h>

#include <vector>

#include <hardware/hardware.h>
#include <hardware/sensors.h>
#include <log/log.h>

namespace {

constexpr const char* kVendorLib = "sensors.ssc.so";

struct sensors_module_t* gVendor = nullptr;
std::vector<sensor_t> gSensors;
pthread_once_t gOnce = PTHREAD_ONCE_INIT;

void init() {
    void* lib = dlopen(kVendorLib, RTLD_NOW);
    if (lib == nullptr) {
        ALOGE("dlopen %s failed: %s", kVendorLib, dlerror());
        return;
    }
    gVendor = static_cast<sensors_module_t*>(dlsym(lib, HAL_MODULE_INFO_SYM_AS_STR));
    if (gVendor == nullptr) {
        ALOGE("dlsym %s in %s failed: %s", HAL_MODULE_INFO_SYM_AS_STR, kVendorLib, dlerror());
        return;
    }

    const sensor_t* list = nullptr;
    int count = gVendor->get_sensors_list(gVendor, &list);
    for (int i = 0; i < count; i++) {
        if (list[i].type == SENSOR_TYPE_DEVICE_ORIENTATION) {
            ALOGI("hiding sensor '%s' (handle %d)", list[i].name, list[i].handle);
            continue;
        }
        gSensors.push_back(list[i]);
    }
    ALOGI("passing %zu of %d sensors", gSensors.size(), count);
}

int get_sensors_list(struct sensors_module_t*, struct sensor_t const** list) {
    pthread_once(&gOnce, init);
    if (gVendor == nullptr) {
        *list = nullptr;
        return 0;
    }
    *list = gSensors.data();
    return static_cast<int>(gSensors.size());
}

int set_operation_mode(unsigned int mode) {
    pthread_once(&gOnce, init);
    if (gVendor == nullptr || gVendor->set_operation_mode == nullptr) return -EINVAL;
    return gVendor->set_operation_mode(mode);
}

int open_sensors(const struct hw_module_t*, const char* id, struct hw_device_t** device) {
    pthread_once(&gOnce, init);
    if (gVendor == nullptr) return -ENODEV;
    return gVendor->common.methods->open(&gVendor->common, id, device);
}

struct hw_module_methods_t sensors_module_methods = {
        .open = open_sensors,
};

}  // namespace

extern "C" __attribute__((visibility("default"))) struct sensors_module_t HAL_MODULE_INFO_SYM = {
        .common =
                {
                        .tag = HARDWARE_MODULE_TAG,
                        .module_api_version = SENSORS_MODULE_API_VERSION_0_1,
                        .hal_api_version = HARDWARE_HAL_API_VERSION,
                        .id = SENSORS_HARDWARE_MODULE_ID,
                        .name = "Wayne sensors filter (device orientation hidden)",
                        .author = "The LineageOS Project",
                        .methods = &sensors_module_methods,
                },
        .get_sensors_list = get_sensors_list,
        .set_operation_mode = set_operation_mode,
};
