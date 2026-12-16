/*
 * wolfssl_fips_compat.c
 *
 * Compatibility shims for wolfSSL 5.9.2 commercial FIPS source.
 *
 * The TLS/OpenSSL-compat layer in this release references newer wolfcrypt
 * APIs that do not exist in the FIPS-certified wolfcrypt source files.
 * FIPS_VERSION_GE() guards activate these call sites for FIPS v7 builds,
 * but the functions were never added to the boundary code.
 *
 * This file provides thin wrappers that delegate to the existing API.
 * It lives OUTSIDE the FIPS boundary (compiled after wolfcrypt_last.c)
 * and does not affect the in-core integrity hash.
 *
 * To be reported to wolfSSL support for resolution in a future release.
 */

#include <wolfssl/wolfcrypt/settings.h>

#if defined(HAVE_FIPS)

#include <wolfssl/wolfcrypt/types.h>
#include <wolfssl/wolfcrypt/error-crypt.h>

/* --- wc_CmacFree -------------------------------------------------------- */
/* ssl_crypto.c:2130 calls wc_CmacFree() for FIPS >= 5.3.
 * The 5.9.2 FIPS source has no Cmac cleanup function.
 * The old Cmac struct has no dynamically-allocated members, so a no-op
 * is safe. */
#ifdef WOLFSSL_CMAC
#include <wolfssl/wolfcrypt/cmac.h>
int wc_CmacFree(Cmac* cmac)
{
    if (cmac == NULL)
        return BAD_FUNC_ARG;
    XMEMSET(cmac, 0, sizeof(Cmac));
    return 0;
}
#endif

/* --- wc_DhAgree_ct ------------------------------------------------------- */
/* pk.c:4946 calls wc_DhAgree_ct() for FIPS >= 7.0.
 * The 5.9.2 source only has wc_DhAgree (non-constant-time).
 * Delegate to the existing function. */
#ifdef HAVE_DH
#include <wolfssl/wolfcrypt/dh.h>
int wc_DhAgree_ct(DhKey* key, byte* agree, word32* agreeSz,
                  const byte* priv, word32 privSz,
                  const byte* otherPub, word32 pubSz)
{
    return wc_DhAgree(key, agree, agreeSz, priv, privSz, otherPub, pubSz);
}
#endif

/* --- wc_HmacSetKey_ex ---------------------------------------------------- */
/* pwdbased.c:264 calls wc_HmacSetKey_ex() for FIPS v3 >= 6.0.0.
 * The 5.9.2 source only has wc_HmacSetKey.
 * The _ex variant adds an allowShortPasswd param which we ignore. */
#include <wolfssl/wolfcrypt/hmac.h>
int wc_HmacSetKey_ex(Hmac* hmac, int type, const byte* key, word32 keySz,
                     int allowShort)
{
    (void)allowShort;
    return wc_HmacSetKey(hmac, type, key, keySz);
}

/* --- wc_Tls13_HKDF_Expand_Label_ex / wc_Tls13_HKDF_Extract_ex ----------- */
/* tls13.c calls the _ex variants for FIPS >= 6.0.
 * The 5.9.2 source only has the non-_ex versions.
 * The _ex variants add heap and devId params which we ignore. */
#include <wolfssl/wolfcrypt/kdf.h>
int wc_Tls13_HKDF_Expand_Label_ex(byte* okm, word32 okmLen,
                                   const byte* prk, word32 prkLen,
                                   const byte* protocol, word32 protocolLen,
                                   const byte* label, word32 labelLen,
                                   const byte* info, word32 infoLen,
                                   int digest, void* heap, int devId)
{
    (void)heap;
    (void)devId;
    return wc_Tls13_HKDF_Expand_Label(okm, okmLen, prk, prkLen,
                                       protocol, protocolLen,
                                       label, labelLen,
                                       info, infoLen, digest);
}

int wc_Tls13_HKDF_Extract_ex(byte* prk, const byte* salt, word32 saltLen,
                              byte* ikm, word32 ikmLen, int digest,
                              void* heap, int devId)
{
    (void)heap;
    (void)devId;
    return wc_Tls13_HKDF_Extract(prk, salt, (int)saltLen,
                                  ikm, (int)ikmLen, digest);
}

/* --- wc_AesXtsInit / wc_AesXtsSetKeyNoInit ------------------------------- */
/* evp.c:8194 calls wc_AesXtsInit() + wc_AesXtsSetKeyNoInit() for
 * FIPS >= 5.3. The 5.9.2 source only has wc_AesXtsSetKey (combined).
 * wc_AesXtsInit is a no-op init; wc_AesXtsSetKeyNoInit sets key on
 * an already-initialized struct. For 5.9.2 we zero-init and delegate
 * to the combined function. */
#ifdef WOLFSSL_AES_XTS
#include <wolfssl/wolfcrypt/aes.h>
int wc_AesXtsInit(XtsAes* aes, void* heap, int devId)
{
    if (aes == NULL)
        return BAD_FUNC_ARG;
    (void)heap;
    (void)devId;
    XMEMSET(aes, 0, sizeof(XtsAes));
    return 0;
}

int wc_AesXtsSetKeyNoInit(XtsAes* aes, const byte* key, word32 len, int dir)
{
    return wc_AesXtsSetKey(aes, key, len, dir, NULL, INVALID_DEVID);
}
#endif

/* --- wc_DrbgState_MutexInit / wc_DrbgState_MutexFree -------------------- */
/* wc_port.c calls these for FIPS v3 >= 7.0.0.
 * Not present in 5.9.2 random.c.
 * The DRBG mutex management is optional — provide no-ops. */
#if defined(HAVE_HASHDRBG) && !defined(WC_NO_RNG)
int wc_DrbgState_MutexInit(void)
{
    return 0;
}
void wc_DrbgState_MutexFree(void)
{
}
#endif

/* --- wc_ecc_oid_cache_init / wc_ecc_oid_cache_free ----------------------- */
/* wc_port.c calls these for FIPS >= 6.0 with HAVE_OID_ENCODING.
 * Not present in 5.9.2 ecc.c.
 * The OID encoding cache is optional — provide no-ops. */
#if defined(HAVE_ECC) && defined(HAVE_OID_ENCODING)
int wc_ecc_oid_cache_init(void)
{
    return 0;
}
void wc_ecc_oid_cache_free(void)
{
}
#endif

/* --- accept4 shim for API < 21 ------------------------------------------ */
/* wc_port.c:5485 calls accept4() under __USE_GNU && __ANDROID__.
 * NDK declares it for all API levels but only provides a linker stub
 * from API 21. The calling function (wc_accept_cloexec) already has a
 * fallback to plain accept() when accept4 returns ENOSYS, so we just
 * return -1 with errno=ENOSYS to trigger that path. */
#if defined(__ANDROID__) && __ANDROID_API__ < 21
#include <errno.h>
#include <sys/socket.h>
int accept4(int sockfd, struct sockaddr* addr,
            socklen_t* addrlen, int flags)
{
    (void)sockfd;
    (void)addr;
    (void)addrlen;
    (void)flags;
    errno = ENOSYS;
    return -1;
}
#endif

#endif /* HAVE_FIPS */
