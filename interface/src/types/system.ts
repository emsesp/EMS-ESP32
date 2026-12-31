import type { busConnectionStatus } from 'app/main/types';

import type { NetworkConnectionStatus } from './network';

// match SYSTEM_STATUS in System.h
export enum SystemStatusCodes {
  SYSTEM_STATUS_NORMAL = 0,
  SYSTEM_STATUS_PENDING_UPLOAD = 1,
  SYSTEM_STATUS_UPLOADING = 100,
  SYSTEM_STATUS_ERROR_UPLOAD = 3,
  SYSTEM_STATUS_PENDING_RESTART = 4,
  SYSTEM_STATUS_RESTART_REQUESTED = 5,
  SYSTEM_STATUS_INVALID_GPIO = 6,
  SYSTEM_STATUS_ERROR_NOT_OFFICIAL = 7
}

export interface LogLastMessage {
  age: number;
  text: string;
}

export interface SystemStatus {
  emsesp_version: string;
  bus_status: busConnectionStatus;
  uptime: number;
  bus_uptime: number;
  num_devices: number;
  num_sensors: number;
  num_analogs: number;
  ntp_status: number;
  ntp_time?: string;
  mqtt_status: boolean;
  coredump?: string; // summary of the dump the last crash left
  ap_status: boolean;
  network_status: NetworkConnectionStatus;
  wifi_rssi: number;
  network_ip?: string; // only when connected over WiFi or Ethernet
  mqtt_host?: string; // only when MQTT is enabled
  mqtt_port?: number;
  log_errors?: number; // since boot, counted while the log level shows them
  log_warnings?: number;
  // newest error / warning since boot, also when it has left the log buffer; age in seconds
  log_last_error?: LogLastMessage;
  log_last_warning?: LogLastMessage;
  reset_reason?: string; // why the board last restarted, English text; not in older firmware
  bus_id?: number; // EMS bus ID of EMS-ESP; not in older firmware
  tx_mode?: number; // 0 off (or Tx paused), 1 EMS, 2 EMS+, 3 HT3, 4 hardware, 5 auto; not in older firmware
  build_flags: string;
  esp_platform: string;
  max_alloc_heap: number;
  heap_size?: number; // total heap in KB, not in older firmware
  cpu_type: string;
  cpu_rev: number;
  cpu_cores: number;
  cpu_freq_mhz: number;
  free_heap: number;
  arduino_version: string;
  sdk_version: string;
  partition: string;
  official_build?: boolean;
  flash_chip_size: number;
  flash_chip_speed: number;
  app_used: number;
  app_free: number;
  fs_used: number;
  fs_free: number;
  free_mem: number;
  psram: boolean;
  psram_size?: number;
  free_psram?: number;
  free_caps: number;
  model: string;
  board: string; // from eFuse, if set (BBQKees board ID)
  board_profile?: string; // active settings board profile (e.g. E32V2_2, CUSTOM)
  // missing when the firmware has no key to check gateway certificates with
  gateway_status?: 'verified' | 'unregistered' | 'unverified';
  gateway_model?: string; // from the certificate, empty if there is none
  gateway_mac?: string; // factory MAC, the one a certificate is made for
  recovery_version?: string;
  recovery_official?: boolean; // only when a recovery app is installed
  has_partition: boolean;
  partitions: {
    partition: string;
    version: string;
    size: number;
    install_date?: string;
  }[];
  status: number; // System Status Codes which matches SYSTEM_STATUS in System.h
  developer_mode: boolean;
  disable_reset: boolean;
  languages: string[]; // supported entity languages, depends on the build
  feature_price?: boolean; // false when built with NO_EMSESP_FEATURE_PRICE
  feature_mail?: boolean; // false when built with NO_EMSESP_FEATURE_MAIL
  feature_modbus?: boolean; // false when built with NO_EMSESP_FEATURE_MODBUS
  temperature?: number;
}

export enum LogLevel {
  ERROR = 3,
  WARNING = 4,
  NOTICE = 5,
  INFO = 6,
  DEBUG = 7,
  TRACE = 8,
  ALL = 9
}

export interface LogEntry {
  t: string;
  l: LogLevel;
  i: number;
  n: string;
  m: string;
}

export interface LogSettings {
  level: number;
  max_messages: number;
  compact: boolean;
  psram: boolean;
  developer_mode: boolean;
}

export interface ConsoleOutput {
  output: string;
  truncated?: boolean;
}
