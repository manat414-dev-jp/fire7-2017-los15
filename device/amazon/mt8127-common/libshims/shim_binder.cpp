#include <stddef.h>
#include <stdint.h>

// Real LOS 15.1 libbinder.so exports (verified via arm-linux-androideabi-nm -D):
//   _ZN7android6Parcel13writeString16EPKDsj
//   _ZNK7android6Parcel24readParcelFileDescriptorEv
//   _ZN7android6Parcel25writeParcelFileDescriptorEib
//   _ZN7android10IInterface8asBinderEv (MUST NOT be overridden here!)
extern "C" int32_t _ZN7android6Parcel13writeString16EPKDsj(
    void* self, const char16_t* str, size_t len);
extern "C" int _ZNK7android6Parcel24readParcelFileDescriptorEv(const void* self);
extern "C" int32_t _ZN7android6Parcel25writeParcelFileDescriptorEib(
    void* self, int fd, bool takeOwnership);

// Legacy Lollipop: Parcel::writeString16(unsigned short const*, unsigned int)
// Consumed by: /system/bin/thermald
extern "C" int32_t _ZN7android6Parcel13writeString16EPKtj(
    void* self, const uint16_t* str, size_t len) {
    return _ZN7android6Parcel13writeString16EPKDsj(
        self, reinterpret_cast<const char16_t*>(str), len);
}

// Legacy Lollipop: Parcel::readParcelFileDescriptor(int& outCommChannel) const
// Consumed by: /system/lib/libasp.so (uses return value directly in dup()).
extern "C" int _ZNK7android6Parcel24readParcelFileDescriptorERi(
    const void* self, int& outCommChannel) {
    outCommChannel = -1;
    return _ZNK7android6Parcel24readParcelFileDescriptorEv(self);
}

// Legacy Lollipop: Parcel::writeParcelFileDescriptor(int fd, int takeOwnership)
// Consumed by: /system/lib/libasp.so
extern "C" int32_t _ZN7android6Parcel25writeParcelFileDescriptorEii(
    void* self, int fd, int takeOwnership) {
    return _ZN7android6Parcel25writeParcelFileDescriptorEib(
        self, fd, takeOwnership != 0);
}
