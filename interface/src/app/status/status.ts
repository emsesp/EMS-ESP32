import type { IconName, StatusState } from 'components/ui';
import type { TranslationFunctions } from 'i18n/i18n-types';
import {
  APNetworkStatus,
  type APStatusType,
  type MqttStatusType,
  NTPSyncStatus,
  NetworkConnectionStatus,
  SystemStatusCodes
} from 'types';
import { formatNumber } from 'utils';

import { busConnectionStatus } from '../main/types';

type LL = TranslationFunctions;

export interface StatusInfo {
  state: StatusState;
  text: string;
}

export const formatDuration = (seconds: number, LL: LL) => {
  const days = Math.trunc(seconds / 86400);
  const hours = Math.trunc(seconds / 3600) % 24;
  const minutes = Math.trunc(seconds / 60) % 60;
  const parts: string[] = [];
  if (days) parts.push(LL.NUM_DAYS({ num: days }));
  if (hours) parts.push(LL.NUM_HOURS({ num: hours }));
  if (minutes) parts.push(LL.NUM_MINUTES({ num: minutes }));
  // seconds only while it is short, they change on every poll
  if (!days && !hours) parts.push(LL.NUM_SECONDS({ num: Math.trunc(seconds % 60) }));
  return parts.join(' ');
};

// values above 90 can only be Fahrenheit
export const formatTemperature = (temp: number, locale?: string) =>
  `${formatNumber(temp, locale)} °${temp > 90 ? 'F' : 'C'}`;

export const systemInfo = (status: number, LL: LL): StatusInfo => {
  if (status >= SystemStatusCodes.SYSTEM_STATUS_UPLOADING) {
    return { state: 'warn', text: LL.WAIT_FIRMWARE() };
  }
  switch (status) {
    case SystemStatusCodes.SYSTEM_STATUS_PENDING_UPLOAD:
      return { state: 'warn', text: LL.WAIT_FIRMWARE() };
    case SystemStatusCodes.SYSTEM_STATUS_ERROR_UPLOAD:
    case SystemStatusCodes.SYSTEM_STATUS_ERROR_NOT_OFFICIAL:
      return { state: 'err', text: LL.ERROR() };
    case SystemStatusCodes.SYSTEM_STATUS_PENDING_RESTART:
    case SystemStatusCodes.SYSTEM_STATUS_RESTART_REQUESTED:
      return { state: 'warn', text: LL.RESTARTING_PRE() };
    case SystemStatusCodes.SYSTEM_STATUS_INVALID_GPIO:
      return { state: 'err', text: LL.GPIO_INVALID() };
    default:
      return { state: 'ok', text: LL.STATUS_RUNNING() };
  }
};

export const busInfo = (
  bus_status: busConnectionStatus,
  bus_uptime: number,
  LL: LL
): StatusInfo => {
  switch (bus_status) {
    case busConnectionStatus.BUS_STATUS_CONNECTED:
      return {
        state: 'ok',
        text: `${LL.EMS_BUS_STATUS(LL.CONNECTED(0))} (${formatDuration(bus_uptime, LL)})`
      };
    case busConnectionStatus.BUS_STATUS_TX_ERRORS:
      return { state: 'warn', text: LL.EMS_BUS_STATUS(LL.TX_ISSUES()) };
    case busConnectionStatus.BUS_STATUS_OFFLINE:
      return { state: 'err', text: LL.EMS_BUS_STATUS(LL.DISCONNECTED(0)) };
    default:
      return { state: 'warn', text: LL.UNKNOWN() };
  }
};

export const isWiFi = (status: NetworkConnectionStatus) =>
  status === NetworkConnectionStatus.WIFI_STATUS_CONNECTED;

export const isEthernet = (status: NetworkConnectionStatus) =>
  status === NetworkConnectionStatus.ETHERNET_STATUS_CONNECTED;

export const networkIcon = (status: NetworkConnectionStatus): IconName =>
  isEthernet(status) ? 'lan' : 'wifi';

