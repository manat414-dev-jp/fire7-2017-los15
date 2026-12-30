#define LOG_TAG "libshim_gui"

#include <new>
#include <stdint.h>

#include <gui/BufferQueue.h>
#include <gui/SurfaceComposerClient.h>
#include <log/log.h>
#include <nativebase/nativebase.h>
#include <ui/Fence.h>
#include <ui/GraphicBuffer.h>
#include <utils/String8.h>
#include <utils/StrongPointer.h>

// Real LOS 15.1 libui.so / libgui.so symbols (verified via arm-linux-androideabi-nm -D):
//   _ZN7android13GraphicBufferC1EPK13native_handleNS0_16HandleWrapMethodEjjijyj
//   _ZN7android5Fence4waitEi
//   _ZN7android21SurfaceComposerClient13createSurfaceERKNS_7String8EjjijPNS_14SurfaceControlEjj
//   _ZN7android11BufferQueue17createBufferQueueEPNS_2spINS_22IGraphicBufferProducerEEEPNS1_INS_22IGraphicBufferConsumerEEEb

extern "C" void* _ZN7android13GraphicBufferC1EPK13native_handleNS0_16HandleWrapMethodEjjijyj(
    void* self, const native_handle_t* handle, android::GraphicBuffer::HandleWrapMethod method,
    uint32_t width, uint32_t height, android::PixelFormat format, uint32_t layerCount,
    uint64_t usage, uint32_t stride);

// Legacy Lollipop: GraphicBuffer::GraphicBuffer(ANativeWindowBuffer* buffer, bool keepOwnership)
// Consumed by: libshowlogo.so (kpoc_charger).
// Note: `buffer` comes from Oreo libgui's Surface::dequeueBuffer(), so its layout matches
// Oreo <nativebase/nativebase.h>.
// WARNING: libshowlogo.so allocates 128 bytes (0x80) for GraphicBuffer, whereas Oreo 8.1
// sizeof(GraphicBuffer) is 136 bytes (0x88; mGenerationNumber sits at offset 0x80).
// Callers ignore the ctor return value and use the pointer returned by operator new(128).
extern "C" void* _ZN7android13GraphicBufferC1EP19ANativeWindowBufferb(
    void* self, ANativeWindowBuffer* buffer, bool keepOwnership) {
    if (buffer == nullptr) {
        ALOGE("GraphicBuffer(ANativeWindowBuffer*, bool) called with null buffer");
        return self;
    }
    const android::GraphicBuffer::HandleWrapMethod method =
        keepOwnership ? android::GraphicBuffer::TAKE_HANDLE
                      : android::GraphicBuffer::WRAP_HANDLE;
    const uint32_t layerCount = buffer->layerCount > 0
        ? static_cast<uint32_t>(buffer->layerCount)
        : 1u;
    const uint64_t usage = static_cast<uint64_t>(static_cast<uint32_t>(buffer->usage_deprecated));
    return _ZN7android13GraphicBufferC1EPK13native_handleNS0_16HandleWrapMethodEjjijyj(
        self,
        buffer->handle,
        method,
        static_cast<uint32_t>(buffer->width),
        static_cast<uint32_t>(buffer->height),
        static_cast<android::PixelFormat>(buffer->format),
        layerCount,
        usage,
        static_cast<uint32_t>(buffer->stride));
}

// Legacy Lollipop: status_t Fence::wait(unsigned int timeout)
// Consumed by: libshowlogo.so (kpoc_charger passes 0xffffffffu = TIMEOUT_NEVER = -1).
extern "C" int32_t _ZN7android5Fence4waitEj(void* self, uint32_t timeout) {
    return static_cast<android::Fence*>(self)->wait(static_cast<int>(timeout));
}

// Legacy Lollipop:
//   sp<SurfaceControl> SurfaceComposerClient::createSurface(
//       const String8& name, uint32_t w, uint32_t h, PixelFormat format, uint32_t flags)
// Consumed by: libshowlogo.so, libaal.so
// ARMv7 AAPCS: hidden sret pointer in r0, `this` in r1.
extern "C" void _ZN7android21SurfaceComposerClient13createSurfaceERKNS_7String8Ejjij(
    void* retVal, android::SurfaceComposerClient* self, const android::String8& name,
    uint32_t w, uint32_t h, android::PixelFormat format, uint32_t flags) {
    android::sp<android::SurfaceControl> sc =
        self->createSurface(name, w, h, format, flags, nullptr, 0, 0);
    new (retVal) android::sp<android::SurfaceControl>(sc);
}

// Legacy Lollipop:
//   BufferQueue::createBufferQueue(sp<IGraphicBufferProducer>*, sp<IGraphicBufferConsumer>*,
//                                  const sp<IGraphicBufferAlloc>&)
// Consumed by: libgui_ext.so
extern "C" void _ZN7android11BufferQueue17createBufferQueueEPNS_2spINS_22IGraphicBufferProducerEEEPNS1_INS_22IGraphicBufferConsumerEEERKNS1_INS_19IGraphicBufferAllocEEE(
    android::sp<android::IGraphicBufferProducer>* outProducer,
    android::sp<android::IGraphicBufferConsumer>* outConsumer,
    const void* /*allocator*/) {
    android::BufferQueue::createBufferQueue(outProducer, outConsumer, false);
}
