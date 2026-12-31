#include <3ds.h>
#include <string.h>
#include "common.h"

static bool plugged = false;
static bool battery_charging = false;
static Ion::Battery::Charge battery_level = Ion::Battery::Charge::FULL;
static Ion::Battery::Percentage battery_percentage = {Ion::Battery::Percentage::k_unknown, false};
static time_t last_pull = 0;

static Handle ptmsysmHandle = 0;

static Result common_ptmsysmInit() {
  return srvGetServiceHandle(&ptmsysmHandle, "ptm:sysm");
}

static Result common_ptmsysmExit() {
  return svcCloseHandle(ptmsysmHandle);
}

Result Ion::Simulator::CommonDriver::common_ptmsysmSetInfoLedPattern(RGBLedPattern pattern) {
  if (ptmsysmHandle == 0)
    return -1;

  u32* ipc = getThreadCommandBuffer();
  ipc[0] = 0x8010640;
  memcpy(&ipc[1], &pattern, 0x64);
  Result ret = svcSendSyncRequest(ptmsysmHandle);
  if(ret < 0) return ret;
  return ipc[1];
}

void Ion::Simulator::CommonDriver::init() {
  common_ptmsysmInit();
}

void Ion::Simulator::CommonDriver::deinit() {
  common_ptmsysmExit();
}

bool Ion::Simulator::CommonDriver::isPlugged() {
  pullData();
  return plugged;
}

bool Ion::Simulator::CommonDriver::isCharging() {
  pullData();
  return battery_charging;
}

Ion::Battery::Charge Ion::Simulator::CommonDriver::getLevel() {
  pullData();
  return battery_level;
}

Ion::Battery::Percentage Ion::Simulator::CommonDriver::getPercentage() {
  pullData();
  return battery_percentage;
}

/* Only an installed application (.cia) can use this service: the Homebrew
 * Launcher doesn't give it to a .3dsx. It accepts few sessions and Luma3DS also
 * uses it, so don't keep it open. */
static bool readExactPercentage(u8 * percentage) {
  static int numberOfFailures = 0;
  constexpr int maxNumberOfFailures = 5;
  static bool hasSucceeded = false;
  static u8 lastPercentage = 0;
  if (!hasSucceeded && numberOfFailures >= maxNumberOfFailures) {
    return false; // Probably forbidden
  }
  // Don't wait if another process is using it
  srvSetBlockingPolicy(true);
  Result result = mcuHwcInit();
  srvSetBlockingPolicy(false);
  if (R_SUCCEEDED(result)) {
    u8 value = 0;
    result = MCUHWC_GetBatteryLevel(&value);
    mcuHwcExit();
    if (R_SUCCEEDED(result) && value <= 100) {
      lastPercentage = value;
      hasSucceeded = true;
    }
  }
  if (R_FAILED(result)) {
    numberOfFailures++;
  }
  *percentage = lastPercentage;
  return hasSucceeded;
}

static Ion::Battery::Percentage readPercentage(bool hasLevel, u8 level) {
  u8 exactPercentage = 0;
  if (readExactPercentage(&exactPercentage)) {
    return {static_cast<int8_t>(exactPercentage), true};
  }
  // The ranges of the levels, from https://www.3dbrew.org/wiki/PTM:GetBatteryLevel
  constexpr int8_t minimums[] = {0, 1, 6, 11, 31, 61};
  if (!hasLevel || level >= sizeof(minimums)) {
    return {Ion::Battery::Percentage::k_unknown, false};
  }
  return {minimums[level], false};
}

void Ion::Simulator::CommonDriver::pullData() {
  time_t current = time(NULL);
  
  if (difftime(current, last_pull) >= PULL_DELAY) {
    PTMU_GetAdapterState(&plugged);
    
    /* Never report an EMPTY battery: AppsContainer would wait in a loop until
     * the calculator is plugged, which freezes the application. The console
     * warns the user and turns itself off. */
    u8 bat_level = 0;
    bool has_level = R_SUCCEEDED(PTMU_GetBatteryLevel(&bat_level));
    battery_percentage = readPercentage(has_level, bat_level);
    if (!has_level) {
      bat_level = 5;
    }
    
    switch(bat_level) {
      case 5:
        battery_level = Ion::Battery::Charge::FULL;
        break;
      case 4:
      case 3:
        battery_level = Ion::Battery::Charge::SOMEWHERE_INBETWEEN;
        break;
      default:
        battery_level = Ion::Battery::Charge::LOW;
        break;
    }
    
    u8 bat_charging = 0;
    PTMU_GetBatteryChargeState(&bat_charging);
    battery_charging = (bool) bat_charging;
    last_pull = time(NULL);
  }
}

