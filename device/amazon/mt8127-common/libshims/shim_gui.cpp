#include <stdint.h>

// Real libgui symbol (status_t SurfaceControl::setLayer(uint32_t) on ARMv7 AAPCS: r0 = this).
// Declared extern so we forward rather than shadow libgui.
extern "C" int32_t _ZN7android14SurfaceControl8setLayerEj(void* self, uint32_t layer);

extern "C" int32_t _ZN7android14SurfaceControl8setLayerEi(void* self, int32_t layer) {
    return _ZN7android14SurfaceControl8setLayerEj(self, static_cast<uint32_t>(layer));
}
