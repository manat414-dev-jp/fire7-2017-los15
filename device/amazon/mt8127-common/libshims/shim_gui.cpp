#include <stdint.h>

// Real LOS 15.1 libgui symbol: status_t SurfaceControl::setLayer(int32_t) (ARMv7 AAPCS: r0 = this).
extern "C" int32_t _ZN7android14SurfaceControl8setLayerEi(void* self, int32_t layer);

// Legacy Lollipop caller symbol: SurfaceControl::setLayer(uint32_t)
extern "C" int32_t _ZN7android14SurfaceControl8setLayerEj(void* self, uint32_t layer) {
    return _ZN7android14SurfaceControl8setLayerEi(self, static_cast<int32_t>(layer));
}
