#define LOG_TAG "libshim_sensor"

#include <dlfcn.h>
#include <new>
#include <pthread.h>
#include <stdint.h>
#include <string.h>

#include <log/log.h>
#include <sensor/SensorEventQueue.h>
#include <sensor/SensorManager.h>
#include <utils/String16.h>
#include <utils/String8.h>
#include <utils/StrongPointer.h>

// Compatibility shim for /system/lib/libcam.utils.sensorlistener.so.
//
// In Fire OS 55.6.5.9 (Android 5.1), SensorManager lived in libgui.so and had
// sizeof(SensorManager) == 36 bytes. In LineageOS 15.1 (Android 8.1), SensorManager
// moved to libsensor.so and grew to >= 68 bytes.
//
// Calling Oreo's SensorManager ctor in-place inside the blob's 36-byte allocation
// would overflow the heap. Instead:
//   1. SensorManager() writes a magic tag into the 36-byte stub object.
//   2. createEventQueue() delegates to SensorManager::getInstanceForPackage("camera").
//   3. getDefaultSensor(int) checks for the magic tag and delegates via dlsym() to
//      real libsensor.so (avoiding infinite recursion and leaving real callers intact).
//   4. Linking libsensor.so also satisfies all 6 DT_NEEDED-omitted libsensor symbols.

namespace {

constexpr uint32_t kShimSensorMgrMagic = 0x534D464B;  // "SMFK"

android::SensorManager& getRealSensorManager() {
    return android::SensorManager::getInstanceForPackage(android::String16("camera"));
}

using GetDefaultSensorFn = const android::Sensor* (*)(void*, int);

GetDefaultSensorFn resolveRealGetDefaultSensor() {
    static GetDefaultSensorFn fn = nullptr;
    if (fn == nullptr) {
        void* handle = dlopen("libsensor.so", RTLD_LAZY);
        if (handle != nullptr) {
            fn = reinterpret_cast<GetDefaultSensorFn>(
                dlsym(handle, "_ZN7android13SensorManager16getDefaultSensorEi"));
        }
        if (fn == nullptr) {
            ALOGE("Failed to resolve real SensorManager::getDefaultSensor: %s", dlerror());
        }
    }
    return fn;
}

}  // namespace

extern "C" pthread_mutex_t _ZN7android9SingletonINS_13SensorManagerEE5sLockE =
    PTHREAD_MUTEX_INITIALIZER;
extern "C" void* _ZN7android9SingletonINS_13SensorManagerEE9sInstanceE = nullptr;

// Legacy Lollipop: SensorManager::SensorManager()
extern "C" void* _ZN7android13SensorManagerC1Ev(void* self) {
    if (self != nullptr) {
        memset(self, 0, 36);
        *reinterpret_cast<uint32_t*>(self) = kShimSensorMgrMagic;
    }
    return self;
}

// Legacy Lollipop: sp<SensorEventQueue> SensorManager::createEventQueue()
// ARMv7 AAPCS: hidden sret pointer in r0, `this` in r1.
extern "C" void _ZN7android13SensorManager16createEventQueueEv(void* retVal, void* /*self*/) {
    android::sp<android::SensorEventQueue> queue =
        getRealSensorManager().createEventQueue(android::String8(""), 0);
    new (retVal) android::sp<android::SensorEventQueue>(queue);
}

// Intercepts SensorManager::getDefaultSensor(int) on the 36-byte shim object.
extern "C" const android::Sensor* _ZN7android13SensorManager16getDefaultSensorEi(
    void* self, int type) {
    GetDefaultSensorFn realFn = resolveRealGetDefaultSensor();
    if (realFn == nullptr) {
        return nullptr;
    }
    if (self != nullptr && *reinterpret_cast<const uint32_t*>(self) == kShimSensorMgrMagic) {
        return realFn(&getRealSensorManager(), type);
    }
    return realFn(self, type);
}
