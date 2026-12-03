#pragma once

#include <Arduino.h>
#include <soc/io_mux_reg.h>

inline void useUsbPortForPowerOnly() {
  pinMode(USB_INT_PHY0_DP_GPIO_NUM, INPUT_PULLDOWN);
  pinMode(USB_INT_PHY0_DM_GPIO_NUM, INPUT_PULLDOWN);
}
