#include <stddef.h>
#include <stdint.h>

extern "C" int _ZN7android6Parcel13writeString16EPKDsj(void* self, const char16_t* str, size_t len);
extern "C" int _ZN7android6Parcel13writeString16EPKtj(void* self, const uint16_t* str, size_t len) {
    return _ZN7android6Parcel13writeString16EPKDsj(self, reinterpret_cast<const char16_t*>(str), len);
}

// TODO: Verify exact LOS 15.1 libbinder symbol table & return semantics during full ROM build.
extern "C" int _ZNK7android6Parcel24readParcelFileDescriptorERi(const void* /*self*/, int& /*outCommChannel*/) {
    return 0;
}

extern "C" void* _ZN7android10IInterface8asBinderEv(void* /*self*/) {
    return nullptr;
}
