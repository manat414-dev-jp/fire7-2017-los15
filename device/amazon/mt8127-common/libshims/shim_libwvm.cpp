#include <stdint.h>

// Legacy Lollipop Widevine (libwvm.so) ABI shims for ARMv7 AAPCS.
// Real newer MediaBufferGroup::acquire_buffer(..., bool) is declared extern so it is
// forwarded instead of shadowed.
// TODO: Verify exact LOS 15.1 libstagefright_foundation/libmedia signatures during build
// (Oreo 8.1 may take an extra size_t requestedSize arg on acquire_buffer or ReadOptions).
extern "C" int32_t _ZN7android16MediaBufferGroup14acquire_bufferEPPNS_11MediaBufferEb(
    void* self, void** out, bool nonBlocking);

extern "C" void* _ZN7android16MediaBufferGroupC1Ev(void* self) {
    return self;
}

extern "C" bool _ZNK7android11MediaSource11ReadOptions14getNonBlockingEv(const void* /*self*/) {
    return false;
}

extern "C" bool _ZNK7android11MediaSource11ReadOptions9getSeekToEPxPNS1_8SeekModeE(
    const void* /*self*/, int64_t* /*time_us*/, int32_t* /*mode*/) {
    return false;
}

extern "C" int32_t _ZN7android16MediaBufferGroup14acquire_bufferEPPNS_11MediaBufferE(
    void* self, void** out) {
    return _ZN7android16MediaBufferGroup14acquire_bufferEPPNS_11MediaBufferEb(self, out, false);
}
