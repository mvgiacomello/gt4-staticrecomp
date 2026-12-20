// Port (macOS): stands for the hashing header the game's entry point uses for one SHA-256 of a file.
// The six functions keep the shape of the original interface; the digest comes from the system's crypto library.
#pragma once

#include "win_types.h"

typedef unsigned char UCHAR;
typedef UCHAR *PUCHAR;
typedef PVOID BCRYPT_ALG_HANDLE, BCRYPT_HASH_HANDLE;
#define BCRYPT_SHA256_ALGORITHM L"SHA256"

LONG BCryptOpenAlgorithmProvider(BCRYPT_ALG_HANDLE *algorithm, LPCWSTR name, LPVOID, ULONG flags);
LONG BCryptCreateHash(BCRYPT_ALG_HANDLE algorithm, BCRYPT_HASH_HANDLE *hash, PUCHAR secret, ULONG secret_size,
                     PUCHAR info, ULONG info_size, ULONG flags);
LONG BCryptHashData(BCRYPT_HASH_HANDLE hash, PUCHAR data, ULONG size, ULONG flags);
LONG BCryptFinishHash(BCRYPT_HASH_HANDLE hash, PUCHAR output, ULONG size, ULONG flags);
LONG BCryptDestroyHash(BCRYPT_HASH_HANDLE hash);
LONG BCryptCloseAlgorithmProvider(BCRYPT_ALG_HANDLE algorithm, ULONG flags);
