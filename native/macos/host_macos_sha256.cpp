// Port (macOS): the SHA-256 provider of macos/bcrypt.h, on the system's crypto library.
#include "bcrypt.h"

#include <CommonCrypto/CommonDigest.h>
#include <cstring>

#pragma clang diagnostic ignored "-Wdeprecated-declarations"

namespace gt4::host {
struct Sha256 { CC_SHA256_CTX context; };
}

LONG BCryptOpenAlgorithmProvider(BCRYPT_ALG_HANDLE *algorithm, LPCWSTR, LPVOID, ULONG) {
  *algorithm = reinterpret_cast<BCRYPT_ALG_HANDLE>(static_cast<UINT_PTR>(1));
  return 0;
}

LONG BCryptCreateHash(BCRYPT_ALG_HANDLE, BCRYPT_HASH_HANDLE *hash, PUCHAR, ULONG, PUCHAR, ULONG, ULONG) {
  auto *state = new gt4::host::Sha256();
  CC_SHA256_Init(&state->context);
  *hash = state;
  return 0;
}

LONG BCryptHashData(BCRYPT_HASH_HANDLE hash, PUCHAR data, ULONG size, ULONG) {
  CC_SHA256_Update(&static_cast<gt4::host::Sha256 *>(hash)->context, data, static_cast<CC_LONG>(size));
  return 0;
}

LONG BCryptFinishHash(BCRYPT_HASH_HANDLE hash, PUCHAR output, ULONG size, ULONG) {
  if (size < CC_SHA256_DIGEST_LENGTH) return -1;
  CC_SHA256_Final(output, &static_cast<gt4::host::Sha256 *>(hash)->context);
  return 0;
}

LONG BCryptDestroyHash(BCRYPT_HASH_HANDLE hash) { delete static_cast<gt4::host::Sha256 *>(hash); return 0; }
LONG BCryptCloseAlgorithmProvider(BCRYPT_ALG_HANDLE, ULONG) { return 0; }
