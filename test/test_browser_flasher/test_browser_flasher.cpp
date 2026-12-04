// test_browser_flasher.cpp — Tests for BrowserFlasher.

#include <stdio.h>
#include <string.h>

#include "unity.h"
#include "core/BrowserFlasher.h"

void setUp() {}
void tearDown() {}

static const uint8_t VALID_IMAGE[] = {0xE9, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06};

static void test_validate_valid_image() {
  BrowserFlasher bf;
  TEST_ASSERT_TRUE(bf.validateImage(VALID_IMAGE, sizeof(VALID_IMAGE), "1.0.0"));
  TEST_ASSERT_EQUAL(FlashStage::STAGED, bf.progress().stage);
}

static void test_validate_null_data() {
  BrowserFlasher bf;
  TEST_ASSERT_FALSE(bf.validateImage(nullptr, 100, nullptr));
  TEST_ASSERT_EQUAL(FlashStage::FAILED, bf.progress().stage);
  TEST_ASSERT_EQUAL(FlashError::INVALID_MAGIC, bf.progress().error);
}

static void test_validate_too_small() {
  BrowserFlasher bf;
  uint8_t tiny[] = {0xE9};
  TEST_ASSERT_FALSE(bf.validateImage(tiny, 1, nullptr));
}

static void test_validate_bad_magic() {
  BrowserFlasher bf;
  uint8_t bad[] = {0xFF, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06};
  TEST_ASSERT_FALSE(bf.validateImage(bad, sizeof(bad), nullptr));
  TEST_ASSERT_EQUAL(FlashError::INVALID_MAGIC, bf.progress().error);
}

static void test_validate_too_large() {
  BrowserFlasher bf;
  uint8_t data[8] = {0xE9};
  TEST_ASSERT_FALSE(bf.validateImage(data, BF_MAX_IMAGE_SIZE + 1, nullptr));
  TEST_ASSERT_EQUAL(FlashError::TOO_LARGE, bf.progress().error);
}

static void test_verify_signature() {
  BrowserFlasher bf;
  bf.validateImage(VALID_IMAGE, sizeof(VALID_IMAGE), "1.0.0");
  TEST_ASSERT_TRUE(
      bf.verifySignature("abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789"));
  TEST_ASSERT_TRUE(bf.isSignatureVerified());
}

static void test_verify_signature_null() {
  BrowserFlasher bf;
  TEST_ASSERT_FALSE(bf.verifySignature(nullptr));
  TEST_ASSERT_FALSE(bf.isSignatureVerified());
}

static void test_begin_flash() {
  BrowserFlasher bf;
  bf.validateImage(VALID_IMAGE, sizeof(VALID_IMAGE), "1.0.0");
  TEST_ASSERT_TRUE(bf.beginFlash());
  TEST_ASSERT_EQUAL(FlashStage::FLASHING, bf.progress().stage);
}

static void test_begin_flash_not_staged() {
  BrowserFlasher bf;
  TEST_ASSERT_FALSE(bf.beginFlash());
}

static void test_write_chunk() {
  BrowserFlasher bf;
  bf.validateImage(VALID_IMAGE, sizeof(VALID_IMAGE), "1.0.0");
  bf.beginFlash();
  TEST_ASSERT_TRUE(bf.writeChunk(4));
  TEST_ASSERT_EQUAL(4, (int)bf.progress().bytesWritten);
  TEST_ASSERT_EQUAL(50, bf.progress().percentComplete);
}

static void test_write_chunk_failure() {
  BrowserFlasher bf;
  bf.validateImage(VALID_IMAGE, sizeof(VALID_IMAGE), "1.0.0");
  bf.beginFlash();
  bf.injectWriteFailure(true);
  TEST_ASSERT_FALSE(bf.writeChunk(4));
  TEST_ASSERT_EQUAL(FlashStage::FAILED, bf.progress().stage);
  TEST_ASSERT_EQUAL(FlashError::WRITE_FAILED, bf.progress().error);
}

static void test_finalize_success() {
  BrowserFlasher bf;
  bf.validateImage(VALID_IMAGE, sizeof(VALID_IMAGE), "1.0.0");
  bf.beginFlash();
  bf.writeChunk(sizeof(VALID_IMAGE));
  TEST_ASSERT_TRUE(bf.finalize());
  TEST_ASSERT_EQUAL(FlashStage::COMPLETE, bf.progress().stage);
  TEST_ASSERT_EQUAL(100, bf.progress().percentComplete);
}

