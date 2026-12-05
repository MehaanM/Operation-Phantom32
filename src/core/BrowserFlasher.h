#pragma once
#include "FirmwareVerifier.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

// BrowserFlasher — firmware update verification and staging.
//
// Validates firmware images before flashing: checks magic bytes,
// version compatibility, size limits, and optional SHA-256 signatures.
// Staged updates are verified in a two-phase commit to prevent bricking.
//
// The actual flashing uses ESP-IDF OTA APIs on real hardware;
// this module handles validation, staging, and rollback logic.

static constexpr size_t BF_VERSION_LEN = 16;
static constexpr size_t BF_HASH_LEN = 64;
static constexpr uint32_t BF_MAGIC = 0xE9;
static constexpr uint32_t BF_MAX_IMAGE_SIZE = 1536 * 1024;

enum class FlashStage : uint8_t { IDLE, VALIDATING, STAGED, FLASHING, VERIFYING, COMPLETE, FAILED };

enum class FlashError : uint8_t {
  NONE,
  INVALID_MAGIC,
  TOO_LARGE,
  VERSION_MISMATCH,
  SIGNATURE_INVALID,
  WRITE_FAILED,
  VERIFY_FAILED,
  ROLLBACK_NEEDED,
};

struct FirmwareInfo {
  char version[BF_VERSION_LEN];
  uint32_t size;
  uint8_t magic;
  char sha256[BF_HASH_LEN + 1];
  bool valid;
};

struct FlashProgress {
  FlashStage stage;
  FlashError error;
  uint32_t bytesWritten;
  uint32_t totalBytes;
  uint8_t percentComplete;
};

class BrowserFlasher {
 public:
  void setVerifier(FirmwareVerifier *v) { verifier_ = v; }

  // Validate a signed firmware image. Requires a FirmwareVerifier with a
  // loaded public key. Rejects images that fail any verification step.
  bool validateSignedImage(const uint8_t *data, uint32_t size) {
    resetProgress();
    progress_.stage = FlashStage::VALIDATING;
    progress_.totalBytes = size;

    if (!verifier_ || !verifier_->hasKey()) {
      progress_.error = FlashError::SIGNATURE_INVALID;
      progress_.stage = FlashStage::FAILED;
      return false;
    }

    VerifyResult vr = verifier_->verify(data, size);
    if (vr != VerifyResult::OK) {
      if (vr == VerifyResult::BAD_MAGIC)
        progress_.error = FlashError::INVALID_MAGIC;
      else if (vr == VerifyResult::TOO_LARGE)
        progress_.error = FlashError::TOO_LARGE;
      else if (vr == VerifyResult::SIGNATURE_INVALID || vr == VerifyResult::HASH_MISMATCH)
        progress_.error = FlashError::SIGNATURE_INVALID;
      else
        progress_.error = FlashError::VERIFY_FAILED;
      progress_.stage = FlashStage::FAILED;
      return false;
    }

    firmware_.magic = data[0];
    firmware_.size = verifier_->verifiedPayloadSize();
    firmware_.valid = true;
    signatureVerified_ = true;
    progress_.totalBytes = firmware_.size;
    progress_.stage = FlashStage::STAGED;
    return true;
  }

  bool validateImage(const uint8_t *data, uint32_t size, const char *expectedVersion) {
    resetProgress();
    progress_.stage = FlashStage::VALIDATING;
    progress_.totalBytes = size;

    if (!data || size < 8) {
      progress_.error = FlashError::INVALID_MAGIC;
      progress_.stage = FlashStage::FAILED;
      return false;
    }

    if (data[0] != BF_MAGIC) {
      progress_.error = FlashError::INVALID_MAGIC;
      progress_.stage = FlashStage::FAILED;
      return false;
    }

    if (size > BF_MAX_IMAGE_SIZE) {
      progress_.error = FlashError::TOO_LARGE;
      progress_.stage = FlashStage::FAILED;
      return false;
    }

    firmware_.magic = data[0];
    firmware_.size = size;
    firmware_.valid = true;

    if (expectedVersion) {
      strncpy(firmware_.version, expectedVersion, BF_VERSION_LEN - 1);
    }

    progress_.stage = FlashStage::STAGED;
    return true;
  }

