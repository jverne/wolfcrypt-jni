# Patches to wolfSSL 5.9.2 Commercial FIPS Source

These patches and shims track modifications needed to build the wolfSSL
5.9.2 commercial FIPS source (`wolfssl-5.9.2-commercial-fips-linuxv5.2.1`)
for Android via the wolfcrypt-jni NDK build. Each item documents a change
that must be rationalized with wolfSSL support before any FIPS
certification submission.

## Root Cause

The 5.9.2 commercial package has a version mismatch between its TLS /
OpenSSL-compat layer and the FIPS-certified wolfcrypt boundary code.
`FIPS_VERSION_GE()` guards in `src/ssl_crypto.c`, `src/tls13.c`,
`src/pk.c`, `wolfcrypt/src/evp.c`, `wolfcrypt/src/pwdbased.c`, and
`wolfcrypt/src/wc_port.c` evaluate to true for FIPS v7, activating
call sites for newer wolfcrypt APIs (`_ex`, `_ct`, `_Free`, `_Init`
variants) that do not exist in the FIPS-certified `wolfcrypt/src/`
files. The bundled `wolfcryptjni/IDE/Android/` CMakeLists.txt in the
commercial package would hit the same errors if built end-to-end.

## Applying Patches

From the wolfssl source root:

    git apply --check /path/to/patches/NNN-name.patch
    git apply /path/to/patches/NNN-name.patch

## Patch Index

### 001-aes-direct-int-return.patch

**Bug**: `src/ssl_crypto.c` (lines 3042, 3078) checks the return value
of `wc_AesEncryptDirect()` / `wc_AesDecryptDirect()` for FIPS >= 5.3,
but `wolfssl/wolfcrypt/aes.h` and `wolfcrypt/src/aes.c` only provide
`int`-returning variants for `WOLFSSL_LINUXKM` builds. All other builds
declare `void`, causing a hard compile error.

**Fix**: Add a three-way declaration guard in `aes.h` (LinuxKM gets
`__must_check int`, FIPS >= 5.3 gets `int`, everyone else gets `void`)
and add the `int`-returning implementation in `aes.c` as a new `#elif`
branch before the existing `void` `#else`.

**Affects**: `wolfssl/wolfcrypt/aes.h` (header, outside boundary) and
`wolfcrypt/src/aes.c` (FIPS boundary — hash recalibration required).

**Impact on FIPS boundary**: Yes. `aes.c` is inside the FIPS integrity
check region. The in-core hash must be recalibrated after applying.

**Upstream reference**: wolfPKCS11 PR #217 hit the same issue with FIPS
v5.2 modules.

**Status**: Applied. Pending report to wolfSSL support.

## Compatibility Shim: wolfssl_fips_compat.c

A standalone C file compiled OUTSIDE the FIPS boundary (after
`wolfcrypt_last.c`). It provides thin wrappers for every wolfcrypt API
that the TLS layer references but the 5.9.2 FIPS boundary code does not
define. Because it lives outside the boundary, it does not affect the
in-core integrity hash and does not require recalibration.

Source: `IDE/Android/app/src/main/cpp/wolfssl_fips_compat.c`

### Shims provided

| Function | Called from | Delegates to | Notes |
|----------|-----------|-------------|-------|
| `wc_CmacFree` | `ssl_crypto.c` (FIPS >= 5.3) | zero-fills struct | No cleanup function in 5.9.2 |
| `wc_DhAgree_ct` | `pk.c` (FIPS >= 7.0) | `wc_DhAgree` | Non-constant-time fallback |
| `wc_HmacSetKey_ex` | `pwdbased.c` (FIPS v3 >= 6.0.0) | `wc_HmacSetKey` | Ignores `allowShort` param |
| `wc_Tls13_HKDF_Expand_Label_ex` | `tls13.c` (FIPS >= 6.0) | `wc_Tls13_HKDF_Expand_Label` | Ignores `heap`/`devId` |
| `wc_Tls13_HKDF_Extract_ex` | `tls13.c` (FIPS >= 6.0) | `wc_Tls13_HKDF_Extract` | Ignores `heap`/`devId` |
| `wc_AesXtsInit` | `evp.c` (FIPS >= 5.3) | `XMEMSET` zero-init | Split init not in 5.9.2 |
| `wc_AesXtsSetKeyNoInit` | `evp.c` (FIPS >= 5.3) | `wc_AesXtsSetKey` | Combined set-key fallback |
| `wc_DrbgState_MutexInit` | `wc_port.c` (FIPS v3 >= 7.0.0) | no-op | DRBG mutex not in 5.9.2 |
| `wc_DrbgState_MutexFree` | `wc_port.c` (FIPS v3 >= 7.0.0) | no-op | DRBG mutex not in 5.9.2 |
| `wc_ecc_oid_cache_init` | `wc_port.c` (FIPS >= 6.0) | no-op | OID cache not in 5.9.2 |
| `wc_ecc_oid_cache_free` | `wc_port.c` (FIPS >= 6.0) | no-op | OID cache not in 5.9.2 |
| `accept4` | `wc_port.c` (__ANDROID__) | returns ENOSYS | API < 21 only; triggers existing fallback |

**Status**: All shims active. Pending report to wolfSSL support.

## CMake-Level Workarounds

These are not patches to the commercial source but changes in the
project's `CMakeLists.txt` that work around 5.9.2 limitations:

| Change | Reason |
|--------|--------|
| Removed `-DWOLFSSL_SHAKE128` | `sha3.c` has no SHAKE128 implementation; only SHAKE256 |
| Added `-DWC_AES_BLOCK_SIZE=16` | `settings.h` only defines this for `FIPS_VERSION3_LT(6,0,0)` |
| Added `-DWC_SHA3_128_BLOCK_SIZE=168` | Constant exists in test code but not in `sha3.h` |
| Added `chacha.c`, `poly1305.c`, `chacha20_poly1305.c` | Missing from FIPS source list despite `HAVE_CHACHA`/`HAVE_POLY1305` |
| `HAVE_CRL_MONITOR` only on arm64-v8a | `inotify_init1` requires API 21+; G2/G2.5 are API 17/23 |
| 64-char FIPS hash placeholders | In-core check is HMAC-SHA-256 (64 hex, `fips_test.c` `FIPS_IN_CORE_VERIFY_SZ` = 32); the real value is patched into the .so after linking by `fips-hash.gradle` |

## Reporting to wolfSSL

All items in this file should be reported to wolfSSL support as a single
bug report covering the 5.9.2 commercial FIPS Android build. Key points:

1. The bundled `wolfcryptjni/IDE/Android/` CMakeLists.txt has never been
   tested end-to-end for the 5.9.2 commercial FIPS package.
2. The TLS / OpenSSL-compat layer references 11 wolfcrypt APIs that do
   not exist in the FIPS boundary code.
3. `aes.h`/`aes.c` have a type mismatch for AES Direct functions when
   FIPS >= 5.3 and not building for LinuxKM.
4. `sha3.c` has SHAKE256 but not SHAKE128.
5. `chacha.c`, `poly1305.c`, `chacha20_poly1305.c` are absent from the
   FIPS source ordering list despite being required by the defines.
