// test_hal_expansion.cpp — Tests for I2C, SPI, UART HAL stubs.

#include <string.h>

#include "unity.h"
#include "core/HardwareAbstraction.h"

void setUp() {}
void tearDown() {}

// ── I2C HAL ──────────────────────────────────────────────────────────────────

static void test_i2c_init() {
  StubI2cHal i2c;
  TEST_ASSERT_FALSE(i2c.isInitialized());
  TEST_ASSERT_TRUE(i2c.init(21, 22, 400000));
  TEST_ASSERT_TRUE(i2c.isInitialized());
}

static void test_i2c_init_fail() {
  StubI2cHal i2c;
  i2c.setFailInit(true);
  TEST_ASSERT_FALSE(i2c.init(21, 22, 400000));
  TEST_ASSERT_FALSE(i2c.isInitialized());
}

static void test_i2c_deinit() {
  StubI2cHal i2c;
  i2c.init(21, 22, 400000);
  i2c.deinit();
  TEST_ASSERT_FALSE(i2c.isInitialized());
}

static void test_i2c_write() {
  StubI2cHal i2c;
  i2c.init(21, 22, 400000);
  uint8_t data[] = {0x01, 0x02};
  TEST_ASSERT_TRUE(i2c.write(0x48, data, 2));
  TEST_ASSERT_EQUAL(0x48, i2c.lastAddr());
  TEST_ASSERT_EQUAL(2, (int)i2c.lastLen());
}

static void test_i2c_write_fail() {
  StubI2cHal i2c;
  i2c.init(21, 22, 400000);
  i2c.setFailWrite(true);
  uint8_t data[] = {0x01};
  TEST_ASSERT_FALSE(i2c.write(0x48, data, 1));
}

static void test_i2c_read() {
  StubI2cHal i2c;
  i2c.init(21, 22, 400000);
  i2c.setReadByte(0xAB);
  uint8_t data[2] = {};
  TEST_ASSERT_TRUE(i2c.read(0x48, data, 2));
  TEST_ASSERT_EQUAL(0xAB, data[0]);
  TEST_ASSERT_EQUAL(0xAB, data[1]);
}

static void test_i2c_register_ops() {
  StubI2cHal i2c;
  i2c.init(21, 22, 400000);
  i2c.setReadByte(0x55);
  TEST_ASSERT_TRUE(i2c.writeRegister(0x48, 0x10, 0xFF));
  TEST_ASSERT_EQUAL(0x10, i2c.lastReg());
  TEST_ASSERT_EQUAL(0xFF, i2c.lastRegValue());
  uint8_t val = 0;
  TEST_ASSERT_TRUE(i2c.readRegister(0x48, 0x10, &val));
  TEST_ASSERT_EQUAL(0x55, val);
}

static void test_i2c_scan() {
  StubI2cHal i2c;
  i2c.init(21, 22, 400000);
  i2c.addScanDevice(0x48);
  i2c.addScanDevice(0x68);
  uint8_t found[8] = {};
  size_t n = i2c.scan(found, 8);
  TEST_ASSERT_EQUAL(2, (int)n);
  TEST_ASSERT_EQUAL(0x48, found[0]);
  TEST_ASSERT_EQUAL(0x68, found[1]);
}

// ── SPI HAL ──────────────────────────────────────────────────────────────────

static void test_spi_init() {
  StubSpiHal spi;
  TEST_ASSERT_FALSE(spi.isInitialized());
  TEST_ASSERT_TRUE(spi.init(23, 19, 18, 1000000));
  TEST_ASSERT_TRUE(spi.isInitialized());
}

static void test_spi_init_fail() {
  StubSpiHal spi;
  spi.setFailInit(true);
  TEST_ASSERT_FALSE(spi.init(23, 19, 18, 1000000));
}

static void test_spi_deinit() {
  StubSpiHal spi;
  spi.init(23, 19, 18, 1000000);
  spi.deinit();
  TEST_ASSERT_FALSE(spi.isInitialized());
}

static void test_spi_transfer() {
  StubSpiHal spi;
  spi.init(23, 19, 18, 1000000);
  spi.setReadByte(0xAA);
  uint8_t tx[] = {0x01, 0x02};
  uint8_t rx[2] = {};
  TEST_ASSERT_TRUE(spi.transfer(tx, rx, 2));
  TEST_ASSERT_EQUAL(0xAA, rx[0]);
  TEST_ASSERT_EQUAL(1, (int)spi.transferCount());
}

