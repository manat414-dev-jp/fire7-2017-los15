#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

/*
 * OpenSSL 1.0 -> BoringSSL compatibility shims for:
 *   - /system/vendor/lib/mediadrm/libwvdrmengine.so (Widevine L3 DRM)
 *   - /system/bin/amzn_dha_tool
 *   - /system/bin/amzn_dha_hmac
 *
 * Attach specifically to those ELFs (do NOT attach globally to libcrypto.so) to
 * avoid interacting with libWVStreamControlAPI_L3.so's statically bundled OpenSSL.
 */

typedef struct evp_cipher_ctx_st EVP_CIPHER_CTX;
typedef struct evp_md_st EVP_MD;
typedef struct rsa_st RSA;

/* Real BoringSSL symbols exported by LOS 15.1 libcrypto.so (verified via nm -D). */
extern int EVP_EncryptFinal_ex(EVP_CIPHER_CTX *ctx, uint8_t *out, int *out_len);
extern int RSA_verify_PKCS1_PSS_mgf1(RSA *rsa, const uint8_t *mHash,
                                     const EVP_MD *Hash, const EVP_MD *mgf1Hash,
                                     const uint8_t *EM, int sLen);

/* Consumed by: libwvdrmengine.so */
int EVP_EncryptFinal(EVP_CIPHER_CTX *ctx, uint8_t *out, int *outl) {
    return EVP_EncryptFinal_ex(ctx, out, outl);
}

/* Consumed by: libwvdrmengine.so (NULL mgf1Hash means same as Hash in BoringSSL). */
int RSA_verify_PKCS1_PSS(RSA *rsa, const uint8_t *mHash, const EVP_MD *Hash,
                         const uint8_t *EM, int sLen) {
    return RSA_verify_PKCS1_PSS_mgf1(rsa, mHash, Hash, NULL, EM, sLen);
}

/* Consumed by: amzn_dha_hmac, amzn_dha_tool (no dynamic CONF modules in BoringSSL). */
void CONF_modules_unload(int all) {
    (void)all;
}

/* Consumed by: amzn_dha_hmac, amzn_dha_tool (static OID tables in BoringSSL). */
void OBJ_cleanup(void) {
}

/*
 * Consumed by: amzn_dha_tool (OpenSSL 1.0 1-arg signature).
 * Matches BoringSSL external/boringssl/src/include/openssl/mem.h:
 *   #define OPENSSL_free free
 *   #define CRYPTO_free OPENSSL_free
 */
void CRYPTO_free(void *ptr) {
    free(ptr);
}
