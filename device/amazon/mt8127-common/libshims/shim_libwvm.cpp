#include <stddef.h>
#include <stdint.h>

// Legacy Lollipop Widevine (libwvm.so) ABI shims forwarded to real LOS 15.1 symbols (ARMv7 AAPCS).
extern "C" void* _ZN7android16MediaBufferGroupC1Ej(void* self, size_t growthLimit);
extern "C" bool _ZNK7android12IMediaSource11ReadOptions14getNonBlockingEv(const void* self);
extern "C" bool _ZNK7android12IMediaSource11ReadOptions9getSeekToEPxPNS1_8SeekModeE(
    const void* self, int64_t* time_us, int32_t* mode);
extern "C" int32_t _ZN7android16MediaBufferGroup14acquire_bufferEPPNS_11MediaBufferEbj(
    void* self, void** out, bool nonBlocking, size_t requestedSize);

extern "C" void* _ZN7android16MediaBufferGroupC1Ev(void* self) {
    return _ZN7android16MediaBufferGroupC1Ej(self, 0);
}

extern "C" bool _ZNK7android11MediaSource11ReadOptions14getNonBlockingEv(const void* self) {
    return _ZNK7android12IMediaSource11ReadOptions14getNonBlockingEv(self);
}

extern "C" bool _ZNK7android11MediaSource11ReadOptions9getSeekToEPxPNS1_8SeekModeE(
    const void* self, int64_t* time_us, int32_t* mode) {
    return _ZNK7android12IMediaSource11ReadOptions9getSeekToEPxPNS1_8SeekModeE(self, time_us, mode);
}

extern "C" int32_t _ZN7android16MediaBufferGroup14acquire_bufferEPPNS_11MediaBufferEb(
    void* self, void** out, bool nonBlocking) {
    return _ZN7android16MediaBufferGroup14acquire_bufferEPPNS_11MediaBufferEbj(
        self, out, nonBlocking, 0);
}

extern "C" int32_t _ZN7android16MediaBufferGroup14acquire_bufferEPPNS_11MediaBufferE(
    void* self, void** out) {
    return _ZN7android16MediaBufferGroup14acquire_bufferEPPNS_11MediaBufferEbj(
        self, out, false, 0);
}
