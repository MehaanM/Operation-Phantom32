// test_module_descriptor.cpp — Tests for ModuleDescriptor (Module SDK).

#include <stdio.h>
#include <string.h>

#include "unity.h"
#include "core/ModuleDescriptor.h"

void setUp() {}
void tearDown() {}

// ── PermissionSet ────────────────────────────────────────────────────────────

static void test_permission_grant_and_check() {
  PermissionSet ps;
  TEST_ASSERT_TRUE(ps.empty());
  ps.grant(ModulePermission::NETWORK);
  TEST_ASSERT_TRUE(ps.has(ModulePermission::NETWORK));
  TEST_ASSERT_FALSE(ps.has(ModulePermission::BLE));
  TEST_ASSERT_EQUAL(1, (int)ps.count());
}

static void test_permission_revoke() {
  PermissionSet ps;
  ps.grant(ModulePermission::NETWORK);
  ps.grant(ModulePermission::GPIO);
  ps.revoke(ModulePermission::NETWORK);
  TEST_ASSERT_FALSE(ps.has(ModulePermission::NETWORK));
  TEST_ASSERT_TRUE(ps.has(ModulePermission::GPIO));
  TEST_ASSERT_EQUAL(1, (int)ps.count());
}

static void test_permission_multiple() {
  PermissionSet ps;
  ps.grant(ModulePermission::NETWORK);
  ps.grant(ModulePermission::BLE);
  ps.grant(ModulePermission::STORAGE);
  TEST_ASSERT_EQUAL(3, (int)ps.count());
  TEST_ASSERT_FALSE(ps.empty());
}

static void test_permission_all_types() {
  PermissionSet ps;
  ps.grant(ModulePermission::NETWORK);
  ps.grant(ModulePermission::STORAGE);
  ps.grant(ModulePermission::GPIO);
  ps.grant(ModulePermission::BLE);
  ps.grant(ModulePermission::DISPLAY);
  ps.grant(ModulePermission::I2C);
  ps.grant(ModulePermission::SPI);
  ps.grant(ModulePermission::UART);
  TEST_ASSERT_EQUAL(8, (int)ps.count());
}

// ── HardwareRequirements ─────────────────────────────────────────────────────

static void test_hw_requirements_defaults() {
  HardwareRequirements hw;
  TEST_ASSERT_FALSE(hw.requiresWifi);
  TEST_ASSERT_FALSE(hw.requiresBle);
  TEST_ASSERT_EQUAL(0, (int)hw.gpioPinCount);
}

static void test_hw_add_gpio_pins() {
  HardwareRequirements hw;
  TEST_ASSERT_TRUE(hw.addGpioPin(2));
  TEST_ASSERT_TRUE(hw.addGpioPin(4));
  TEST_ASSERT_EQUAL(2, (int)hw.gpioPinCount);
  TEST_ASSERT_EQUAL(2, hw.gpioPins[0]);
  TEST_ASSERT_EQUAL(4, hw.gpioPins[1]);
}

static void test_hw_gpio_overflow() {
  HardwareRequirements hw;
  for (size_t i = 0; i < MD_MAX_GPIO_PINS; ++i)
    TEST_ASSERT_TRUE(hw.addGpioPin((uint8_t)i));
  TEST_ASSERT_FALSE(hw.addGpioPin(99));
}

// ── MemoryBudget ─────────────────────────────────────────────────────────────

static void test_memory_budget_within() {
  MemoryBudget mb;
  mb.maxHeapBytes = 8192;
  TEST_ASSERT_TRUE(mb.isWithinBudget(4000));
  TEST_ASSERT_TRUE(mb.isWithinBudget(8192));
}

static void test_memory_budget_exceeded() {
  MemoryBudget mb;
  mb.maxHeapBytes = 8192;
  TEST_ASSERT_FALSE(mb.isWithinBudget(8193));
}

static void test_memory_budget_zero_unlimited() {
  MemoryBudget mb;
  mb.maxHeapBytes = 0;
  TEST_ASSERT_TRUE(mb.isWithinBudget(999999));
}

// ── ConfigSchema ─────────────────────────────────────────────────────────────

static void test_config_add_int() {
  ConfigSchema cs;
  TEST_ASSERT_TRUE(cs.addInt("channel", "WiFi channel", 6, 1, 13));
  TEST_ASSERT_EQUAL(1, (int)cs.count);
  const ConfigField *f = cs.find("channel");
  TEST_ASSERT_NOT_NULL(f);
  TEST_ASSERT_EQUAL(ConfigFieldType::INT, f->type);
  TEST_ASSERT_EQUAL(6, f->intDefault);
  TEST_ASSERT_EQUAL(1, f->intMin);
  TEST_ASSERT_EQUAL(13, f->intMax);
}

static void test_config_add_bool() {
  ConfigSchema cs;
  TEST_ASSERT_TRUE(cs.addBool("verbose", "Enable verbose logging", false));
  const ConfigField *f = cs.find("verbose");
  TEST_ASSERT_NOT_NULL(f);
  TEST_ASSERT_EQUAL(ConfigFieldType::BOOL, f->type);
  TEST_ASSERT_FALSE(f->boolDefault);
}

static void test_config_validate_int_in_range() {
  ConfigSchema cs;
  cs.addInt("power", "TX power", 10, 0, 20);
  TEST_ASSERT_TRUE(cs.validateInt("power", 10));
  TEST_ASSERT_TRUE(cs.validateInt("power", 0));
  TEST_ASSERT_TRUE(cs.validateInt("power", 20));
}

