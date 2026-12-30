#include <pthread.h>
#include <stdint.h>
#include <string>

#include <ui/GraphicBuffer.h>
#include <ui/Rect.h>

using namespace android;

// ARMv7 EABI / AAPCS: `this` (self) is passed in r0; C1 constructors return `this`.
// TODO: Verify std::string parameter passing (by value vs const&) and GraphicBufferMapper::lock
// signature against exact LOS 15.1 libui symbols during full ROM link/runtime testing.
extern "C" void* _ZN7android13GraphicBufferC1EjjijNSt3__112basic_stringIcNS1_11char_traitsIcEENS1_9allocatorIcEEEE(
    void* self, uint32_t inWidth, uint32_t inHeight, int inFormat, uint32_t inUsage,
    std::string requestorName);

extern "C" void* _ZN7android13GraphicBufferC1Ejjij(
    void* self, uint32_t inWidth, uint32_t inHeight, int inFormat, uint32_t inUsage) {
    std::string requestorName = "<Unknown>";
    return _ZN7android13GraphicBufferC1EjjijNSt3__112basic_stringIcNS1_11char_traitsIcEENS1_9allocatorIcEEEE(
        self, inWidth, inHeight, inFormat, inUsage, requestorName);
}

extern "C" int32_t _ZN7android19GraphicBufferMapper4lockEPK13native_handlejRKNS_4RectEPPv(
    void* self, buffer_handle_t handle, uint32_t usage, const Rect& bounds, void** vaddr);

extern "C" int32_t _ZN7android19GraphicBufferMapper4lockEPK13native_handleiRKNS_4RectEPPv(
    void* self, buffer_handle_t handle, int32_t usage, const Rect& bounds, void** vaddr) {
    return _ZN7android19GraphicBufferMapper4lockEPK13native_handlejRKNS_4RectEPPv(
        self, handle, static_cast<uint32_t>(usage), bounds, vaddr);
}

extern "C" void* _ZN7android13SensorManagerC1Ev(void* self) {
    return self;
}

extern "C" void _ZN7android13SensorManager16createEventQueueEv(void** /*retVal*/, void* /*sensorMgr*/) {
}

extern "C" pthread_mutex_t _ZN7android9SingletonINS_13SensorManagerEE5sLockE = PTHREAD_MUTEX_INITIALIZER;
extern "C" void* _ZN7android9SingletonINS_13SensorManagerEE9sInstanceE = NULL;