  bool verifySignature(const char *expectedSha256, const uint8_t *data = nullptr,
                       uint32_t dataLen = 0) {
    if (!expectedSha256 || !expectedSha256[0]) {
      progress_.error = FlashError::SIGNATURE_INVALID;
      return false;
    }
    if (strlen(expectedSha256) != 64) {
      progress_.error = FlashError::SIGNATURE_INVALID;
      return false;
    }
    memcpy(firmware_.sha256, expectedSha256, BF_HASH_LEN);
    firmware_.sha256[BF_HASH_LEN] = '\0';

    if (data && dataLen > 0) {
      char computed[65] = {};
      computeSha256(data, dataLen, computed);
      for (size_t i = 0; i < 64; ++i) {
        char a = computed[i];
        char b = expectedSha256[i];
        if (a >= 'A' && a <= 'F')
          a += 32;
        if (b >= 'A' && b <= 'F')
          b += 32;
        if (a != b) {
          progress_.error = FlashError::SIGNATURE_INVALID;
          signatureVerified_ = false;
          return false;
        }
      }
    }
    signatureVerified_ = true;
    return true;
  }

  bool beginFlash() {
    if (progress_.stage != FlashStage::STAGED) {
      progress_.error = FlashError::WRITE_FAILED;
      return false;
    }
    progress_.stage = FlashStage::FLASHING;
    return true;
  }

  bool writeChunk(uint32_t chunkSize) {
    if (progress_.stage != FlashStage::FLASHING) {
      progress_.error = FlashError::WRITE_FAILED;
      return false;
    }
    if (injectWriteFailure_) {
      progress_.error = FlashError::WRITE_FAILED;
      progress_.stage = FlashStage::FAILED;
      return false;
    }
    progress_.bytesWritten += chunkSize;
    if (progress_.totalBytes > 0)
      progress_.percentComplete =
          (uint8_t)((uint64_t)progress_.bytesWritten * 100 / progress_.totalBytes);
    return true;
  }

  bool finalize() {
    if (progress_.stage != FlashStage::FLASHING) {
      progress_.error = FlashError::VERIFY_FAILED;
      return false;
    }
    progress_.stage = FlashStage::VERIFYING;
    if (progress_.bytesWritten < progress_.totalBytes) {
      progress_.error = FlashError::VERIFY_FAILED;
      progress_.stage = FlashStage::FAILED;
      return false;
    }
    progress_.stage = FlashStage::COMPLETE;
    progress_.percentComplete = 100;
    return true;
  }

  bool requestRollback() {
    if (progress_.stage == FlashStage::IDLE)
      return false;
    progress_.error = FlashError::ROLLBACK_NEEDED;
    progress_.stage = FlashStage::IDLE;
    rollbackCount_++;
    return true;
  }

  void abort() { resetProgress(); }

  const FlashProgress &progress() const { return progress_; }
  const FirmwareInfo &firmware() const { return firmware_; }
  bool isSignatureVerified() const { return signatureVerified_; }
  uint32_t rollbackCount() const { return rollbackCount_; }

  void injectWriteFailure(bool f) { injectWriteFailure_ = f; }

  size_t exportJson(char *buf, size_t bufLen) const {
    if (!buf || bufLen < 16)
      return 0;
    size_t pos = 0;
    auto append = [&](const char *s) {
      while (*s && pos + 1 < bufLen)
        buf[pos++] = *s++;
    };
    char tmp[256];
    snprintf(tmp, sizeof(tmp),
             "{\"stage\":%u,\"error\":%u,\"progress\":%u,\"written\":%u,\"total\":%u,\"version\":"
             "\"%s\",\"signed\":%s}",
             (unsigned)progress_.stage, (unsigned)progress_.error, progress_.percentComplete,
             progress_.bytesWritten, progress_.totalBytes, firmware_.version,
             signatureVerified_ ? "true" : "false");
    append(tmp);
    buf[pos] = '\0';
    return pos;
  }

