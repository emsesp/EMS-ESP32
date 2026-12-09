import type { BaseTranslation } from '../i18n-types';

const en: BaseTranslation = {
  LANGUAGE: 'Language',
  RETRY: 'Retry',
  IS_REQUIRED: '{0} Is Required',
  SIGN_IN: 'Sign in',
  SIGN_IN_SUBTITLE: 'Gateway for EMS heating systems',
  SIGN_OUT: 'Sign Out',
  USERNAME: '{{Username|Username|Username}}', // plural arity for PL case forms (baseLocale=en)
  PASSWORD: 'Password',
  APPLICATION_SETTINGS: 'Application Settings',
  AP_SETTINGS: 'Access Point Settings',
  NETWORK_SETTINGS: 'Network Settings',
  NTP_SETTINGS: 'NTP Settings',
  MQTT_SETTINGS: 'MQTT Settings',
  EMS_BUS_SETTINGS: 'EMS Bus Settings',
  HELP: 'Help',
  LOGGED_IN: 'Logged in as {name}',
  IDLE_LOGOUT: 'Signed out due to inactivity',
  IDLE_TIMEOUT: 'Sign out when idle',
  PLEASE_SIGNIN: 'Please sign in to continue',
  UPLOAD_SUCCESSFUL: 'Upload Successful',
  DOWNLOAD_SUCCESSFUL: 'Download Successful',
  INVALID_LOGIN: 'Incorrect Username or Password',
  NETWORK: '{{Network|Network|Network}}', // plural arity for PL case forms (baseLocale=en)
  SECURITY: '{{Security|Security|Security}}', // plural arity for PL case forms (baseLocale=en)
  ONOFF_CAP: 'ON/OFF',
  ONOFF: 'on/off',
  TYPE: '{{Type|Type|Type}}', // plural arity for PL case forms (baseLocale=en)
  ENTITIES: 'entit{{y|ies}}', // plural arity for PL case forms (baseLocale=en)
  EXPORT: 'Export',
  FAVORITES: 'Favorites',
  CLIENT_ID: 'Client ID',
  DEVICE_ID: 'Device ID',
  PRODUCT_ID: 'Product ID',
  ENTITY_ID: 'Entity ID',
  SENSOR_ID: 'Sensor ID',
  TYPE_ID: 'Type ID',
  DEVICE: 'Device',
  BRAND: 'Brand',
  VERSION: 'Version',
  ENTITY_NAME: '{{Entity Name|Entity Name|Entity Name}}', // plural arity for PL case forms (baseLocale=en)
  VALUE: 'Value',
  DEVICES: 'Devices',
  SENSORS: 'Sensors',
  AUTOMATION: 'Automation',
  CONNECTIVITY: 'Connectivity',
  MAINTENANCE: 'Maintenance',
  CHANGE_VALUE: 'Change Value',
  CANCEL: 'Cancel',
  REMOVE_ALL: 'Remove All',
  APPLY_CHANGES: 'Apply Changes ({0})',
  UPDATE: 'Update',
  REMOVE: 'Remove',
  RESET: 'Reset',
  PROBLEM_UPDATING: 'Problem Updating',
  PROBLEM_LOADING: 'Problem Loading',
  ANALOG_SENSORS: 'Analog Sensors',
  SETTINGS: '{{Settings|Settings|Settings}}', // plural arity for PL case forms (baseLocale=en)
  SETTINGS_UPDATED: 'Settings Updated',
  NAME_UPDATED: 'Name Updated',
  SENSOR_UPDATED: 'Sensor Updated',
  ANALOG_SENSOR_UPDATED: 'Analog Sensor Updated',
  OFFSET: 'Offset',
  FACTOR: 'Factor',
  FREQ: 'Frequency',
  DUTY_CYCLE: 'Duty Cycle',
  UNIT: 'UoM',
  STARTVALUE: 'Start Value',
  EDIT: 'Edit',
  TEMP_SENSORS: 'Temperature Sensors',
  WRITE_CMD_SENT: 'Write Command Sent',
  EMS_BUS_WARNING:
    'EMS bus disconnected. If this warning still persists after a few seconds please check settings and board profile',
  CONNECTED: '{{Connected|Connected|Connected}}', // plural arity for PL case forms (baseLocale=en)
  TX_ISSUES: 'Tx issues - check Tx mode',
  DISCONNECTED: '{{Disconnected|Disconnected|Disconnected}}',
  EMS_BUS_STATUS: 'EMS {0}',
  DATA_TRAFFIC: 'Data Traffic',
  EMS_DEVICE: 'EMS Device',
  SUCCESS: 'SUCCESS',
  FAIL: 'FAIL',
  QUALITY: 'QUALITY',
  STATUS_NAMES: [
    'EMS Telegrams Received (Rx)',
    'EMS Reads (Tx)',
    'EMS Writes (Tx)',
    'Temperature Sensor Reads',
    'Analog Sensor Reads',
    'MQTT Publishes',
    'API Calls',
    'Syslog Messages'
  ],
  NUM_DAYS: '{num} day{{s}}',
  NUM_SECONDS: '{num} second{{s}}',
  NUM_HOURS: '{num} hour{{s}}',
  NUM_MINUTES: '{num} minute{{s}}',
  APPLICATION: 'Application',
  CUSTOMIZATIONS: 'Customizations',
  APPLICATION_RESTARTING: 'EMS-ESP Is Restarting',
  BOARD_PROFILE: 'Board Profile',
  CUSTOM: 'Custom',
  GPIO_OF: '{0} GPIO',
  BUTTON: '{{Button|Button|Button}}',
  TEMPERATURE: '{{Temperature|Temperature|Temperature}}',
  PHY_TYPE: 'Eth PHY Type',
  DISABLED: '{{disabled|disabled|disabled}}', // plural arity for PL case forms (baseLocale=en)
  TX_MODE: 'EMS Tx Mode',
  EMS_BUS: 'EMS Bus',
  EMS_BUS_ID: 'EMS Bus ID',
  HARDWARE: 'Hardware',
  LANGUAGE_ENTITIES: 'Language (for Device Entities)',
  HIDE_LED: 'Hide LED',
  ENABLE_TELNET: 'Enable Telnet Console',
  ENABLE_ANALOG: 'Enable Analog Sensors',
  CONVERT_FAHRENHEIT: 'Convert temperature values to Fahrenheit',
  READONLY: 'Enable read-only mode (blocks all outgoing EMS Tx write commands)',
  WRITE_PROTECTION: 'Protect the EMS devices from repeated and frequent writes',
  WRITE_LIMIT: 'Max #writes per minute (0 = no limit)',
  WRITE_LIMIT_REFUSE:
    'Refuse writes over the limit (otherwise only a warning is logged)',
  UNDERCLOCK_CPU: 'Underclock CPU Speed',
  REMOTE_TIMEOUT: 'Remote Timeout',
  REMOTE_TIMEOUT_EN: 'Disable remote on missing room temperature',
  HEATINGOFF: 'Start boiler with forced heating off',
  MIN_DURATION: 'Wait Time',
  ENABLE_SHOWER_TIMER: 'Enable Shower Timer',
  ENABLE_SHOWER_ALERT: 'Enable Shower Alert',
  TRIGGER_TIME: 'Trigger Time',
  COLD_SHOT_DURATION: 'Cold Shot Duration',
  FORMATTING_OPTIONS: 'Formatting Options',
  BOOLEAN_FORMAT_DASHBOARD: 'Boolean Format Web',
  BOOLEAN_FORMAT_API: 'Boolean Format API/MQTT',
  ENUM_FORMAT: 'Enum Format API/MQTT',
  INDEX: 'Index',
  ENABLE_PARASITE: 'Enable 1-Wire Parasite Power',
  LOG_HEX: 'Log EMS telegrams in hexadecimal',
  ENABLE_SYSLOG: 'Enable Syslog',
  LOG_LEVEL: 'Log Level',
  MARK_INTERVAL: 'Mark Interval',
  SECONDS: 'seconds',
  MINUTES: 'minutes',
  HOURS: 'hours',
  RESTART: 'Restart',
  RESTART_TEXT:
    '{{EMS-ESP needs to be restarted to apply changed system settings|EMS-ESP needs to be restarted to apply changed system settings|EMS-ESP needs to be restarted to apply changed system settings}}', // plural arity for PL case forms (baseLocale=en)
  RESTART_CONFIRM: 'Are you sure you want to restart EMS-ESP?',
  COMMAND: '{{Command|Command|Command}}', // plural arity for PL case forms (baseLocale=en)
  CUSTOMIZATIONS_RESTART: 'All customizations have been removed. Restarting…',
  CUSTOMIZATIONS_FULL: 'Selected entities exceeded limit. Please save in batches',
  CUSTOMIZATIONS_SAVED: 'Customizations Updated',
  CUSTOMIZATIONS_HELP_1: 'Select a device and customize the entities options',
  CUSTOMIZATIONS_HELP_2: 'mark as favorite',
  CUSTOMIZATIONS_HELP_3: 'disable write action',
  CUSTOMIZATIONS_HELP_4: 'exclude from MQTT and API',
  CUSTOMIZATIONS_HELP_5: 'hide from devices',
  CUSTOMIZATIONS_HELP_6: 'remove from memory',
  SELECT_DEVICE: 'Select a Device',
  MODIFIED: 'Modified',
  RESET_SELECTED: 'Reset Selected',
  OPTIONS: 'Options',
  NAME: '{{Name|Name|Name}}', // plural arity for PL case forms (baseLocale=en)
  CUSTOMIZATIONS_RESET: 'Are you sure you want remove all the customizations?',
  SYSTEM_INFORMATION: '{{System Information|System Information|System Information}}', // plural arity for PL case forms (baseLocale=en)
  HELP_INFORMATION_1:
    'Visit the online wiki to get instructions on how to configure EMS-ESP',
  HELP_INFORMATION_2: 'For live community chat join our Discord server',
  HELP_INFORMATION_3: 'To request a feature or report a bug',
  HELP_INFORMATION_4:
    'Include your system information when reporting an issue for a faster response',
  HELP_INFORMATION_5:
    'EMS-ESP is built by volunteers. A tip on Ko-fi helps keep the project going',
  UPLOAD: 'Upload',
  DOWNLOAD: 'Download',
  INSTALL: 'Install',
  REINSTALL: 'Re-install',
  REINSTALL_CONFIRM: 'Are you sure you want to re-install version {0}?',
  FAILED: '{{failed|failed|failed}}', // plural arity for PL case forms (baseLocale=en)
  SYSTEM: '{{System|System|System|System}}', // plural arity for PL case forms (baseLocale=en)
  SYSTEM_LOG: 'System Log',
  STATUS: 'Status',
  DOWNLOAD_UPLOAD: 'Download/Upload',
  CLOSE: 'Close',
  COMMAND_GUEST: 'Guests may run this command',
  TOKENS_RESET:
    'This upgrade signs access tokens with a new device key, so existing API access tokens no longer work. Create an API key for each integration that uses the API, such as Home Assistant, and use it instead of the old token.',
  API_KEYS: 'API Keys',
  API_KEYS_TEXT:
    'API keys let integrations such as Home Assistant and scripts use the API. Send the key in the header "Authorization: Bearer <key>". Read keys can read values and run commands that guests may run, Read and Write keys can do everything an admin can do through the API.',
  API_KEY_ACCESS: 'Access',
  API_KEY_READ: 'Read',
  API_KEY_READ_WRITE: 'Read and Write',
  API_KEY_SHOW_ONCE:
    'Copy this key now and keep it safe. It will not be shown again.',
  CREATED: 'Created',
  COPY: 'Copy',
  COPIED: 'Copied',
  USE: 'Use',
  FACTORY_RESET: 'Factory Reset',
  SYSTEM_FACTORY_TEXT_DIALOG:
    'Are you sure you want to reset EMS-ESP to its factory defaults?',
  STABLE: '{{Stable|Stable|Stable}}',
  DEVELOPMENT: '{{Development|Development|Development}}',
  UPTIME: 'System Uptime',
  LAST_RESTART: 'Last Restart',
  RESET_REASON_POWER_ON: 'Power on',
  RESET_REASON_EXT: 'Reset Pin',
  RESET_REASON_SW: 'Software Restart',
  RESET_REASON_CRASH: 'Crash',
  RESET_REASON_INT_WDT: 'Interrupt Watchdog',
  RESET_REASON_TASK_WDT: 'Task Watchdog',
  RESET_REASON_WDT: 'Watchdog',
  RESET_REASON_DEEPSLEEP: 'Deep Sleep Wake-Up',
  RESET_REASON_BROWNOUT: 'Brownout',
  RESET_REASON_SDIO: 'SDIO Reset',
  RESET_REASON_USB: 'USB Reset',
  RESET_REASON_JTAG: 'JTAG Reset',
  POWER_AND_RESET: 'Power and Reset',
  FREE_MEMORY: '{{Free Memory|Free Memory|Free Memory}}',
  BUFFER_SIZE: 'Max Buffer Size',
  COMPACT: 'Compact',
  SUMMARY: 'Summary',
  SHOW_MORE: 'Show {n} More',
  SHOW_LESS: 'Show Less',
  COREDUMP: 'Crash Dump',
  DOWNLOAD_SYSTEM_BACKUP: 'System Backup',
  ERROR: 'Unexpected error, please try again',
  TIME_SET: 'Time Set',
  MANAGE_USERS: 'Manage Users',
  USER_WARNING: 'You must have at least one admin user configured',
  ADD: '{{Add|Add|Add}}', // plural arity for PL case forms (baseLocale=en)
  TELNET_ENABLED:
    "The Telnet console is enabled. Telnet is not encrypted, so turn it off in the Application Settings if you don't use it.",
  TOO_MANY_LOGINS: 'Too many failed sign-ins, try again in a few minutes',
  PASSWORD_KEEP: 'Leave empty to keep the current password',
  SETUP_TITLE: 'Set Your Passwords',
  SETUP_TEXT:
    'This device still uses factory passwords. Set your own before continuing.',
  SETUP_ADMIN_PASSWORD: 'New Password for {name}',
  SETUP_AP_PASSWORD: 'New Access Point Password',
  SETUP_AP_REQUIRED:
    'No Wi-Fi network is set up yet, so the access point is the way in. 8-63 characters, used the next time the access point starts.',
  SETUP_AP_OPTIONAL:
    'Recommended. 8-63 characters, used the next time the access point starts. Leave empty to keep the current one.',
  SETUP_AP_DEFAULT:
    'The access point still uses the factory password. Set your own in the Access Point settings.',
  SETUP_VIEW_USER: 'Optional: add a view-only guest user.',
  NETWORK_CORS_ORIGIN_HELP:
    'The web address allowed to call the API from a browser, for example http://homeassistant.local:8123',
  NETWORK_CORS_WILDCARD:
    'With * any website open in a browser on your network can call the API. Set the exact address instead.',
  NETWORK_ALLOWED_HOSTS: 'Allowed Host Names',
  NETWORK_ALLOWED_HOSTS_HELP:
    'Extra names this device may be opened as in a browser, for example ems-esp.fritz.box or a reverse proxy name. Its IP address, hostname and hostname.local always work',
  NOT_ENABLED: '{{Not Enabled|Not Enabled|Not Enabled}}',
  MQTT_ERRORS: 'MQTT Errors',
  DISCONNECT_REASON: 'Disconnect Reason',
  MQTT_BASE_TOPIC: 'Base Topic',
  LAST_DISCONNECT: 'Last Disconnect',
  CONNECTED_SINCE: 'Connected Since',
  ENABLE_MQTT: 'Enable MQTT',
  BROKER: '{{Broker|Broker|Broker}}',
  BASE_TOPIC: 'Base',
  MQTT_FORMAT: 'Topic/payload Format',
  MQTT_NEST_1: 'Nested in a single topic',
  MQTT_NEST_2: 'As Individual Topics',
  MQTT_RESPONSE: 'Publish command output to a `response` topic',
  MQTT_PUBLISH_TEXT_1: 'Publish single value topics on change',
  MQTT_PUBLISH_TEXT_2: 'Publish to command topics (ioBroker)',
  MQTT_PUBLISH_TEXT_3: 'Enable MQTT Discovery',
  MQTT_PUBLISH_TEXT_4: 'Prefix for the discovery topics',
  MQTT_PUBLISH_TEXT_5: 'Discovery Type',
  MQTT_INPUT_NUMBER_FORMAT: 'Input Number Format',
  MQTT_PUBLISH_INTERVALS: 'Publish Intervals',
  MQTT_INT_BOILER: 'Boilers and Heat Pumps',
  MQTT_INT_THERMOSTATS: 'Thermostats',
  MQTT_INT_SOLAR: 'Solar Modules',
  MQTT_INT_MIXER: 'Mixer Modules',
  MQTT_INT_WATER: 'Water Modules',
  MQTT_QUEUE: 'MQTT Queue',
  DEFAULT: '{{Default|Default|Default}}', // plural arity for PL case forms (baseLocale=en)
  MQTT_ENTITY_FORMAT: 'Entity ID Format',
  MQTT_ENTITY_FORMAT_0: 'Single instance, long name (v3.4)',
  MQTT_ENTITY_FORMAT_1: 'Single Instance, Short Name',
  MQTT_ENTITY_FORMAT_2: 'Multiple Instances, Short Name',
  MQTT_CLEAN_SESSION: 'Set Clean Session',
  MQTT_RETAIN_FLAG: 'Always Set Retain Flag',
  MQTT_COMMANDS: 'Commands Received Over MQTT',
  MQTT_COMMANDS_0: 'Off, Only Read Values',
  MQTT_COMMANDS_1: 'Change values and run commands',
  MQTT_COMMANDS_2: 'Everything, Also System Commands',
  INACTIVE: '{{Inactive|Inactive|Inactive}}', // plural arity for PL case forms (baseLocale=en)
  ACTIVE: '{{Active|Active|Active}}',
  UNKNOWN: 'Unknown',
  SET_TIME: '{{Set Time|Set Time|Set Time}}', // plural arity for PL case forms (baseLocale=en)
  SET_TIME_TEXT: 'Enter local date and time below to set the time',
  LOCAL_TIME: '{{Local Time|Local Time|Local Time}}', // plural arity for PL case forms (baseLocale=en)
  UTC_TIME: 'UTC Time',
  ENABLE_NTP: 'Enable NTP',
  NTP_SERVER: 'NTP Server',
  TIME_ZONE: 'Time Zone',
  ACCESS_POINT: '{{Access Point|Access Point|Access Point}}', // plural arity for PL case forms (baseLocale=en)
  AP_PROVIDE: 'Enable Access Point',
  AP_PROVIDE_TEXT_2: 'When network connection not found',
  AP_PROVIDE_TEXT_3: 'Never',
  AP_PREFERRED_CHANNEL: 'Preferred Channel',
  AP_HIDE_SSID: 'Hide SSID',
  AP_CLIENTS: 'AP Clients',
  AP_MAX_CLIENTS: 'Max Clients',
  AP_LOCAL_IP: 'Local IP',
  IDLE: 'Idle',
  SCAN_AGAIN: 'Scan Again',
  NETWORK_NO_WIFI: 'No Wi-Fi Networks Found',
  NETWORK_BLANK_BSSID: 'leave blank to use only SSID',
  TX_POWER: 'Tx Power',
  HOSTNAME: 'Hostname',
  NETWORK_DISABLE_SLEEP: 'Disable Wi-Fi Sleep Mode',
  NETWORK_LOW_BAND: 'Use Lower Wi-Fi Bandwidth',
  NETWORK_USE_DNS: 'Enable mDNS Service',
  NETWORK_ENABLE_CORS: 'Enable CORS',
  NETWORK_CORS_ORIGIN: 'CORS Origin',
  NETWORK_FIXED_IP: 'Use Fixed IP Address',
  NETWORK_GATEWAY: 'Gateway',
  NETWORK_SUBNET: 'Subnet Mask',
  NETWORK_DNS: 'DNS Servers',
  ADDRESS_OF: '{0} Address',
  ADMINISTRATOR: 'Administrator',
  GUEST: 'Guest',
  NEW: '{{New|New|New}}', // plural arity for PL case forms (baseLocale=en)
  NEW_ENTITY_NAME: 'New Entity Name',
  MIN: 'min',
  MAX: 'max',
  BLOCK_NAVIGATE_1: 'You Have Unsaved Changes',
  BLOCK_NAVIGATE_2:
    'If you navigate to a different page, your unsaved changes will be lost. Are you sure you want to leave this page?',
  UPLOAD_ABORTED: 'Upload Aborted',
  BLOCK_BUSY_1: 'Still in Progress',
  BLOCK_BUSY_2: 'Leaving this page now stops it. Are you sure you want to leave?',
  DISCARD: 'Discard',
  COMMANDS_UPDATED: 'Commands Updated',
  V_REQUIRED: 'Required',
  V_BETWEEN: 'Must be between {min} and {max}',
  V_MAX_CHARS: 'Must be {max} characters or less',
  V_CHARS: 'Must Be {min}–{max} Characters',
  V_IN_USE: 'Already in Use',
  V_IP: 'Must be an IP address',
  V_HOSTNAME: 'Must be a valid hostname',
  V_IP_OR_HOSTNAME: 'Must be an IP address or hostname',
  V_NAME: 'Up to {max} characters: letters, digits or _',
  V_USERNAME: 'Up to {max} characters: letters, digits, _ or .',
  V_DAY: 'Pick at least one day',
  V_HEX: 'Must be a hex number',
  V_FINGERPRINT: 'Must be a SHA-1 fingerprint (40 hex digits)',
  V_EXAMPLE: 'Must Look Like {example}',
  V_NOT_DEFAULT: 'Choose a Different Password',
  ZERO_DISABLES: '0 Turns It Off',
  MINUS_ONE_DISABLES: '-1 Turns It Off',
  LED_TYPE: 'LED Type',
  PHY_POWER: 'PHY Power',
  PHY_CLOCK: 'PHY Clock',
  AUTO: 'Auto',
  PORT: 'Port',
  TIMEOUT: 'Timeout',
  HOST: 'Host',
  SMTP_SERVER: 'SMTP Server',
  KEEP_ALIVE: 'Keep Alive',
  MQTT_REFRESH: 'Refresh MQTT',
  MQTT_REFRESHED: 'MQTT Refreshed',
  MQTT_R_USER: 'Disconnected by User',
  MQTT_R_TCP: 'TCP Connection Closed',
  MQTT_R_PROTOCOL: 'Protocol Version Not Accepted',
  MQTT_R_ID: 'Client ID Rejected',
  MQTT_R_SERVER: 'Server Unavailable',
  MQTT_R_CREDENTIALS: 'Malformed Credentials',
  MQTT_R_AUTH: 'Not Authorized',
  MQTT_R_FINGERPRINT: 'TLS fingerprint does not match',
  GPIO_INVALID: 'Invalid GPIO Settings',
  CONNECTED_VIA: 'Connected via {0}',
  NETWORK_NOT_FOUND: 'Network Not Found',
  CONNECTION_FAILED: 'Connection Failed',
  CONNECTION_LOST: 'Connection Lost',
  AP_LINGERING: '{{Waiting Until Idle|Waiting Until Idle|Waiting Until Idle}}',
  NONE: 'None',
  LOG_NO_CONNECTION: 'No connection to the log service',
  CHECK_SYSTEM_LOG: 'Check the system log for possible causes',
  VALUE_TYPE: 'Value Type',
  DEFAULT_VALUE: 'Default Value',
  DEFAULT_NAME: 'Default Name',
  ALWAYS_OFF: 'Always Off',
  ALWAYS_ON: 'Always on',
  NO_DATA:
    'No favorite entities yet. Mark them in {customizations}, or see all entities in {devices}.',
  STAY: 'Stay',
  LEAVE: 'Leave',
  MENU: 'Menu',
  MORE: 'More',
  SHOW_PASSWORD: 'Show Password',
  STATUS_RUNNING: 'EMS-ESP Is Running',
  NUM_ERRORS: '{num} error{{s}}',
  NUM_WARNINGS: '{num} warning{{s}}',
  LOG_SINCE_START: 'Since restart:',
  LOG_LATEST: 'Latest {time}: {text}',
  HEAP: 'Heap',
  METER_USED: '{used} / {total} {unit} used',
  MAX_BLOCK: '{num} KB max block',
  MAX_BLOCK_HELP:
    'Max block is the largest piece of heap that can be allocated at once. Below 40 KB the web interface and MQTT can fail.',
  FLASH_CHIP: 'Flash Chip',
  FILE_SYSTEM: 'File System',
  DETAILS: 'Details',
  RECONNECTS: 'Reconnects',
  CONNECTS: 'Connects',
  ACTIVITY_HELP:
    'A few Rx fails are normal. Many Tx fails usually mean the wrong Tx mode for your boiler.',
  PAUSE: 'Pause',
  RESUME: 'Resume',
  LOG_PAUSED: 'Paused, new lines held back: {num}',
  CLEAR: 'Clear',
  FILTER_LINES: 'Filter Lines',
  SCHEDULER: 'Scheduler',
  SCHEDULER_HELP_1: 'Automate commands by adding scheduled events below',
  SCHEDULER_HELP_2: 'at start-up',
  SCHEDULE: '{{Schedule|Schedule|Schedule}}', // plural arity for PL case forms (baseLocale=en)
  TIME: '{{Time|Time|Time}}', // plural arity for PL case forms (baseLocale=en)
  TIMER: '{{Timer|Timer|Timer}}', // plural arity for PL case forms (baseLocale=en)
  ONCHANGE: 'On Change',
  CONDITION: 'Condition',
  SCHEDULE_UPDATED: 'Schedule Updated',
  CUSTOM_ENTITIES: '{{Custom Entities|Custom Entities|Custom Entities}}', // plural arity for PL case forms (baseLocale=en)
  ENTITIES_HELP_1: 'Define custom EMS entities or dynamic user variables',
  ENTITIES_UPDATED: 'Entities Updated',
  WRITEABLE: '{{Writeable|Writeable|Writeable}}',
  SHOWING: '{{Showing|Showing}}',
  SEARCH: 'Search',
  CERT: 'CA Certificate (PEM)',
  ENABLE_TLS: 'Enable TLS',
  TLS_CHECK: 'Check the Broker with',
  TLS_CHECK_CA: 'CA Certificate',
  TLS_CHECK_FINGERPRINT: 'Certificate Fingerprint (SHA-1)',
  TLS_CHECK_NONE: 'Nothing, Not Checked',
  TLS_NOT_CHECKED:
    "The connection is encrypted, but the broker isn't checked, so another device on the network could pretend to be it",
  TLS_CA_NEEDS_TIME:
    'Certificate date checks need a correct device time - enable NTP, or set the time manually',
  ON: 'On',
  OFF: 'Off',
  POLARITY: 'Polarity',
  ACTIVEHIGH: 'Active High',
  ACTIVELOW: 'Active Low',
  UNCHANGED: 'Unchanged',
  SECURITY_1: 'Add or Remove Users',
  DOWNLOAD_UPLOAD_1: 'Download and Upload Settings',
  MODULES: 'Modules',
  MODULES_1: 'Activate or deactivate external modules',
  NETWORK_DESC: 'Wi-Fi, Ethernet and Hostname',
  AP_DESC: 'Own hotspot for setup and fallback access',
  MQTT_DESC: 'Broker, Topics and Discovery',
  APPLICATION_DESC: 'EMS bus, board, sensors and formatting',
  NTP_DESC: 'Time server and time zone',
  FIRMWARE_DESC: 'Version, Updates and Recovery',
  MODULES_UPDATED: 'Modules Updated',
  MODULES_NONE: 'No External Modules Detected',
  RENAME: 'Rename',
  ENABLE_MODBUS: 'Enable Modbus',
  VIEW_LOG: 'View log to diagnose issues',
  SERVICES: 'Services',
  ALLVALUES: 'All Values',
  WAIT_FIRMWARE: 'Firmware is uploading and installing',
  INSTALL_VERSION: 'This will install version {0}',
  UPDATE_AVAILABLE: 'update available',
  LATEST_VERSION: 'You are using the latest {0} firmware version',
  PLEASE_WAIT: 'Please Wait',
  RESTARTING_PRE: 'Booting',
  RESTARTING_POST: 'Preparing',
  AUTO_SCROLL: 'Auto Scroll',
  DASHBOARD: 'Dashboard',
  DEVELOPER_MODE: 'Developer Mode',
  DISABLE_RESET: 'Disable Factory Reset',
  AUTO_FW_CHECK: 'Automatically check for firmware updates',
  BYTES: 'Bytes',
  BITMASK: 'Bit Mask',
  DUPLICATE: 'Duplicate',
  DASHBOARD_1:
    'All active EMS entities marked as favorite are shown below, plus all custom entities, schedules and external sensors.',
  NO_GPIO: 'No Available GPIO Found',
  PLATFORM: 'Platform',
  RELEASE_TYPE: 'Release Type',
  FIRMWARE_VERSION_INFO: 'Firmware Version Information',
  USER_PROFILE: 'User Profile',
  ONLINE_HELP: 'online help',
  UPGRADE_IMPORTANT_MESSAGES: 'Important Upgrade Messages',
  UPGRADE_IMPORTANT_MESSAGES_2:
    'You are upgrading to a new major version. It is advisable to make a system backup first. Also check the online help for any breaking changes.',
  UPGRADE_IMPORTANT_MESSAGES_3:
    "Version 3.10 has breaking security changes. Make a system backup first: after the upgrade the passwords are stored hashed and older versions can't read them, so going back needs this backup. Every API call then needs an API key, so integrations such as Home Assistant must be updated. Read the breaking changes in the online help before continuing.",
  WARNING_SYSTEM_BACKUP:
    'This creates a backup of your full system configuration and settings. Passwords and keys are left out unless you include them below; restoring the backup keeps the passwords already on the device. Commands are always included and may contain credentials, so be careful with sharing. Do you want to continue?',
  BACKUP_INCLUDE_SECRETS:
    'Include passwords and keys (needed to restore onto a new device)',
  TEST_EMAIL_SUCCESSFUL: 'Test Email Sent',
  SYSTEM_NAME: 'System Name',
  COMMANDS: 'Commands',
  COMMANDS_HELP_1:
    'Define reusable named commands below. These can be executed from the console, API/MQTT, or referenced by the Scheduler',
  COMMAND_EXECUTED: 'Command Executed',
  PROFILES: 'Profiles',
  PROFILE: 'Profile',
  PROFILES_HELP_1:
    'Define named bundles of settings below. The Scheduler can apply a profile in one go, and each step is a command with a value',
  PROFILES_UPDATED: 'Profiles Updated',
  PROFILE_EXECUTED: 'Profile Executed',
  PROFILE_GUEST: 'Guests may run this profile',
  PROFILE_NONE: 'No Profiles Found',
  PROFILE_STEPS: 'Steps',
  PROFILE_STEP_N: 'Step {num}',
  ADD_PROFILE: 'Add Profile',
  EDIT_PROFILE: 'Edit Profile',
  ADD_STEP: 'Add Step',
  MOVE_UP: 'Move Up',
  MOVE_DOWN: 'Move Down',
  TARGET: 'Target',
  SCHEDULER_NO_PROFILES: 'Add a profile on the Profiles page first',
  ALERTS: 'Alerts',
  ALERTS_HELP_1:
    'Notify when a value crosses a threshold. Use email, MQTT message or a webhook',
  ALERTS_UPDATED: 'Alerts Updated',
  ALERT_NONE: 'No Alerts Found',
  ADD_ALERT: 'Add Alert',
  EDIT_ALERT: 'Edit Alert',
  ALERT_STATE: 'State',
  ALERT_CHANNELS: 'Channels',
  ALERT_OK: 'OK',
  ALERT_TRIGGERED: 'Triggered',
  ALERT_RESTORED: 'Restored',
  ALERT_BOTH: 'Both',
  ALERT_ENTITY: 'Entity',
  ALERT_TEST_SENT: 'Test notification sent',
  THRESHOLD: 'Threshold',
  HYSTERESIS: 'Hysteresis',
  COOLDOWN_MIN: 'Cooldown (minutes)',
  NOTIFY_ON: 'Notify On',
  ALERT_EMAIL_DISABLED: 'Enable email in Application Settings first',
  ALERT_MQTT_DISABLED: 'Enable MQTT in MQTT Settings first',
  ALERT_WEBHOOK_DISABLED: 'Enable the webhook above first',
  CHANNEL_EMAIL: 'Email',
  CHANNEL_MQTT: 'MQTT message',
  CHANNEL_WEBHOOK: 'Webhook',
  MESSAGE_TRIG: 'Triggered message (optional)',
  MESSAGE_REST: 'Restored message (optional)',
  WEBHOOK: 'Webhook',
  WEBHOOK_HELP: 'Shared URL used by alerts that enable the webhook channel',
  WEBHOOK_URL: 'Webhook URL',
  ENABLE_WEBHOOK: 'Enable Webhook',

  SPOT_PRICE: 'Spot Price',
  SPOT_PRICE_HELP:
    'Fetch day-ahead electricity prices and apply a Profile when a scenario matches',
  SPOT_PRICE_DISCLAIMER:
    'You are responsible for comfort; the price feed is third-party; failed fetches leave settings unchanged',
  ENABLE_SPOT_PRICE: 'Enable Spot Price',
  PRICE_REGION: 'Region',
  PRICE_VAT: 'VAT %',
  PRICE_MARKUP: 'Markup (per kWh)',
  PRICE_PROVIDER: 'Provider',
  PRICE_PROVIDER_URL:
    'URL: https://api.energy-charts.info/price?bzn={region}&start=YYYY-MM-DD&end=YYYY-MM-DD',
  PRICE_PROVIDER_FORMAT:
    'Format: day-ahead EUR/MWh (shown as EUR/kWh after VAT and markup)',
  PRICE_SHADOW: 'Shadow Mode (log only)',
  PRICE_SHADOW_HELP: 'Log the winning scenario without applying a Profile',
  PRICE_SETTINGS_UPDATED: 'Price Settings Updated',
  PRICE_FETCH_NOW: 'Fetch Now',
  PRICE_FETCH_QUEUED: 'Price fetch queued',
  PRICE_CURRENT: 'Current',
  PRICE_AVERAGE: 'Average',
  PRICE_RANK: 'Rank',
  PRICE_MIN: 'Min',
  PRICE_MAX: 'Max',
  PRICE_LAST_FETCH: 'Last Fetch',
  PRICE_UNDER: 'Price Under',
  PRICE_OVER: 'Price Over',
  PCT_OVER_AVG: '% Over Day Average',
  PCT_UNDER_AVG: '% Under Day Average',
  AMONG_LOWEST_N: 'Among Lowest N Hours',
  AMONG_HIGHEST_N: 'Among Highest N Hours',
  SCENARIOS: 'Scenarios',
  SCENARIO: 'Scenario',
  SCENARIOS_HELP:
    'Ordered rules that pick a Profile from the current price. Keep a final catch-all for normal operation',
  SCENARIOS_UPDATED: 'Scenarios Updated',
  SCENARIO_NONE: 'No Scenarios Found',
  ADD_SCENARIO: 'Add Scenario',
  EDIT_SCENARIO: 'Edit Scenario',
  SCENARIO_PREVIEW: 'Preview Today',
  SCENARIO_PREVIEW_TITLE: 'Preview - {date}',
  SCENARIO_RUN_OK: 'Scenario evaluated',
  SCENARIO_DAYS: 'Days',
  SCENARIO_DAYS_ALWAYS: 'Always',
  SCENARIO_DAYS_WEEKDAYS: 'Weekdays',
  SCENARIO_DAYS_WEEKEND: 'Weekend',
  CONDITIONS: 'Conditions',
  ADD_CONDITION: 'Add Condition',
  HOUR: 'Hour',
  PRICE: 'Price',
  TEST: 'Test',
  RUN: 'Run',
  INTERNET_CONNECTION_CHECK: 'Checking online for available versions',
  UPLOAD_BACKUP_TEXT: 'Click to select, or drop a backup file (.json) here',
  UPLOAD_FIRMWARE_TEXT: 'Click to select, or drop a firmware .bin/.md5 file here',
  UPLOAD_MD5_RECEIVED: 'Digest received, now upload the firmware .bin file',
  UPLOAD_MD5_MATCHED: 'MD5 Matches, Installing Firmware…',
  UPLOAD_NOT_OFFICIAL:
    'This is not an official EMS-ESP build. Only install firmware you trust',
  UPLOAD_NOT_OFFICIAL_HELP: 'About official and custom builds',
  UPLOAD_INSTALL_ANYWAY: 'Install Anyway',
  OFFICIAL_BUILD: 'Official Build',
  CUSTOM_BUILD: 'Custom Build',
  USING_CUSTOM_FIRMWARE: 'You are using a custom built firmware',
  PASSWORD_CONFIRM_TITLE: 'Enter Your Password Again',
  PASSWORD_CONFIRM_TEXT:
    "For your security, enter your password before this change. You won't be asked again for 5 minutes.",
  PASSWORD_CONFIRM_BUTTON: 'Confirm',
  PASSWORD_WRONG: 'Wrong Password',
  PASSWORD_NOT_CONFIRMED: 'Cancelled, the password was not entered',
  RECOVERY_APP: 'Recovery App',
  RECOVERY_NOT_INSTALLED: 'Not Installed',
  RECOVERY_INSTALLED: 'Recovery Firmware Installed',
  RESTART_INTO_RECOVERY: 'Restart Into Recovery App',
  RECOVERY_NOT_FOUND: 'Recovery App not found online',
  RECOVERY_START_FAILED:
    "The Recovery App can't be started, it may be outdated or damaged. Install the latest version first",
  PARTITION_START_FAILED: "This firmware can't be started, it may be damaged",
  INSTALLED_VERSIONS: 'Installed Versions',
  EMSESP_APP: 'EMS-ESP App',
  EMSESP_FIRMWARE: 'EMS-ESP Firmware',
  NO_UPDATES_AVAILABLE: 'no updates available',
  SWITCH_TO_DEV: 'Switch to Dev {0}',
  SWITCH_TO_STABLE: 'Switch to stable release {0}',
  SAVE: 'Save',
  NEEDS_RESTART: 'needs a restart',
  CHANGED_SETTINGS: '{num} changed setting{{s}}',
  SAVED_RESTART: 'Saved. Restart EMS-ESP to use the new settings.',
  RESTART_NOW: 'Restart Now',
  COPY_FAILED: 'Could not copy, select the text and copy it yourself',
  DOCUMENTATION: 'Documentation',
  COMMUNITY_CHAT: 'Community Chat',
  REPORT_ISSUE: 'Report a bug or request a feature',
  SUPPORT_PROJECT: 'Support the Project',
  GET_HELP: 'Get Help',
  REPORT_PROBLEM: 'Report a Problem',
  REPORT_STEP_1: 'Download the System Information',
  REPORT_STEP_1_TEXT:
    'version, board, EMS bus status, connected devices and settings, without passwords',
  REPORT_STEP_2: 'Save the Recent Log',
  REPORT_STEP_2_TEXT:
    'set the log level to TRACE first if the problem is with a device',
  REPORT_STEP_3: 'Open an issue or ask on Discord',
  REPORT_STEP_3_TEXT:
    'attach both files, or paste the short summary below into a chat',
  NEW_ISSUE: 'New Issue',
  SHORT_SUMMARY: 'Short Summary',
  LICENSE_TEXT: 'open source under the LGPL-3.0 license',
  ADMIN_ACCESS_TEXT: 'full access to settings, devices and the API',
  GUEST_ACCESS_TEXT: 'can view values and run the commands guests may run',
  LANGUAGE_BROWSER_ONLY: 'only changes this browser',
  LANGUAGE_ENTITIES_HINT:
    'The language for device entity names in MQTT and the API is set in',
  ADMINISTRATION: 'Administration',
  API_KEYS_SHORT: 'keys for Home Assistant and scripts',
  ADDRESSES: 'Addresses',
  SEARCH_SETTINGS: 'Search Settings',
  NO_SETTINGS_MATCH: 'No settings match your search',
  GENERAL: 'General',
  BOARD: 'Board',
  ADVANCED: 'Advanced',
  EMS_BUS_DESC: 'How EMS-ESP talks to your heating system.',
  BOARD_DESC:
    'The pins come from the board profile. To set them yourself, turn on Developer mode and pick Custom.',
  FORMAT_DESC: 'How values look in the web UI and in MQTT/API payloads.',
  BOARD_PINS: 'Pins from the Profile',
  ENABLE_EMAIL: 'Enable Email Notifications',
  SEND_TEST_EMAIL: 'Send Test Email',
  EMAIL_FROM: 'From',
  EMAIL_TO: 'To',
  EMAIL_SUBJECT: 'Subject',
  WIFI_SCAN: 'Wi-Fi Scan',
  SCAN: 'Scan',
  NETWORKS_NEARBY: 'Networks Nearby',
  SIGNAL: 'Signal',
  CHANNEL: 'Channel',
  WIFI_OPEN: 'open',
  WIFI_SAVED: 'saved',
  NETWORK_ETHERNET_INFO:
    'Connected over Ethernet now ({ip}). Wi-Fi is only used without a cable.',
  HOSTNAME_ACCESS: 'Hostname and Access',
  IP_ADDRESS: 'IP Address',
  NETWORK_ETH_10MBIT: 'Force 10 Mbit half duplex',
  NETWORK_ETH_10MBIT_HELP: 'only for problem switches or long cables',
  NETWORK_DISABLE_SLEEP_HELP: 'more reliable, uses a little more power',
  NETWORK_MDNS_HELP: 'reach it as {host}.local with mDNS',
  NETWORK_FIXED_IP_HELP: 'otherwise DHCP is used',
  NETWORK_CORS_HELP: 'only needed when another web page calls the API',
  NTP_TIME_ON_DEVICE: 'time on EMS-ESP',
  NTP_TIME_SERVER: 'Time Server',
  NTP_THERMOSTAT_CLOCK: 'Thermostat Clock',
  NTP_THERMOSTAT_SYNC: 'Set the Thermostat Clock',
  NTP_THERMOSTAT_SYNC_HELP: 'sets the date and time on the EMS thermostat',
  NTP_THERMOSTAT_SYNC_1: 'On, EMS-ESP Time Zone',
  NTP_THERMOSTAT_SYNC_2: 'On, Own Time Zone',
  NTP_THERMOSTAT_TZ: 'Thermostat Time Zone',
  MQTT_PREVIEW: 'What Gets Published',
  MQTT_PREVIEW_CMD: 'accepted as a command',
  MQTT_PREVIEW_RESPONSE: 'output of commands',
  MQTT_BEHAVIOUR: 'Behavior',
  MQTT_TOPICS: 'Topics and Payloads',
  MQTT_DISCOVERY: 'Discovery',
  MQTT_INTERVALS_HELP: 'Seconds between publishes, 0 = publish on every change.',
  MQTT_SINGLE_NO_DISCOVERY: 'not available with discovery on',
  MQTT_DISCOVERY_NO_SINGLE: 'not available with single value topics on',
  MQTT_DISCOVERY_HELP:
    'creates the entities in Home Assistant or Domoticz automatically',
  MQTT_ENTITY_FORMAT_WARN: 'changing this renames every entity in Home Assistant',
  USERS: 'Users',
  USERS_TEXT:
    'Admins can change everything. Guests can look, and run commands marked for guests.',
  ADD_USER: 'Add User',
  EDIT_USER: 'Edit User',
  ROLE: 'Role',
  ROLE_ADMIN: 'admin',
  ROLE_GUEST: 'guest',
  ADMIN: 'Admin',
  YOU: 'you',
  NEW_PASSWORD: 'New Password',
  UNSAVED_CHANGES: '{num} unsaved change{{s}}',
  CREATE_KEY: 'Create Key',
  NEW_API_KEY: 'New API Key',
  NO_API_KEYS: 'No API Keys Yet',
  API_KEYS_LIMIT: 'You can have at most {num} keys.',
  REVOKE: 'Revoke',
  REVOKE_KEY: 'Revoke API Key',
  REVOKE_KEY_TEXT: 'Anything using "{name}" stops working straight away.',
  MODULES_TEXT:
    'Optional features built into this firmware. Turn them on or off here.',
  BY_AUTHOR: 'by {name}',
  LICENSE_KEY: 'License Key',
  MODULE_ACTIVATED: 'activated',
  MODULE_PENDING: 'pending activation',
  ENABLED: 'Enabled',
  UNDO: 'Undo',
  FW_UPDATES: 'Updates',
  FW_VERSION_AVAILABLE: '{version} is available',
  FW_RELEASE_NOTES: 'Release Notes',
  FW_UPDATES_OFFLINE:
    'Could not check online for new versions. EMS-ESP needs an internet connection for this.',
  FW_RESTART_RESET: 'Restart and Reset',
  FW_RECOVERY_TEXT:
    'Restart into the Recovery App? It connects to your network and also starts its own Access Point, where you can upload firmware.',
  FW_SIZE: 'Size',
  FW_INSTALL_DATE: 'Installed on',
  FW_UPLOAD_FAILED: 'Upload failed: wrong file type or a firmware for another board',
  FILE_TYPE_INVALID: 'This file type is not supported, choose a {types} file',
  WHO_CAN_RUN: 'Who Can Run',
  CMD_NONE: 'No Commands Found',
  CMD_NONE_MATCH: 'No commands match your search',
  SCHEDULE_NONE: 'No Schedules Found',
  SCHEDULE_NONE_MATCH: 'No schedules match your search',
  CE_NONE: 'No Entities Found',
  CE_ALL: 'All',
  CE_STORAGE: 'Storage',
  CE_SOURCE: 'Source',
  CE_EMS_SOURCE: 'device {device} · telegram {type} · offset {offset}',
  CE_RAM_TEXT: 'kept until restart',
  CE_NVS_TEXT: 'kept across restarts',
  CE_EXCLUDED: 'not in API/MQTT',
  SEARCH_SENSORS: 'Search name, ID or GPIO',
  NO_SENSORS: 'No Sensors Found',
  NO_SENSORS_MATCH: 'No sensors match your search',
  SENSORS_HELP_1:
    'Manage temperature probes and analog sensors connected to this device',
  TEMP_SENSORS_HELP:
    'Found automatically. Click a sensor to rename it or set an offset',
  FREE_GPIOS: 'Free GPIOs',
  SYSTEM_SENSOR: 'System Sensor',
  MASK_FAVORITE: 'Favorite',
  MASK_READONLY: 'Write Disabled',
  MASK_NO_API: 'No MQTT/API',
  MASK_HIDDEN: '{{Hidden|Hidden|Hidden}}',
  MASK_REMOVED: '{{Removed|Removed|Removed}}',
  FILTER_ALL: 'All',
  NUM_SELECTED: 'Selected: {num}',
  ALL_SHOWN: 'All Shown: {num}',
  BULK_HINT:
    'The buttons change the ticked rows, or every row shown when none are ticked.',
  CLEAR_SELECTION: 'Clear Selection',
  NO_ENTITIES_MATCH: 'No Entities Match',
  LIMIT_HELP: 'leave empty for the built-in limit',
  MIN_ABOVE_MAX: 'Minimum must not be above maximum',
  RENAME_DEVICE: 'Rename Device',
  WEEKLY: 'Weekly',
  EVERY_DAY: 'Every Day',
  EVERY_MONTH: 'Every Month',
  SCHEDULE_MONTHS: 'Months',
  SCHEDULE_MDAY: 'Day of Month',
  SCHEDULER_NO_COMMANDS: 'Add a command on the Commands page first',
  DU_SETTINGS: 'EMS-ESP Settings',
  DU_SETTINGS_TEXT:
    'Backup of the EMS-ESP settings: network, MQTT, customizations, scheduler, custom entities and modules. Uploading a settings or backup file restarts EMS-ESP.',
  HB_TITLE: 'Heating Settings',
  HB_TEXT:
    'Saves the current values of your boiler, thermostat and other EMS devices, so you can put them back later, for example after replacing a device. Read-only entities and commands are never changed by a restore.',
  HB_BACKUP: 'Back Up Heating Settings',
  HB_RESTORE: 'Restore Heating Settings',
  DATA_EXPORT: 'Data Export',
  DATA_EXPORT_TEXT: "For support and analysis. These files can't be uploaded back.",
  NUM_VALUES: '{num} value{{s}}',
  HB_NOTHING: 'nothing to back up',
  FILE_NAME: 'File Name',
  HB_NOTE: 'Note (optional, shown again when you restore)',
  HB_INCOMPLETE:
    "Values that haven't been read from the bus yet are left out. Wait a few minutes after a restart for a complete backup.",
  HB_RESTORE_TEXT:
    'Choose a heating settings backup. Nothing is written until you have checked the changes and confirmed.',
  HB_DROP: 'Click to select, or drop a heating backup file (.json) here',
  HB_INVALID: 'This is not a heating settings backup',
  HB_OTHER_FILE: 'Choose Another File',
  HB_SAME_DEVICE: 'same device',
  HB_NOT_CONNECTED: 'not connected',
  HB_OTHER_DEVICE:
    'different device (product ID {backup} in the backup, {now} connected), skipped',
  HB_UNIT_MISMATCH:
    'This backup has temperatures in {unit}. Change the temperature unit in the Application settings before restoring it.',
  HB_CHANGED: 'Changed',
  ALL: 'All',
  HB_NOW: 'Now',
  HB_BACKUP_VALUE: 'Backup',
  HB_NOT_AVAILABLE: 'not available',
  HB_SENDING: 'sending',
  HB_WRITTEN: 'written',
  HB_RESTORE_NUM: 'Restore {num} value{{s}}',
  RESTORE: 'Restore',
  HB_CONFIRM: 'Write {num} value{{s}} from {file} to the EMS devices?',
  HB_CONFIRM_TEXT:
    'Values are sent one at a time. If a device rejects one, the rest are still sent.',
  HB_DONE: '{num} value{{s}} written',
  HB_DONE_FAILED:
    '{num} failed. Devices often refuse installer-level values; the System Log has the details.',
  HB_NO_CHANGES: 'Nothing differs from the backup',
  HB_DIFFERENT_DEVICE: 'different device',
  SELECT_ALL: 'Select All',
  DASHBOARD_EMPTY: 'Nothing to Show Yet',
  NO_DEVICES: 'No EMS devices found yet',
  ADD_COMMAND: 'Add Command',
  EDIT_COMMAND: 'Edit Command',
  RUN_COMMAND: 'Run Command',
  ADD_SCHEDULE: 'Add Schedule',
  EDIT_SCHEDULE: 'Edit Schedule',
  ADD_ENTITY: 'Add Entity',
  EDIT_ENTITY: 'Edit Entity',
  ADD_ANALOG_SENSOR: 'Add Analog Sensor',
  EDIT_ANALOG_SENSOR: 'Edit Analog Sensor',
  REMOVE_ANALOG_SENSOR: 'Remove Analog Sensor',
  REMOVE_SENSOR_TEXT: 'The sensor "{name}" is removed straight away.',
  EDIT_TEMP_SENSOR: 'Edit Temperature Sensor',
  INSTALL_FIRMWARE: 'Install Firmware ({channel})',
  PARTITION: 'Partition',
  PULSE: 'Pulse',
  SYS_HOME: 'Home', // draft, please review
  SYS_HOME_HELP:
    'A quick overview - drag card titles to rearrange. Everything else is in the menu.', // draft, please review
  SYS_DASHBOARD_DRAG: 'Drag to reorder', // draft, please review
  SYS_TILE_COLLAPSE: 'Collapse', // draft, please review
  SYS_TILE_EXPAND: 'Expand', // draft, please review
  SYS_CONFIRM_TITLE: 'Change heating setting?', // draft, please review
  SYS_CONFIRM_TITLE_RESET: 'Send reset?', // draft, please review
  SYS_CONFIRM_TEXT: 'This is sent to your heating system straight away.', // draft, please review
  SYS_CONFIRM_IRREVERSIBLE: "This can't be undone.", // draft, please review
  SYS_CONFIRM_SETTING: 'Setting', // draft, please review
  SYS_CONFIRM_CHANGE: 'Change', // draft, please review
  SYS_CONFIRM_NO_ASK: "Don't ask again in this browser", // draft, please review
  SYS_CONFIRM_SEND: 'Send', // draft, please review
  SYS_CONFIRM_HELP:
    'Buttons on Home ask before they change your heating system. If you chose not to be asked, switch it back on here.', // draft, please review
  SYS_CONFIRM_RESET: 'Ask before changes again', // draft, please review
  SYS_DASHBOARD_EDIT_LAYOUT: 'Edit layout', // draft, please review
  SYS_DASHBOARD_DONE_LAYOUT: 'Done', // draft, please review
  SYS_DASHBOARD_ORDER_HELP:
    'On the Dashboard home page, tap Edit layout and use the arrows to reorder cards (or drag a title on desktop). Favourites you star also appear pinned inside their card. Stored in this browser only.', // draft, please review
  SYS_DASHBOARD_ORDER_RESET: 'Reset card order', // draft, please review
  SYS_DASHBOARD_HIDE_CARD: 'Hide card', // draft, please review
  SYS_DASHBOARD_SHOW_CARD: 'Show card', // draft, please review
  SYS_SENSORS_HELP:
    'The sensors connected to the gateway. To change them, open Sensors in the main menu.', // draft, please review
  SYS_MENU: 'System Menu', // draft, please review
  SYS_MENU_HELP: 'All values of {name} in your system.', // draft, please review
  SYS_SEARCH_HELP: 'Matching values of all devices.', // draft, please review
  SYS_FAV_HELP:
    'Your most important device entities. Use the star next to a value to change this list.', // draft, please review
  SYS_FAV_NONE: 'No favorites yet. Mark values with the star.', // draft, please review
  SYS_FAV_REMOVED: 'Removed from Favorites', // draft, please review
  SYS_GROUP_HEATING: 'Heating', // draft, please review
  SYS_GROUP_PLANT: 'Equipment', // draft, please review
  SYS_GROUP_OVERVIEW: 'Overview', // draft, please review
  SYS_LEVEL_MOVE_ALL: 'Show in All Values only', // draft, please review
  SYS_LEVEL_MOVE_NORMAL: 'Show in Essential View',
  SYS_LEVEL_NOW_ALL: 'Now shown in All Values only',
  SYS_LEVEL_NOW_NORMAL: 'Now shown in Essential too',
  SYS_HC: 'Heating Circuit {0}', // draft, please review
  SYS_DHW: 'Hot Water', // draft, please review
  SYS_AHS: 'Auxiliary Heater', // draft, please review
  SYS_HS: 'Heat Source', // draft, please review
  SYS_SRC: 'Source', // draft, please review
  SYS_OTHER_DEVICES: 'Other Devices', // draft, please review
  SYS_SERVICE: 'Maintenance & Faults', // draft, please review
  SYS_ENERGY: 'Energy & Running Times', // draft, please review
  SYS_ENERGY_USE: 'Energy Use', // draft, please review
  SYS_ENERGY_TAB_TOTAL: 'Total', // draft, please review
  SYS_ENERGY_TAB_HEATING: 'Heating', // draft, please review
  SYS_ENERGY_TAB_GAS: 'Gas', // draft, please review
  SYS_ENERGY_TAB_COOLING: 'Cooling', // draft, please review
  SYS_ENERGY_DOWNLOAD: 'Download history (CSV)', // draft, please review
  SYS_ENERGY_DOWNLOAD_EMPTY: 'Nothing to download yet. The first day is stored at midnight.', // draft, please review
  SYS_ENERGY_HIDE_DAY: 'Hide day', // draft, please review
  SYS_ENERGY_HIDE_DAY_TEXT:
    'Hide {0} from the history? Use this for a spike from a reset or changed counter. Tap the day again to show it.', // draft, please review
  SYS_ENERGY_SHOW_DAY: 'Show day', // draft, please review
  SYS_ENERGY_SHOW_DAY_TEXT: 'Show {0} in the history again?', // draft, please review
  SYS_ENERGY_DAY_HIDDEN: 'Hidden', // draft, please review
  SYS_ENERGY_DELETE: 'Delete energy history', // draft, please review
  SYS_ENERGY_DELETE_TEXT:
    "This deletes {0} days and {1} months of energy history from the gateway and can't be undone. To keep the values for your records, download them first as a CSV file. It can't be uploaded back.", // draft, please review
  SYS_ENERGY_DELETED: 'Energy history deleted', // draft, please review
  SYS_ENERGY_COMPRESSOR: 'Compressor', // draft, please review
  SYS_ENERGY_BOOSTER: 'Booster', // draft, please review
  SYS_ENERGY_ENV: 'Environment', // draft, please review
  SYS_ENERGY_SOLAR: 'Solar', // draft, please review
  SYS_ENERGY_COP: 'COP', // draft, please review
  SYS_ENERGY_EER: 'EER', // draft, please review
  SYS_ENERGY_SUPPLIED: 'Energy supplied', // draft, please review
  SYS_ENERGY_SUPPLIED_HEAT: 'Heat supplied', // draft, please review
  SYS_ENERGY_SUPPLIED_COOL: 'Cooling supplied', // draft, please review
  SYS_ENERGY_DEFROST: 'Defrost energy', // draft, please review
  SYS_ENERGY_DEFROST_NOTE: 'Heat supplied is net: the heat taken from the heating circuit for defrosting is already deducted.', // draft, please review
  SYS_ENERGY_CUMULATIVE:
    'Values are cumulative since commissioning or a controller reset.', // draft, please review
  SYS_ENERGY_HISTORY: 'History', // draft, please review
  SYS_ENERGY_HISTORY_DAY: 'Day', // draft, please review
  SYS_ENERGY_HISTORY_MONTH: 'Month', // draft, please review
  SYS_ENERGY_HISTORY_YEAR: 'Year', // draft, please review
  SYS_ENERGY_HISTORY_TODAY: 'Today', // draft, please review
  SYS_ENERGY_HISTORY_EMPTY:
    'History starts once the clock is set and the first energy counters are reported.', // draft, please review
  SYS_ENERGY_COP_WEEK: '7-day COP {0}', // draft, please review
  SYS_ENERGY_COP_RANGE: 'Period COP {0}', // draft, please review
  SYS_ENERGY_EER_WEEK: '7-day EER {0}', // draft, please review
  SYS_ENERGY_EER_RANGE: 'Period EER {0}', // draft, please review
  SYS_HP_OVERVIEW: 'Heat Pump', // draft, please review
  SYS_HP_MODE_HEAT: 'Heating on demand', // draft, please review
  SYS_HP_MODE_IDLE: 'Standby', // draft, please review
  SYS_HP_ACTIVE: 'Active', // draft, please review
  SYS_HP_OFF: 'Off', // draft, please review
  SYS_HP_DEFROST: 'Defrost', // draft, please review
  SYS_HP_UTILITY_BLOCK: 'Utility block', // draft, please review
  SYS_HP_BLOCKED: 'Blocked', // draft, please review
  SYS_SCHED_MODE_ECO: 'Eco', // draft, please review
  SYS_SCHED_MODE_ECOPLUS: 'Eco+', // draft, please review
  SYS_SCHED_MODE_COMFORT: 'Comfort', // draft, please review
  SYS_SCHEDULE: 'Time Program', // draft, please review
  SYS_SCHEDULE_UNUSED: 'not used in manual mode', // draft, please review
  SYS_SCHEDULE_LOAD: 'Tap to load', // draft, please review
  SYS_SCHEDULE_HINT: 'Tap a day to view or edit its switch times.', // draft, please review
  SYS_SCHEDULE_INVALID: 'Check times: use unique 15-minute steps.', // draft, please review
  SYS_DAY_MO: 'Mon', // draft, please review
  SYS_DAY_TU: 'Tue', // draft, please review
  SYS_DAY_WE: 'Wed', // draft, please review
  SYS_DAY_TH: 'Thu', // draft, please review
  SYS_DAY_FR: 'Fri', // draft, please review
  SYS_DAY_SA: 'Sat', // draft, please review
  SYS_DAY_SU: 'Sun', // draft, please review
  SYS_OVERRIDE_UNTIL: 'Set to {temp}° until {time}', // draft, please review
  SYS_OVERRIDE_NEXT: 'Set to {temp}° until the next switch point', // draft, please review
  SYS_OVERRIDE_STOP: 'Stop', // draft, please review
  SYS_SEC_MODE: 'Operation', // draft, please review
  SYS_SEC_TEMPS: 'Temperatures', // draft, please review
  SYS_SEC_STATUS: 'Status', // draft, please review
  SYS_SEC_ADVANCED: 'Heating Curve & Installation', // draft, please review
  SYS_SEC_MEASURE: 'Measured Values', // draft, please review
  SYS_SEC_OTHER: 'Other Values', // draft, please review
  SYS_LEVEL_NORMAL: 'Essential',
  SYS_NO_RESULTS: 'Nothing found. Try all values or another term.', // draft, please review
  SYS_SEARCH_PLACES: 'Pages and Modules', // draft, please review
  SYS_NOTHING_HERE: 'There is nothing to show here at the Essential level.',
  SYS_HIDDEN: '{num} hidden',
  SYS_SEARCH_RESULTS: 'Search Results', // draft, please review
  SYS_CHANGED_WAS: 'changed (was: {0})', // draft, please review
  SYS_NO_DEVICES: 'No devices found yet.', // draft, please review
  SYS_ROOM_TEMP: 'Room Temperature', // draft, please review
  SYS_WISH: 'Target', // draft, please review
  SYS_CURRENT: 'Current Temperature', // draft, please review
  SYS_OUTDOOR: 'Outdoor Temperature', // draft, please review
  SYS_OUTDOOR_TODAY: 'Today {min}° – {max}°', // draft, please review
  SYS_HUMIDITY: 'Humidity', // draft, please review
  SYS_NO_ACTIVE_FAULTS: 'No active faults', // draft, please review
  SYS_FAULT_RESET: 'Reset fault',
  SYS_FAULT_RESET_SENT:
    'Reset sent. If the cause is still there, the fault comes back.',
  SYS_ACTIVE_FAULT: 'Active fault: {code}', // draft, please review
  SYS_AWAY: 'Away & Holidays', // draft, please review
  SYS_AWAY_SET: 'I am away', // draft, please review
  SYS_AWAY_BACK: 'I am back', // draft, please review
  SYS_AWAY_ACTIVE: 'Away mode is on', // draft, please review
  SYS_AWAY_PLANNED: 'Holiday dates are set', // draft, please review
  SYS_AWAY_NONE: 'No away or holiday dates', // draft, please review
  SYS_AWAY_EMPTY: 'Not set', // draft, please review
  SYS_AWAY_FROM: 'From', // draft, please review
  SYS_AWAY_TO: 'To', // draft, please review
  SYS_AWAY_CLEAR: 'Clear', // draft, please review
  SYS_AWAY_HINT:
    'Pick a start and end date. The thermostat stores them as a holiday period.', // draft, please review
  SYS_AWAY_DATE_ORDER: 'The end date must be on or after the start date.', // draft, please review
  SYS_VACATION: 'Vacation', // draft, please review
  SYS_VACATION_N: 'Vacation {0}', // draft, please review
  SYS_HOLIDAY: 'Holiday', // draft, please review
  SYS_FLOW: 'Flow', // draft, please review
  SYS_RETURN: 'Return', // draft, please review
  SYS_PRESSURE: 'System Pressure', // draft, please review
  SYS_POWER: 'Power', // draft, please review
  SYS_BURNER_ON: 'Burner Running', // draft, please review
  SYS_BURNER_OFF: 'Burner Off', // draft, please review
  SYS_DHW_HEATING: 'Being Heated', // draft, please review
  SYS_READY: 'Ready', // draft, please review
  SYS_ONE_TIME: 'One-time Charge', // draft, please review
  SYS_DHW_CHARGING: 'Charging…', // draft, please review
  SYS_NOTES: 'Notes', // draft, please review
  SYS_NOTES_SUB: 'Faults and Maintenance', // draft, please review
  SYS_LAST_FAULT: 'Last Fault', // draft, please review
  SYS_MAINT_MSG: 'Maintenance Message', // draft, please review
  SYS_NEXT_MAINT: 'Next Maintenance', // draft, please review
  SYS_FAULT_LAST: 'Last Fault / Message', // draft, please review
  SYS_FAULT_CTRL: 'Last Controller Fault', // draft, please review
  SYS_FAULT_SERVICE: 'Service Code', // draft, please review
  SYS_FAULT_ADD: 'Additional Code {0}', // draft, please review
  SYS_FAULT_CAUSE: 'Possible Cause', // draft, please review
  SYS_FAULT_FIX: 'Remedy', // draft, please review
  SYS_FAULT_CLASS: 'Fault Class', // draft, please review
  SYS_FAULT_UNKNOWN: 'Not in the Database', // draft, please review
  SYS_FAULT_SCOPE: 'Only for: {0}', // draft, please review
  SYS_FAULT_MACHINE: 'Machine translated, not reviewed.', // draft, please review
  SYS_FAULT_FALLBACK:
    'Not translated yet: this is the text of the original language.', // draft, please review
  SYS_FAULT_RAW_ONLY: 'No explanation available for this device.', // draft, please review
  SYS_FAULT_SEARCH: 'Look up a fault code', // draft, please review
  SYS_FAULT_SEARCH_HINT:
    'Enter the code and additional code from the display, e.g. H08, 6A 227 or 1018.', // draft, please review
  SYS_FAULT_SOURCE: '{0} · {1} · version {2} · {3} entries', // draft, please review
  SYS_FAULT_PACK_MISSING:
    'No explanations installed for {0} fault codes. Install the pack on the Download/Upload page; it is stored on the gateway and available in every browser.', // draft, please review
  SYS_FAULT_PACK_SHORT: 'Explanation Not Installed', // draft, please review
  SYS_FAULT_PACK_REMOVE: 'Remove', // draft, please review
  SYS_FAULT_PACK_ERROR: 'Download Failed: {0}', // draft, please review
  SYS_FAULT_PACK_DISCLAIMER:
    'The explanations come from the pack and are provided without any guarantee that they are correct or complete. Use them at your own risk and follow the documentation of your product.', // draft, please review
  SYS_FAULT_PACK_HELP:
    'Download the pack for your manufacturer and language, then install it on the Download/Upload page.', // draft, please review
  SYS_FAULT_PACK_DOWNLOAD: 'List of Packs', // draft, please review
  SYS_FAULT_PACK_FILE: 'Go to Download/Upload', // draft, please review
  SYS_FAULT_PACK_INSTALLED: 'Fault code pack installed.', // draft, please review
  SYS_FAULT_PACK_UPLOAD_HINT:
    'Explanations for the fault codes of a manufacturer: what a code means, the possible cause and what to do. A pack (.json) is stored on the gateway without a restart.', // draft, please review
  SYS_FAULT_PACK_UPLOAD_TEXT:
    'Click to select, or drop a fault code pack (.json) here', // draft, please review
  SYS_FAULT_PACK_NO_DEVICE:
    'This system has no {0} device, so the pack was not installed. A pack is only used for devices of its brand.', // draft, please review
  SYS_FAULT_PACK_NO_BRAND:
    'The pack was not installed: devices without a brand (for example {0}) cannot use it. Set the brand in Customizations (pick the device, then Rename) and install the pack again.', // draft, please review
  SYS_FAULT_NO_BRAND:
    'This device reports no brand, so its fault codes cannot be explained. Set the brand in Customizations: pick the device, then Rename.', // draft, please review
  SYS_FAULT_SET_BRAND: 'Open Customizations', // draft, please review
  CZ_NO_BRAND: 'no brand', // draft, please review
  SYS_FAULT_PACK_TITLE: 'Fault Code Packs', // draft, please review
  SYS_FAULT_PACK_UNSUPPORTED:
    "This gateway can't store fault code packs. It needs a newer firmware and a flash of at least 16 MB.", // draft, please review
  SYS_FAULT_NONE: 'No stored fault.', // draft, please review
  SYS_FAULT_UNTIL_NOW: 'until now', // draft, please review
  SYS_SEV_INFO: 'Operating Message', // draft, please review
  SYS_SEV_SERVICE: 'Service / Maintenance', // draft, please review
  SYS_SEV_WARN: 'Fault (Limited Operation)', // draft, please review
  SYS_SEV_ERROR: 'Serious Fault', // draft, please review
  SYS_SEV_UNKNOWN: 'Unknown', // draft, please review
  SYS_MAINTENANCE: 'Maintenance', // draft, please review
  REQUIRES_HARDWARE: '{0} Is Required',
  UPLOAD_FIRMWARE: 'Upload',
  GPIO_RX: 'Rx',
  GPIO_TX: 'Tx',
  GPIO_LED: 'LED',
  NTP_STATUS: 'NTP {0}',
  FLASH_MEMORY: 'Flash',
  NUM_DEVICES: '{num} {{Device|Devices}}',
  MAC_ADDRESS: 'MAC Address',
  MQTT_STATUS: 'MQTT {0}',
  ACTIVE_STATUS: '{{Active|Active|Active}}',
  INACTIVE_STATUS: '{{Inactive|Inactive|Inactive}}',
  CONNECTED_STATUS: 'Connected',
  DISCONNECTED_STATUS: 'Disconnected',
  MQTT_HEARTBEAT: 'Heartbeat'
};

export default en;