export const networkInfo = (status: NetworkConnectionStatus, LL: LL): StatusInfo => {
  switch (status) {
    case NetworkConnectionStatus.ETHERNET_STATUS_CONNECTED:
      return { state: 'ok', text: LL.CONNECTED_VIA('Ethernet') };
    case NetworkConnectionStatus.WIFI_STATUS_CONNECTED:
      return { state: 'ok', text: LL.CONNECTED_VIA('Wi-Fi') };
    case NetworkConnectionStatus.WIFI_STATUS_NO_SHIELD:
      return { state: 'off', text: LL.INACTIVE(1) };
    case NetworkConnectionStatus.WIFI_STATUS_IDLE:
      return { state: 'off', text: LL.IDLE() };
    case NetworkConnectionStatus.WIFI_STATUS_NO_SSID_AVAIL:
      return { state: 'warn', text: LL.NETWORK_NOT_FOUND() };
    case NetworkConnectionStatus.WIFI_STATUS_CONNECT_FAILED:
      return { state: 'err', text: LL.CONNECTION_FAILED() };
    case NetworkConnectionStatus.WIFI_STATUS_CONNECTION_LOST:
      return { state: 'err', text: LL.CONNECTION_LOST() };
    case NetworkConnectionStatus.WIFI_STATUS_DISCONNECTED:
      return { state: 'off', text: LL.DISCONNECTED(1) };
    default:
      return { state: 'warn', text: LL.UNKNOWN() };
  }
};

export const ntpInfo = (
  status: NTPSyncStatus,
  LL: LL,
  asStatus = false
): StatusInfo => {
  switch (status) {
    case NTPSyncStatus.NTP_DISABLED:
      return {
        state: 'off',
        text: asStatus ? LL.NOT_ENABLED(1) : LL.NOT_ENABLED(0)
      };
    case NTPSyncStatus.NTP_INACTIVE:
      return {
        state: 'err',
        text: LL.INACTIVE(0)
      };
    case NTPSyncStatus.NTP_ACTIVE:
      return {
        state: 'ok',
        text: LL.ACTIVE(0)
      };
    default:
      return { state: 'warn', text: LL.UNKNOWN() };
  }
};

export const mqttInfo = (
  { enabled, connected }: Pick<MqttStatusType, 'enabled' | 'connected'>,
  LL: LL,
  asStatus = false
): StatusInfo => {
  if (!enabled) {
    return { state: 'off', text: asStatus ? LL.NOT_ENABLED(1) : LL.NOT_ENABLED(0) };
  }
  return connected
    ? { state: 'ok', text: asStatus ? LL.CONNECTED_STATUS() : LL.CONNECTED(2) }
    : {
        state: 'err',
        text: asStatus ? LL.DISCONNECTED_STATUS() : LL.DISCONNECTED(2)
      };
};

export const apInfo = (
  status: APStatusType['status'],
  LL: LL,
  asStatus = false
): StatusInfo => {
  switch (status) {
    case APNetworkStatus.ACTIVE:
      return {
        state: 'ok',
        text: LL.ACTIVE(1)
      };
    case APNetworkStatus.INACTIVE:
      return {
        state: 'off',
        text: LL.INACTIVE(2)
      };
    case APNetworkStatus.LINGERING:
      return {
        state: 'warn',
        text: asStatus ? LL.AP_LINGERING(1) : LL.AP_LINGERING(0)
      };
    default:
      return { state: 'warn', text: LL.UNKNOWN() };
  }
};

export const formatResetReason = (reason: string, LL: LL): string => {
  switch (reason) {
    case 'Power on':
      return LL.RESET_REASON_POWER_ON();
    case 'Reset pin':
      return LL.RESET_REASON_EXT();
    case 'Software restart':
      return LL.RESET_REASON_SW();
    case 'Crash':
      return LL.RESET_REASON_CRASH();
    case 'Interrupt watchdog':
      return LL.RESET_REASON_INT_WDT();
    case 'Task watchdog':
      return LL.RESET_REASON_TASK_WDT();
    case 'Watchdog':
      return LL.RESET_REASON_WDT();
    case 'Deep sleep wake-up':
      return LL.RESET_REASON_DEEPSLEEP();
    case 'Brownout':
      return LL.RESET_REASON_BROWNOUT();
    case 'SDIO reset':
      return LL.RESET_REASON_SDIO();
    case 'USB reset':
      return LL.RESET_REASON_USB();
    case 'JTAG reset':
      return LL.RESET_REASON_JTAG();
    case 'Unknown':
      return LL.UNKNOWN();
    default:
      return reason;
  }
};

const CRASHES = ['Crash', 'Interrupt watchdog', 'Task watchdog', 'Watchdog'];

export const resetReasonState = (reason?: string): StatusState => {
  if (reason && CRASHES.includes(reason)) return 'err';
  return reason === 'Brownout' ? 'warn' : 'ok';
};

// avatar colours of the status tiles, by state
export const STATE_COLORS: Record<StatusState, string> = {
  ok: '#43a047',
  on: '#f4511e',
  warn: '#ef6c00',
  err: '#c62828',
  off: '#616161'
};
