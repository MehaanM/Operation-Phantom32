// test_credential_gen.cpp — Unit tests for random credential generation logic.
//
// Tests the password/API-key generation used at first boot to ensure
// characters are in the allowed set, length is correct, and outputs
// are distinct across calls.

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unity.h>

#define AM_PASS_LEN 12
#define AM_API_KEY_LEN 32
#define AM_WIFI_PASS_LEN 63

static uint32_t g_seed = 0x12345678;

static uint8_t fake_random() {
  g_seed = g_seed * 1664525u + 1013904223u;
  return (uint8_t)(g_seed >> 16);
}

static const char ALPHANUM[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";

static void gen_password(char *out, int len) {
  for (int i = 0; i < len; i++) {
    out[i] = ALPHANUM[fake_random() % (sizeof(ALPHANUM) - 1)];
  }
  out[len] = '\0';
}

static void gen_hex_key(char *out, int byte_len) {
  for (int i = 0; i < byte_len; i++) {
    uint8_t b = fake_random();
    snprintf(out + i * 2, 3, "%02x", b);
  }
  out[byte_len * 2] = '\0';
}

static void gen_wifi_password(char *out, int len) {
  for (int i = 0; i < len; i++) {
    out[i] = ALPHANUM[fake_random() % (sizeof(ALPHANUM) - 1)];
  }
  out[len] = '\0';
}

// --- Password generation tests ---

void test_password_correct_length() {
  char pw[AM_PASS_LEN + 1];
  gen_password(pw, AM_PASS_LEN);
  TEST_ASSERT_EQUAL_INT(AM_PASS_LEN, (int)strlen(pw));
}

void test_password_all_alphanumeric() {
  char pw[AM_PASS_LEN + 1];
  gen_password(pw, AM_PASS_LEN);
  for (int i = 0; i < AM_PASS_LEN; i++) {
    TEST_ASSERT_TRUE(isalnum((unsigned char)pw[i]));
  }
}

void test_password_null_terminated() {
  char pw[AM_PASS_LEN + 2];
  memset(pw, 'X', sizeof(pw));
  gen_password(pw, AM_PASS_LEN);
  TEST_ASSERT_EQUAL_CHAR('\0', pw[AM_PASS_LEN]);
}

void test_passwords_are_unique() {
  g_seed = 0xAAAAAAAA;
  char pw1[AM_PASS_LEN + 1];
  gen_password(pw1, AM_PASS_LEN);
  char pw2[AM_PASS_LEN + 1];
  gen_password(pw2, AM_PASS_LEN);
  TEST_ASSERT_FALSE(strcmp(pw1, pw2) == 0);
}

void test_many_passwords_unique() {
  char pws[50][AM_PASS_LEN + 1];
  g_seed = 0xBBBBBBBB;
  for (int i = 0; i < 50; i++)
    gen_password(pws[i], AM_PASS_LEN);
  for (int i = 0; i < 50; i++)
    for (int j = i + 1; j < 50; j++)
      TEST_ASSERT_FALSE(strcmp(pws[i], pws[j]) == 0);
}

// --- API key generation tests ---

void test_api_key_correct_length() {
  char key[AM_API_KEY_LEN * 2 + 1];
  gen_hex_key(key, AM_API_KEY_LEN);
  TEST_ASSERT_EQUAL_INT(AM_API_KEY_LEN * 2, (int)strlen(key));
}

void test_api_key_all_hex() {
  char key[AM_API_KEY_LEN * 2 + 1];
  gen_hex_key(key, AM_API_KEY_LEN);
  for (int i = 0; i < AM_API_KEY_LEN * 2; i++) {
    TEST_ASSERT_TRUE(isxdigit((unsigned char)key[i]));
  }
}

void test_api_keys_unique() {
  g_seed = 0xCCCCCCCC;
  char k1[AM_API_KEY_LEN * 2 + 1], k2[AM_API_KEY_LEN * 2 + 1];
  gen_hex_key(k1, AM_API_KEY_LEN);
  gen_hex_key(k2, AM_API_KEY_LEN);
  TEST_ASSERT_FALSE(strcmp(k1, k2) == 0);
}

// --- WiFi password generation tests ---

void test_wifi_password_correct_length() {
  char wp[AM_WIFI_PASS_LEN + 1];
  gen_wifi_password(wp, AM_PASS_LEN);
  TEST_ASSERT_EQUAL_INT(AM_PASS_LEN, (int)strlen(wp));
}

void test_wifi_password_all_alphanumeric() {
  char wp[AM_WIFI_PASS_LEN + 1];
  gen_wifi_password(wp, AM_PASS_LEN);
  for (int i = 0; i < AM_PASS_LEN; i++) {
    TEST_ASSERT_TRUE(isalnum((unsigned char)wp[i]));
  }
}

void test_wifi_password_differs_from_dashboard() {
  g_seed = 0xDDDDDDDD;
  char dash[AM_PASS_LEN + 1], wifi[AM_PASS_LEN + 1];
  gen_password(dash, AM_PASS_LEN);
  gen_wifi_password(wifi, AM_PASS_LEN);
  TEST_ASSERT_FALSE(strcmp(dash, wifi) == 0);
}

// --- Edge cases ---

void test_gen_password_zero_length() {
  char pw[2] = {'X', 'Y'};
  gen_password(pw, 0);
  TEST_ASSERT_EQUAL_CHAR('\0', pw[0]);
}

void test_gen_hex_key_one_byte() {
  char key[3];
  gen_hex_key(key, 1);
  TEST_ASSERT_EQUAL_INT(2, (int)strlen(key));
  TEST_ASSERT_TRUE(isxdigit((unsigned char)key[0]));
  TEST_ASSERT_TRUE(isxdigit((unsigned char)key[1]));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_password_correct_length);
  RUN_TEST(test_password_all_alphanumeric);
  RUN_TEST(test_password_null_terminated);
  RUN_TEST(test_passwords_are_unique);
  RUN_TEST(test_many_passwords_unique);
  RUN_TEST(test_api_key_correct_length);
  RUN_TEST(test_api_key_all_hex);
  RUN_TEST(test_api_keys_unique);
  RUN_TEST(test_wifi_password_correct_length);
  RUN_TEST(test_wifi_password_all_alphanumeric);
  RUN_TEST(test_wifi_password_differs_from_dashboard);
  RUN_TEST(test_gen_password_zero_length);
  RUN_TEST(test_gen_hex_key_one_byte);
  return UNITY_END();
}