 private:
  static void computeSha256(const uint8_t *data, uint32_t len, char out[65]) {
    uint8_t hash[32];
#ifndef PHANTOM32_NATIVE_TEST
    mbedtls_sha256(data, len, hash, 0);
#else
    // Minimal software SHA-256 for native test builds.
    uint32_t h0 = 0x6a09e667, h1 = 0xbb67ae85, h2 = 0x3c6ef372, h3 = 0xa54ff53a;
    uint32_t h4 = 0x510e527f, h5 = 0x9b05688c, h6 = 0x1f83d9ab, h7 = 0x5be0cd19;
    static const uint32_t k[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4,
        0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe,
        0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f,
        0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7,
        0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc,
        0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b,
        0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116,
        0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
        0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7,
        0xc67178f2};
    auto rotr = [](uint32_t x, int n) -> uint32_t { return (x >> n) | (x << (32 - n)); };
    auto ch = [](uint32_t x, uint32_t y, uint32_t z) -> uint32_t { return (x & y) ^ (~x & z); };
    auto maj = [](uint32_t x, uint32_t y, uint32_t z) -> uint32_t {
      return (x & y) ^ (x & z) ^ (y & z);
    };
    auto S0 = [&](uint32_t x) -> uint32_t { return rotr(x, 2) ^ rotr(x, 13) ^ rotr(x, 22); };
    auto S1 = [&](uint32_t x) -> uint32_t { return rotr(x, 6) ^ rotr(x, 11) ^ rotr(x, 25); };
    auto s0 = [&](uint32_t x) -> uint32_t { return rotr(x, 7) ^ rotr(x, 18) ^ (x >> 3); };
    auto s1 = [&](uint32_t x) -> uint32_t { return rotr(x, 17) ^ rotr(x, 19) ^ (x >> 10); };

    uint64_t bitLen = (uint64_t)len * 8;
    size_t padLen = len + 1;
    while (padLen % 64 != 56)
      ++padLen;
    padLen += 8;
    uint8_t *msg = new uint8_t[padLen]();
    memcpy(msg, data, len);
    msg[len] = 0x80;
    for (int i = 0; i < 8; ++i)
      msg[padLen - 1 - i] = (uint8_t)(bitLen >> (i * 8));

    for (size_t off = 0; off < padLen; off += 64) {
      uint32_t w[64];
      for (int i = 0; i < 16; ++i)
        w[i] = ((uint32_t)msg[off + i * 4] << 24) | ((uint32_t)msg[off + i * 4 + 1] << 16) |
               ((uint32_t)msg[off + i * 4 + 2] << 8) | msg[off + i * 4 + 3];
      for (int i = 16; i < 64; ++i)
        w[i] = s1(w[i - 2]) + w[i - 7] + s0(w[i - 15]) + w[i - 16];
      uint32_t a = h0, b = h1, c = h2, d = h3, e = h4, f = h5, g = h6, hh = h7;
      for (int i = 0; i < 64; ++i) {
        uint32_t t1 = hh + S1(e) + ch(e, f, g) + k[i] + w[i];
        uint32_t t2 = S0(a) + maj(a, b, c);
        hh = g;
        g = f;
        f = e;
        e = d + t1;
        d = c;
        c = b;
        b = a;
        a = t1 + t2;
      }
      h0 += a;
      h1 += b;
      h2 += c;
      h3 += d;
      h4 += e;
      h5 += f;
      h6 += g;
      h7 += hh;
    }
    delete[] msg;
    uint32_t hv[8] = {h0, h1, h2, h3, h4, h5, h6, h7};
    for (int i = 0; i < 8; ++i)
      for (int j = 0; j < 4; ++j)
        hash[i * 4 + j] = (uint8_t)(hv[i] >> (24 - j * 8));
#endif
    for (int i = 0; i < 32; ++i)
      snprintf(out + i * 2, 3, "%02x", hash[i]);
  }

  void resetProgress() {
    progress_ = FlashProgress{};
    firmware_ = FirmwareInfo{};
    signatureVerified_ = false;
    progress_.stage = FlashStage::IDLE;
  }

  FlashProgress progress_ = {};
  FirmwareInfo firmware_ = {};
  FirmwareVerifier *verifier_ = nullptr;
  bool signatureVerified_ = false;
  bool injectWriteFailure_ = false;
  uint32_t rollbackCount_ = 0;
};
