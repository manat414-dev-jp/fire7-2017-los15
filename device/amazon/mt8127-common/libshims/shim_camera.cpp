#include <stdint.h>
#include <string>

#include <ui/GraphicBuffer.h>
#include <ui/Rect.h>

using namespace android;

// ARMv7 EABI / AAPCS: `this` (self) is passed in r0; C1 constructors return `this`.
// Verified against LOS 15.1 libui.so via arm-linux-androideabi-nm -D and objdump.
//
// WARNING: Lollipop callers (libcam_utils.so, libMtkOmxVenc.so, libcam.client.so)
// allocate 128 bytes (0x80) for GraphicBuffer, whereas Oreo 8.1 sizeof(GraphicBuffer)
// is 136 bytes (0x88; mGenerationNumber sits at offset 0x80). Because callers keep
// the pointer returned by operator new(128) and ignore the ctor return value, this
// cannot be reallocated inside the ctor. Monitor for heap corruption during bring-up.
extern "C" void* _ZN7android13GraphicBufferC1EjjijNSt3__112basic_stringIcNS1_11char_traitsIcEENS1_9allocatorIcEEEE(
    void* self, uint32_t inWidth, uint32_t inHeight, int inFormat, uint32_t inUsage,
    std::string requestorName);

// Consumed by: libMtkOmxVenc.so, libcam.client.so, libcam_utils.so
extern "C" void* _ZN7android13GraphicBufferC1Ejjij(
    void* self, uint32_t inWidth, uint32_t inHeight, int inFormat, uint32_t inUsage) {
    std::string requestorName = "<Unknown>";
    return _ZN7android13GraphicBufferC1EjjijNSt3__112basic_stringIcNS1_11char_traitsIcEENS1_9allocatorIcEEEE(
        self, inWidth, inHeight, inFormat, inUsage, requestorName);
}

extern "C" int32_t _ZN7android19GraphicBufferMapper4lockEPK13native_handlejRKNS_4RectEPPv(
    void* self, buffer_handle_t handle, uint32_t usage, const Rect& bounds, void** vaddr);

// Consumed by: libMtkOmxVdec.so, libcam.client.so
extern "C" int32_t _ZN7android19GraphicBufferMapper4lockEPK13native_handleiRKNS_4RectEPPv(
    void* self, buffer_handle_t handle, int32_t usage, const Rect& bounds, void** vaddr) {
    return _ZN7android19GraphicBufferMapper4lockEPK13native_handlejRKNS_4RectEPPv(
        self, handle, static_cast<uint32_t>(usage), bounds, vaddr);
}