static void test_spi_write() {
  StubSpiHal spi;
  spi.init(23, 19, 18, 1000000);
  uint8_t data[] = {0x01, 0x02, 0x03};
  TEST_ASSERT_TRUE(spi.write(data, 3));
  TEST_ASSERT_EQUAL(3, (int)spi.lastWriteLen());
}

static void test_spi_select_deselect() {
  StubSpiHal spi;
  spi.init(23, 19, 18, 1000000);
  TEST_ASSERT_TRUE(spi.selectDevice(5));
  TEST_ASSERT_TRUE(spi.isSelected());
  TEST_ASSERT_EQUAL(5, spi.selectedCs());
  spi.deselectDevice();
  TEST_ASSERT_FALSE(spi.isSelected());
}

// ── UART HAL ─────────────────────────────────────────────────────────────────

static void test_uart_init() {
  StubUartHal uart;
  TEST_ASSERT_FALSE(uart.isInitialized());
  TEST_ASSERT_TRUE(uart.init(1, 3, 115200));
  TEST_ASSERT_TRUE(uart.isInitialized());
}

static void test_uart_init_fail() {
  StubUartHal uart;
  uart.setFailInit(true);
  TEST_ASSERT_FALSE(uart.init(1, 3, 115200));
}

static void test_uart_write() {
  StubUartHal uart;
  uart.init(1, 3, 115200);
  uint8_t data[] = "Hello";
  size_t written = uart.write(data, 5);
  TEST_ASSERT_EQUAL(5, (int)written);
  TEST_ASSERT_EQUAL(5, (int)uart.txCount());
}

static void test_uart_read_from_rx_buffer() {
  StubUartHal uart;
  uart.init(1, 3, 115200);
  uint8_t inject[] = {0xAA, 0xBB, 0xCC};
  uart.injectRx(inject, 3);
  TEST_ASSERT_EQUAL(3, (int)uart.available());
  uint8_t buf[4] = {};
  size_t n = uart.read(buf, 4);
  TEST_ASSERT_EQUAL(3, (int)n);
  TEST_ASSERT_EQUAL(0xAA, buf[0]);
  TEST_ASSERT_EQUAL(0xBB, buf[1]);
  TEST_ASSERT_EQUAL(0xCC, buf[2]);
  TEST_ASSERT_EQUAL(0, (int)uart.available());
}

static void test_uart_partial_read() {
  StubUartHal uart;
  uart.init(1, 3, 115200);
  uint8_t inject[] = {1, 2, 3, 4, 5};
  uart.injectRx(inject, 5);
  uint8_t buf[3] = {};
  size_t n = uart.read(buf, 3);
  TEST_ASSERT_EQUAL(3, (int)n);
  TEST_ASSERT_EQUAL(2, (int)uart.available());
  uint8_t rest[2] = {};
  n = uart.read(rest, 2);
  TEST_ASSERT_EQUAL(2, (int)n);
  TEST_ASSERT_EQUAL(4, rest[0]);
  TEST_ASSERT_EQUAL(5, rest[1]);
}

static void test_uart_flush() {
  StubUartHal uart;
  uart.init(1, 3, 115200);
  uint8_t data[] = "Test";
  uart.write(data, 4);
  uart.flush();
  TEST_ASSERT_EQUAL(0, (int)uart.txCount());
}

static void test_uart_deinit() {
  StubUartHal uart;
  uart.init(1, 3, 115200);
  uart.deinit();
  TEST_ASSERT_FALSE(uart.isInitialized());
}

int main() {
  UNITY_BEGIN();
  // I2C
  RUN_TEST(test_i2c_init);
  RUN_TEST(test_i2c_init_fail);
  RUN_TEST(test_i2c_deinit);
  RUN_TEST(test_i2c_write);
  RUN_TEST(test_i2c_write_fail);
  RUN_TEST(test_i2c_read);
  RUN_TEST(test_i2c_register_ops);
  RUN_TEST(test_i2c_scan);
  // SPI
  RUN_TEST(test_spi_init);
  RUN_TEST(test_spi_init_fail);
  RUN_TEST(test_spi_deinit);
  RUN_TEST(test_spi_transfer);
  RUN_TEST(test_spi_write);
  RUN_TEST(test_spi_select_deselect);
  // UART
  RUN_TEST(test_uart_init);
  RUN_TEST(test_uart_init_fail);
  RUN_TEST(test_uart_write);
  RUN_TEST(test_uart_read_from_rx_buffer);
  RUN_TEST(test_uart_partial_read);
  RUN_TEST(test_uart_flush);
  RUN_TEST(test_uart_deinit);
  return UNITY_END();
}
