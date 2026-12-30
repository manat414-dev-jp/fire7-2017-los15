#define LOG_TAG "libshim_skia"

#include <stdint.h>

#include <log/log.h>

// Real LOS 15.1 libskia.so symbols (verified via arm-linux-androideabi-nm -D):
//   _ZN8SkBitmap14tryAllocPixelsEPNS_9AllocatorE
//   _ZN8SkCanvas9drawColorEj11SkBlendMode
//
// Split into libshim_skia so libaal.so can pull it without adding libskia.so (5.8 MB)
// to kpoc_charger or media.omx.
extern "C" bool _ZN8SkBitmap14tryAllocPixelsEPNS_9AllocatorE(void* self, void* allocator);
extern "C" void _ZN8SkCanvas9drawColorEj11SkBlendMode(void* self, uint32_t color, int mode);

// Legacy Lollipop: void SkBitmap::allocPixels(Allocator*, SkColorTable*)
// Consumed by: libaal.so
extern "C" void _ZN8SkBitmap11allocPixelsEPNS_9AllocatorEP12SkColorTable(
    void* self, void* allocator, void* /*colorTable*/) {
    if (!_ZN8SkBitmap14tryAllocPixelsEPNS_9AllocatorE(self, allocator)) {
        ALOGE("SkBitmap::tryAllocPixels returned false");
    }
}

// Legacy Lollipop: void SkCanvas::drawColor(SkColor, SkXfermode::Mode)
// Enum values 0..28 (kClear..kLuminosity) match SkBlendMode 1:1.
// Consumed by: libaal.so
extern "C" void _ZN8SkCanvas9drawColorEjN10SkXfermode4ModeE(
    void* self, uint32_t color, int mode) {
    _ZN8SkCanvas9drawColorEj11SkBlendMode(self, color, mode);
}
