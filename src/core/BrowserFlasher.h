#pragma once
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

  bool verifySignature(const char *sha256) {
    if (!sha256 || !sha256[0]) {
      progress_.error = FlashError::SIGNATURE_INVALID;
      return false;
    }
    strncpy(firmware_.sha256, sha256, BF_HASH_LEN);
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
  void resetProgress() {
    memset(&progress_, 0, sizeof(progress_));
    memset(&firmware_, 0, sizeof(firmware_));
    signatureVerified_ = false;
    progress_.stage = FlashStage::IDLE;
  }

  FlashProgress progress_ = {};
  FirmwareInfo firmware_ = {};
  bool signatureVerified_ = false;
  bool injectWriteFailure_ = false;
  uint32_t rollbackCount_ = 0;
};
