#include "ble_hid_mouse.h"

#include <BLEHIDDevice.h>
#include <BLESecurity.h>

namespace {

const uint8_t PNP_VENDOR_ID_SOURCE_USB = 0x02;
const uint16_t PNP_VENDOR_ID = 0xe502;
const uint16_t PNP_PRODUCT_ID = 0xa111;
const uint16_t PNP_PRODUCT_VERSION = 0x0210;
const uint8_t HID_COUNTRY_NOT_LOCALIZED = 0x00;
const uint8_t HID_FLAG_NORMALLY_CONNECTABLE = 0x02;
const uint8_t NO_REPORT_ID = 0;
const uint8_t BATTERY_PERCENT = 100;

const uint8_t BOOT_MOUSE_REPORT_MAP[] = {
  USAGE_PAGE(1), 0x01,
  USAGE(1), 0x02,
  COLLECTION(1), 0x01,
  USAGE(1), 0x01,
  COLLECTION(1), 0x00,
  USAGE_PAGE(1), 0x09,
  USAGE_MINIMUM(1), 0x01,
  USAGE_MAXIMUM(1), 0x03,
  LOGICAL_MINIMUM(1), 0x00,
  LOGICAL_MAXIMUM(1), 0x01,
  REPORT_COUNT(1), 0x03,
  REPORT_SIZE(1), 0x01,
  HIDINPUT(1), 0x02,
  REPORT_COUNT(1), 0x01,
  REPORT_SIZE(1), 0x05,
  HIDINPUT(1), 0x01,
  USAGE_PAGE(1), 0x01,
  USAGE(1), 0x30,
  USAGE(1), 0x31,
  LOGICAL_MINIMUM(1), 0x81,
  LOGICAL_MAXIMUM(1), 0x7f,
  REPORT_SIZE(1), 0x08,
  REPORT_COUNT(1), 0x02,
  HIDINPUT(1), 0x06,
  END_COLLECTION(0),
  END_COLLECTION(0),
};

}

BleHidMouse::BleHidMouse(const char *name, const char *manufacturer) : name_(name), manufacturer_(manufacturer) {}

void BleHidMouse::begin() {
  BLEDevice::init(name_);
  BLESecurity::setCapability(ESP_IO_CAP_NONE);
  BLESecurity::setAuthenticationMode(true, false, true);

  server_ = BLEDevice::createServer();
  server_->advertiseOnDisconnect(true);

  BLEHIDDevice *hid = new BLEHIDDevice(server_);
  hid->manufacturer()->setValue(manufacturer_);
  hid->pnp(PNP_VENDOR_ID_SOURCE_USB, PNP_VENDOR_ID, PNP_PRODUCT_ID, PNP_PRODUCT_VERSION);
  hid->hidInfo(HID_COUNTRY_NOT_LOCALIZED, HID_FLAG_NORMALLY_CONNECTABLE);
  hid->reportMap((uint8_t *)BOOT_MOUSE_REPORT_MAP, sizeof(BOOT_MOUSE_REPORT_MAP));
  inputReport_ = hid->inputReport(NO_REPORT_ID);
  hid->setBatteryLevel(BATTERY_PERCENT);
  hid->startServices();

  BLEAdvertising *advertising = BLEDevice::getAdvertising();
  advertising->setAppearance(HID_MOUSE);
  advertising->addServiceUUID(hid->hidService()->getUUID());
  BLEDevice::startAdvertising();
}

bool BleHidMouse::isConnected() {
  return server_->getConnectedCount() > 0;
}

void BleHidMouse::move(int8_t dx, int8_t dy) {
  uint8_t report[] = {0, (uint8_t)dx, (uint8_t)dy};
  inputReport_->setValue(report, sizeof(report));
  inputReport_->notify();
}