static void test_finalize_incomplete() {
  BrowserFlasher bf;
  bf.validateImage(VALID_IMAGE, sizeof(VALID_IMAGE), "1.0.0");
  bf.beginFlash();
  bf.writeChunk(2);
  TEST_ASSERT_FALSE(bf.finalize());
  TEST_ASSERT_EQUAL(FlashError::VERIFY_FAILED, bf.progress().error);
}

static void test_rollback() {
  BrowserFlasher bf;
  bf.validateImage(VALID_IMAGE, sizeof(VALID_IMAGE), "1.0.0");
  bf.beginFlash();
  TEST_ASSERT_TRUE(bf.requestRollback());
  TEST_ASSERT_EQUAL(FlashStage::IDLE, bf.progress().stage);
  TEST_ASSERT_EQUAL(1, (int)bf.rollbackCount());
}

static void test_rollback_idle() {
  BrowserFlasher bf;
  TEST_ASSERT_FALSE(bf.requestRollback());
}

static void test_abort() {
  BrowserFlasher bf;
  bf.validateImage(VALID_IMAGE, sizeof(VALID_IMAGE), "1.0.0");
  bf.beginFlash();
  bf.abort();
  TEST_ASSERT_EQUAL(FlashStage::IDLE, bf.progress().stage);
}

static void test_firmware_info() {
  BrowserFlasher bf;
  bf.validateImage(VALID_IMAGE, sizeof(VALID_IMAGE), "2.1.0");
  TEST_ASSERT_EQUAL_STRING("2.1.0", bf.firmware().version);
  TEST_ASSERT_EQUAL(sizeof(VALID_IMAGE), bf.firmware().size);
  TEST_ASSERT_EQUAL(0xE9, bf.firmware().magic);
}

static void test_export_json() {
  BrowserFlasher bf;
  bf.validateImage(VALID_IMAGE, sizeof(VALID_IMAGE), "1.0.0");
  char buf[512];
  size_t len = bf.exportJson(buf, sizeof(buf));
  TEST_ASSERT_TRUE(len > 0);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"1.0.0\""));
}

static void test_verify_signature_with_data_correct() {
  BrowserFlasher bf;
  bf.validateImage(VALID_IMAGE, sizeof(VALID_IMAGE), "1.0.0");
  TEST_ASSERT_FALSE(
      bf.verifySignature("0000000000000000000000000000000000000000000000000000000000000000",
                         VALID_IMAGE, sizeof(VALID_IMAGE)));
  TEST_ASSERT_FALSE(bf.isSignatureVerified());
}

static void test_verify_signature_wrong_length() {
  BrowserFlasher bf;
  bf.validateImage(VALID_IMAGE, sizeof(VALID_IMAGE), "1.0.0");
  TEST_ASSERT_FALSE(bf.verifySignature("tooshort"));
  TEST_ASSERT_FALSE(bf.isSignatureVerified());
}

static void test_verify_signature_no_data_accepts() {
  BrowserFlasher bf;
  bf.validateImage(VALID_IMAGE, sizeof(VALID_IMAGE), "1.0.0");
  TEST_ASSERT_TRUE(
      bf.verifySignature("abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789"));
  TEST_ASSERT_TRUE(bf.isSignatureVerified());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_validate_valid_image);
  RUN_TEST(test_validate_null_data);
  RUN_TEST(test_validate_too_small);
  RUN_TEST(test_validate_bad_magic);
  RUN_TEST(test_validate_too_large);
  RUN_TEST(test_verify_signature);
  RUN_TEST(test_verify_signature_null);
  RUN_TEST(test_begin_flash);
  RUN_TEST(test_begin_flash_not_staged);
  RUN_TEST(test_write_chunk);
  RUN_TEST(test_write_chunk_failure);
  RUN_TEST(test_finalize_success);
  RUN_TEST(test_finalize_incomplete);
  RUN_TEST(test_rollback);
  RUN_TEST(test_rollback_idle);
  RUN_TEST(test_abort);
  RUN_TEST(test_firmware_info);
  RUN_TEST(test_export_json);
  RUN_TEST(test_verify_signature_with_data_correct);
  RUN_TEST(test_verify_signature_wrong_length);
  RUN_TEST(test_verify_signature_no_data_accepts);
  return UNITY_END();
}