static void test_config_validate_int_out_of_range() {
  ConfigSchema cs;
  cs.addInt("power", "TX power", 10, 0, 20);
  TEST_ASSERT_FALSE(cs.validateInt("power", -1));
  TEST_ASSERT_FALSE(cs.validateInt("power", 21));
}

static void test_config_find_nonexistent() {
  ConfigSchema cs;
  TEST_ASSERT_NULL(cs.find("nope"));
}

static void test_config_find_null() {
  ConfigSchema cs;
  TEST_ASSERT_NULL(cs.find(nullptr));
}

static void test_config_add_null_name() {
  ConfigSchema cs;
  TEST_ASSERT_FALSE(cs.addInt(nullptr, "desc", 0, 0, 10));
}

static void test_config_max_fields() {
  ConfigSchema cs;
  char name[16];
  for (size_t i = 0; i < MD_MAX_CONFIG_FIELDS; ++i) {
    snprintf(name, sizeof(name), "f%zu", i);
    TEST_ASSERT_TRUE(cs.addInt(name, nullptr, 0, 0, 100));
  }
  TEST_ASSERT_FALSE(cs.addInt("overflow", nullptr, 0, 0, 100));
}

// ── ErrorDomain ──────────────────────────────────────────────────────────────

static void test_error_domain_add_and_lookup() {
  ErrorDomain ed;
  strncpy(ed.domain, "wifi_scanner", MD_NAME_LEN - 1);
  TEST_ASSERT_TRUE(ed.addCode(100, "SCAN_TIMEOUT", "WiFi scan timed out"));
  TEST_ASSERT_TRUE(ed.addCode(101, "NO_AP", "No access points found"));
  const ErrorCodeEntry *e = ed.lookup(100);
  TEST_ASSERT_NOT_NULL(e);
  TEST_ASSERT_EQUAL_STRING("SCAN_TIMEOUT", e->name);
}

static void test_error_domain_duplicate_code() {
  ErrorDomain ed;
  ed.addCode(100, "ERR1", "First");
  TEST_ASSERT_FALSE(ed.addCode(100, "ERR2", "Duplicate code"));
}

static void test_error_domain_lookup_missing() {
  ErrorDomain ed;
  ed.addCode(100, "ERR1", "msg");
  TEST_ASSERT_NULL(ed.lookup(999));
}

// ── ModuleDescriptor ─────────────────────────────────────────────────────────

static void test_descriptor_export_json() {
  ModuleDescriptor d;
  strncpy(d.name, "wifi_scan", MD_NAME_LEN - 1);
  d.versionMajor = 1;
  d.versionMinor = 2;
  d.versionPatch = 3;
  d.hardware.requiresWifi = true;
  d.permissions.grant(ModulePermission::NETWORK);
  d.config.addInt("ch", "Channel", 6, 1, 13);

  char buf[512];
  size_t len = d.exportJson(buf, sizeof(buf));
  TEST_ASSERT_TRUE(len > 0);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"wifi_scan\""));
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"1.2.3\""));
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"wifi\":true"));
}

static void test_descriptor_export_null_buffer() {
  ModuleDescriptor d;
  TEST_ASSERT_EQUAL(0, (int)d.exportJson(nullptr, 100));
}

// ── Templates ────────────────────────────────────────────────────────────────

static void test_network_template() {
  ModuleDescriptor d = makeNetworkModuleTemplate("my_scan");
  TEST_ASSERT_EQUAL_STRING("my_scan", d.name);
  TEST_ASSERT_TRUE(d.hardware.requiresWifi);
  TEST_ASSERT_TRUE(d.permissions.has(ModulePermission::NETWORK));
  TEST_ASSERT_EQUAL(4096, (int)d.memory.stackBytes);
}

static void test_ble_template() {
  ModuleDescriptor d = makeBleModuleTemplate("ble_tool");
  TEST_ASSERT_TRUE(d.hardware.requiresBle);
  TEST_ASSERT_TRUE(d.permissions.has(ModulePermission::BLE));
}

static void test_display_template() {
  ModuleDescriptor d = makeDisplayModuleTemplate("oled_view");
  TEST_ASSERT_TRUE(d.hardware.requiresDisplay);
  TEST_ASSERT_TRUE(d.permissions.has(ModulePermission::DISPLAY));
  TEST_ASSERT_EQUAL(8192, (int)d.memory.stackBytes);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_permission_grant_and_check);
  RUN_TEST(test_permission_revoke);
  RUN_TEST(test_permission_multiple);
  RUN_TEST(test_permission_all_types);
  RUN_TEST(test_hw_requirements_defaults);
  RUN_TEST(test_hw_add_gpio_pins);
  RUN_TEST(test_hw_gpio_overflow);
  RUN_TEST(test_memory_budget_within);
  RUN_TEST(test_memory_budget_exceeded);
  RUN_TEST(test_memory_budget_zero_unlimited);
  RUN_TEST(test_config_add_int);
  RUN_TEST(test_config_add_bool);
  RUN_TEST(test_config_validate_int_in_range);
  RUN_TEST(test_config_validate_int_out_of_range);
  RUN_TEST(test_config_find_nonexistent);
  RUN_TEST(test_config_find_null);
  RUN_TEST(test_config_add_null_name);
  RUN_TEST(test_config_max_fields);
  RUN_TEST(test_error_domain_add_and_lookup);
  RUN_TEST(test_error_domain_duplicate_code);
  RUN_TEST(test_error_domain_lookup_missing);
  RUN_TEST(test_descriptor_export_json);
  RUN_TEST(test_descriptor_export_null_buffer);
  RUN_TEST(test_network_template);
  RUN_TEST(test_ble_template);
  RUN_TEST(test_display_template);
  return UNITY_END();
}
