import type { Translation } from '../i18n-types';

const zh: Translation = {
  LANGUAGE: '语言',
  RETRY: '重试',
  IS_REQUIRED: '{0} 为必填项',
  SIGN_IN: '登录',
  SIGN_IN_SUBTITLE: 'EMS 供暖系统网关',
  SIGN_OUT: '注销',
  USERNAME: '用户名',
  PASSWORD: '密码',
  APPLICATION_SETTINGS: '应用设置',
  AP_SETTINGS: '接入点设置',
  NETWORK_SETTINGS: '网络设置',
  NTP_SETTINGS: 'NTP 设置',
  MQTT_SETTINGS: 'MQTT 设置',
  EMS_BUS_SETTINGS: 'EMS 总线设置',
  HELP: '帮助',
  LOGGED_IN: '已登录为 {name}',
  IDLE_LOGOUT: '因长时间无操作已退出登录',
  IDLE_TIMEOUT: '无操作时退出登录',
  PLEASE_SIGNIN: '请登录以继续',
  UPLOAD_SUCCESSFUL: '上传成功',
  DOWNLOAD_SUCCESSFUL: '下载成功',
  INVALID_LOGIN: '用户名或密码错误',
  NETWORK: '网络',
  SECURITY: '安全',
  ONOFF_CAP: '开/关',
  ONOFF: '开/关',
  TYPE: '类型',
  ENTITIES: '实体',
  EXPORT: '导出',
  FAVORITES: '收藏',
  CLIENT_ID: '客户端 ID',
  DEVICE_ID: '设备 ID',
  PRODUCT_ID: '产品 ID',
  ENTITY_ID: '实体 ID',
  SENSOR_ID: '传感器 ID',
  TYPE_ID: '类型 ID',
  DEVICE: '设备',
  BRAND: '品牌',
  VERSION: '版本',
  ENTITY_NAME: '实体名称',
  VALUE: '数值',
  DEVICES: '设备',
  SENSORS: '传感器',
  AUTOMATION: '自动化',
  CONNECTIVITY: '连接',
  MAINTENANCE: '维护',
  CHANGE_VALUE: '修改数值',
  CANCEL: '取消',
  REMOVE_ALL: '全部移除',
  APPLY_CHANGES: '应用更改（{0}）',
  UPDATE: '更新',
  REMOVE: '移除',
  RESET: '重置',
  PROBLEM_UPDATING: '更新时出现问题',
  PROBLEM_LOADING: '加载时出现问题',
  ANALOG_SENSORS: '模拟传感器',
  SETTINGS: '设置',
  SETTINGS_UPDATED: '设置已更新',
  NAME_UPDATED: '名称已更新',
  SENSOR_UPDATED: '传感器已更新',
  ANALOG_SENSOR_UPDATED: '模拟传感器已更新',
  OFFSET: '偏移',
  FACTOR: '系数',
  FREQ: '频率',
  DUTY_CYCLE: '占空比',
  UNIT: '单位',
  STARTVALUE: '起始值',
  EDIT: '编辑',
  TEMP_SENSORS: '温度传感器',
  WRITE_CMD_SENT: '写入命令已发送',
  EMS_BUS_WARNING:
    'EMS 总线已断开。如果该警告在数秒后仍然存在，请检查设置和板卡配置',
  CONNECTED: '已连接',
  TX_ISSUES: '发送异常 - 请检查发送模式',
  DISCONNECTED: '已断开',
  EMS_BUS_STATUS: 'EMS {0}',
  DATA_TRAFFIC: '数据流量',
  EMS_DEVICE: 'EMS 设备',
  SUCCESS: '成功',
  FAIL: '失败',
  QUALITY: '信号质量',
  STATUS_NAMES: [
    '收到的 EMS 报文（Rx）',
    'EMS 读取（Tx）',
    'EMS 写入（Tx）',
    '温度传感器读取',
    '模拟传感器读取',
    'MQTT 发布',
    'API 调用',
    'Syslog 消息'
  ],
  NUM_DAYS: '{num} 天',
  NUM_SECONDS: '{num} 秒',
  NUM_HOURS: '{num} 小时',
  NUM_MINUTES: '{num} 分钟',
  APPLICATION: '应用',
  CUSTOMIZATIONS: '自定义',
  APPLICATION_RESTARTING: 'EMS-ESP 正在重启',
  BOARD_PROFILE: '板卡配置',
  CUSTOM: '自定义',
  GPIO_OF: '{0} GPIO',
  BUTTON: '按钮',
  TEMPERATURE: '温度',
  PHY_TYPE: '以太网 PHY 类型',
  DISABLED: '已禁用',
  TX_MODE: 'EMS 发送模式',
  EMS_BUS: 'EMS 总线',
  EMS_BUS_ID: 'EMS 总线 ID',
  HARDWARE: '硬件',
  LANGUAGE_ENTITIES: '语言（用于设备实体）',
  HIDE_LED: '关闭 LED',
  ENABLE_TELNET: '启用 Telnet 控制台',
  ENABLE_ANALOG: '启用模拟传感器',
  CONVERT_FAHRENHEIT: '将温度值转换为华氏度',
  READONLY: '启用只读模式（阻止所有发往 EMS 总线的写入命令）',
  WRITE_PROTECTION: '防止对 EMS 设备进行重复和频繁写入',
  WRITE_LIMIT: '每分钟最大写入次数（0 = 不限制）',
  WRITE_LIMIT_REFUSE: '拒绝超过限制的写入（否则仅记录警告）',
  UNDERCLOCK_CPU: '降低 CPU 主频',
  REMOTE_TIMEOUT: '远程超时',
  REMOTE_TIMEOUT_EN: '缺少室温时禁用远程控制',
  HEATINGOFF: '启动锅炉时强制关闭供暖',
  MIN_DURATION: '等待时间',
  ENABLE_SHOWER_TIMER: '启用淋浴计时器',
  ENABLE_SHOWER_ALERT: '启用淋浴提醒',
  TRIGGER_TIME: '触发时间',
  COLD_SHOT_DURATION: '冷水冲洗时长',
  FORMATTING_OPTIONS: '格式化选项',
  BOOLEAN_FORMAT_DASHBOARD: '布尔值格式（Web）',
  BOOLEAN_FORMAT_API: '布尔值格式（API/MQTT）',
  ENUM_FORMAT: '枚举格式（API/MQTT）',
  INDEX: '索引',
  ENABLE_PARASITE: '启用 1-Wire 寄生供电',
  LOG_HEX: '以十六进制记录 EMS 报文',
  ENABLE_SYSLOG: '启用 Syslog',
  LOG_LEVEL: '日志级别',
  MARK_INTERVAL: '标记间隔',
  SECONDS: '秒',
  MINUTES: '分钟',
  HOURS: '小时',
  RESTART: '重启',
  RESTART_TEXT: '需要重启 EMS-ESP 才能应用已更改的系统设置',
  RESTART_CONFIRM: '确定要重启 EMS-ESP 吗？',
  COMMAND: '命令',
  CUSTOMIZATIONS_RESTART: '所有自定义已移除，正在重启...',
  CUSTOMIZATIONS_FULL: '所选实体超出限制，请分批保存',
  CUSTOMIZATIONS_SAVED: '自定义已更新',
  CUSTOMIZATIONS_HELP_1: '选择一个设备并自定义其实体选项',
  CUSTOMIZATIONS_HELP_2: '标记为收藏',
  CUSTOMIZATIONS_HELP_3: '禁用写入操作',
  CUSTOMIZATIONS_HELP_4: '从 MQTT 和 API 中排除',
  CUSTOMIZATIONS_HELP_5: '在设备列表中隐藏',
  CUSTOMIZATIONS_HELP_6: '从内存中移除',
  SELECT_DEVICE: '选择设备',
  MODIFIED: '已修改',
  RESET_SELECTED: '重置所选',
  OPTIONS: '选项',
  NAME: '名称',
  CUSTOMIZATIONS_RESET: '确定要移除所有自定义设置吗？',
  SYSTEM_INFORMATION: '系统信息',
  HELP_INFORMATION_1: '访问在线 wiki 了解如何配置 EMS-ESP',
  HELP_INFORMATION_2: '加入我们的 Discord 服务器与社区实时交流',
  HELP_INFORMATION_3: '请求新功能或报告问题',
  HELP_INFORMATION_4: '报告问题时请附上系统信息，以便更快得到回复',
  HELP_INFORMATION_5: 'EMS-ESP 由志愿者开发。通过 Ko-fi 打赏可帮助项目持续发展',
  UPLOAD: '上传',
  DOWNLOAD: '下载',
  INSTALL: '安装',
  REINSTALL: '重新安装', // DeepL
  REINSTALL_CONFIRM: '您确定要重新安装版本 {0} 吗？', // DeepL
  FAILED: '失败',
  SYSTEM: '系统',
  SYSTEM_LOG: '系统日志',
  STATUS: '状态',
  DOWNLOAD_UPLOAD: '下载/上传',
  CLOSE: '关闭',
  COMMAND_GUEST: '访客可以运行此命令',
  TOKENS_RESET:
    '本次升级使用新的设备密钥签发访问令牌，因此现有的 API 访问令牌将不再有效。请为每个使用 API 的集成（例如 Home Assistant）创建 API 密钥，并用它代替旧令牌。',
  API_KEYS: 'API 密钥',
  API_KEYS_TEXT:
    'API 密钥允许 Home Assistant 和脚本等集成使用 API。请在请求头 "Authorization: Bearer <key>" 中发送密钥。只读密钥可以读取数值并运行访客可运行的命令，读写密钥可以通过 API 执行管理员可以执行的所有操作。',
  API_KEY_ACCESS: '访问权限',
  API_KEY_READ: '只读',
  API_KEY_READ_WRITE: '读写',
  API_KEY_SHOW_ONCE: '请立即复制并妥善保存此密钥，它不会再次显示。',
  CREATED: '创建时间',
  COPY: '复制',
  COPIED: '已复制',
  USE: '使用',
  FACTORY_RESET: '恢复出厂设置',
  SYSTEM_FACTORY_TEXT_DIALOG: '确定要将 EMS-ESP 恢复为出厂默认设置吗？',
  STABLE: '稳定版',
  DEVELOPMENT: '开发版',
  UPTIME: '系统运行时间',
  LAST_RESTART: '上次重启',
  RESET_REASON_POWER_ON: 'Power on',
  RESET_REASON_EXT: 'Reset pin',
  RESET_REASON_SW: 'Software restart',
  RESET_REASON_CRASH: 'Crash',
  RESET_REASON_INT_WDT: 'Interrupt watchdog',
  RESET_REASON_TASK_WDT: 'Task watchdog',
  RESET_REASON_WDT: 'Watchdog',
  RESET_REASON_DEEPSLEEP: 'Deep sleep wake-up',
  RESET_REASON_BROWNOUT: 'Brownout',
  RESET_REASON_SDIO: 'SDIO reset',
  RESET_REASON_USB: 'USB reset',
  RESET_REASON_JTAG: 'JTAG reset',
  POWER_AND_RESET: '电源与重启',
  FREE_MEMORY: '可用内存',
  BUFFER_SIZE: '最大缓冲区大小',
  COMPACT: '压缩',
  SUMMARY: '摘要',
  SHOW_MORE: '再显示 {n} 项',
  SHOW_LESS: '收起',
  COREDUMP: '崩溃转储',
  DOWNLOAD_SYSTEM_BACKUP: '系统备份',
  ERROR: '发生意外错误，请重试',
  TIME_SET: '时间已设置',
  MANAGE_USERS: '管理用户',
  USER_WARNING: '必须至少配置一个管理员用户',
  ADD: '添加',
  TELNET_ENABLED:
    'Telnet 控制台已启用。Telnet 不加密，如果不使用，请在应用设置中关闭它。',
  TOO_MANY_LOGINS: '登录失败次数过多，请几分钟后重试',
  PASSWORD_KEEP: '留空则保持当前密码',
  SETUP_TITLE: '设置密码',
  SETUP_TEXT: '此设备仍在使用出厂密码，请先设置您自己的密码再继续。',
  SETUP_ADMIN_PASSWORD: '{name} 的新密码',
  SETUP_AP_PASSWORD: '新的接入点密码',
  SETUP_AP_REQUIRED:
    '尚未设置 Wi-Fi 网络，因此只能通过接入点进入。8-63 个字符，下次启动接入点时生效。',
  SETUP_AP_OPTIONAL:
    '推荐设置。8-63 个字符，下次启动接入点时生效。留空则保持当前密码。',
  SETUP_AP_DEFAULT: '接入点仍在使用出厂密码，请在接入点设置中设置您自己的密码。',
  SETUP_VIEW_USER: '可选：添加一个只读的访客用户。',
  NETWORK_CORS_ORIGIN_HELP:
    '允许从浏览器调用 API 的网址，例如 http://homeassistant.local:8123',
  NETWORK_CORS_WILDCARD:
    '使用 * 时，您网络中任何在浏览器中打开的网站都可以调用 API。请改为设置确切的地址。',
  NETWORK_ALLOWED_HOSTS: '允许的主机名',
  NETWORK_ALLOWED_HOSTS_HELP:
    '此设备可以在浏览器中使用的其他名称，例如 ems-esp.fritz.box 或反向代理名称。其 IP 地址、主机名和 hostname.local 始终可用',
  NOT_ENABLED: '未启用',
  MQTT_ERRORS: 'MQTT 错误',
  DISCONNECT_REASON: '断开原因',
  MQTT_BASE_TOPIC: '基础主题',
  LAST_DISCONNECT: '上次断开',
  CONNECTED_SINCE: '连接自',
  ENABLE_MQTT: '启用 MQTT',
  BROKER: 'Broker',
  BASE_TOPIC: '基础主题',
  MQTT_FORMAT: '主题/载荷格式',
  MQTT_NEST_1: '嵌套在单个主题中',
  MQTT_NEST_2: '作为独立主题',
  MQTT_RESPONSE: '将命令输出发布到 `response` 主题',
  MQTT_PUBLISH_TEXT_1: '数值变化时发布单值主题',
  MQTT_PUBLISH_TEXT_2: '发布到命令主题（ioBroker）',
  MQTT_PUBLISH_TEXT_3: '启用 MQTT 自动发现',
  MQTT_PUBLISH_TEXT_4: '自动发现主题的前缀',
  MQTT_PUBLISH_TEXT_5: '自动发现类型',
  MQTT_INPUT_NUMBER_FORMAT: '数字输入格式',
  MQTT_PUBLISH_INTERVALS: '发布间隔',
  MQTT_INT_BOILER: '锅炉和热泵',
  MQTT_INT_THERMOSTATS: '温控器',
  MQTT_INT_SOLAR: '太阳能模块',
  MQTT_INT_MIXER: '混水模块',
  MQTT_INT_WATER: '水模块',
  MQTT_QUEUE: 'MQTT 队列',
  DEFAULT: '默认',
  MQTT_ENTITY_FORMAT: '实体 ID 格式',
  MQTT_ENTITY_FORMAT_0: '单实例，长名称（v3.4）',
  MQTT_ENTITY_FORMAT_1: '单实例，短名称',
  MQTT_ENTITY_FORMAT_2: '多实例，短名称',
  MQTT_CLEAN_SESSION: '设置 Clean Session',
  MQTT_RETAIN_FLAG: '始终设置 Retain 标志',
  MQTT_COMMANDS: '通过 MQTT 接收的命令',
  MQTT_COMMANDS_0: '关闭，仅读取数值',
  MQTT_COMMANDS_1: '修改数值并运行命令',
  MQTT_COMMANDS_2: '全部，包括系统命令',
  INACTIVE: '未激活',
  ACTIVE: '激活',
  UNKNOWN: '未知',
  SET_TIME: '设置时间',
  SET_TIME_TEXT: '在下方输入本地日期和时间以设置时间',
  LOCAL_TIME: '本地时间',
  UTC_TIME: 'UTC 时间',
  ENABLE_NTP: '启用 NTP',
  NTP_SERVER: 'NTP 服务器',
  TIME_ZONE: '时区',
  ACCESS_POINT: '接入点',
  AP_PROVIDE: '启用接入点',
  AP_PROVIDE_TEXT_2: '未找到网络连接时',
  AP_PROVIDE_TEXT_3: '从不',
  AP_PREFERRED_CHANNEL: '首选信道',
  AP_HIDE_SSID: '隐藏 SSID',
  AP_CLIENTS: '接入点客户端',
  AP_MAX_CLIENTS: '最大客户端数',
  AP_LOCAL_IP: '本地 IP',
  IDLE: '空闲',
  SCAN_AGAIN: '重新扫描',
  NETWORK_NO_WIFI: '未找到 Wi-Fi 网络',
  NETWORK_BLANK_BSSID: '留空则仅使用 SSID',
  TX_POWER: '发送功率',
  HOSTNAME: '主机名',
  NETWORK_DISABLE_SLEEP: '禁用 Wi-Fi 省电模式',
  NETWORK_LOW_BAND: '使用较低的 Wi-Fi 带宽',
  NETWORK_USE_DNS: '启用 mDNS 服务',
  NETWORK_ENABLE_CORS: '启用 CORS',
  NETWORK_CORS_ORIGIN: 'CORS 来源',
  NETWORK_FIXED_IP: '使用固定 IP 地址',
  NETWORK_GATEWAY: '网关',
  NETWORK_SUBNET: '子网掩码',
  NETWORK_DNS: 'DNS 服务器',
  ADDRESS_OF: '{0} 地址',
  ADMINISTRATOR: '管理员',
  GUEST: '访客',
  NEW: '新建',
  NEW_ENTITY_NAME: '新实体名称',
  MIN: '最小值',
  MAX: '最大值',
  BLOCK_NAVIGATE_1: '有未保存的更改',
  BLOCK_NAVIGATE_2: '如果离开此页面，未保存的更改将会丢失。确定要离开吗？',
  UPLOAD_ABORTED: '上传已中止',
  BLOCK_BUSY_1: '仍在处理中',
  BLOCK_BUSY_2: '现在离开此页面将停止该操作。确定要离开吗？',
  DISCARD: '放弃',
  COMMANDS_UPDATED: '命令已更新',
  V_REQUIRED: '必填',
  V_BETWEEN: '必须介于 {min} 和 {max} 之间',
  V_MAX_CHARS: '不得超过 {max} 个字符',
  V_CHARS: '必须为 {min}–{max} 个字符',
  V_IN_USE: '已被使用',
  V_IP: '必须是 IP 地址',
  V_HOSTNAME: '必须是有效的主机名',
  V_IP_OR_HOSTNAME: '必须是 IP 地址或主机名',
  V_NAME: '最多 {max} 个字符：字母、数字或 _',
  V_USERNAME: '最多 {max} 个字符：字母、数字、_ 或 .',
  V_DAY: '至少选择一天',
  V_HEX: '必须是十六进制数',
  V_FINGERPRINT: '必须是 SHA-1 指纹（40 个十六进制数字）',
  V_EXAMPLE: '格式必须类似 {example}',
  V_NOT_DEFAULT: '请选择其他密码',
  ZERO_DISABLES: '0 表示关闭',
  MINUS_ONE_DISABLES: '-1 表示关闭',
  LED_TYPE: 'LED 类型',
  PHY_POWER: 'PHY 电源',
  PHY_CLOCK: 'PHY 时钟',
  AUTO: '自动',
  PORT: '端口',
  TIMEOUT: '超时',
  HOST: '主机',
  SMTP_SERVER: 'SMTP 服务器',
  KEEP_ALIVE: '保持连接',
  MQTT_REFRESH: '刷新 MQTT',
  MQTT_REFRESHED: 'MQTT 已刷新',
  MQTT_R_USER: '用户断开连接',
  MQTT_R_TCP: 'TCP 连接已关闭',
  MQTT_R_PROTOCOL: '协议版本不被接受',
  MQTT_R_ID: '客户端 ID 被拒绝',
  MQTT_R_SERVER: '服务器不可用',
  MQTT_R_CREDENTIALS: '凭据格式错误',
  MQTT_R_AUTH: '未授权',
  MQTT_R_FINGERPRINT: 'TLS 指纹不匹配',
  GPIO_INVALID: 'GPIO 设置无效',
  CONNECTED_VIA: '通过 {0} 连接',
  NETWORK_NOT_FOUND: '未找到网络',
  CONNECTION_FAILED: '连接失败',
  CONNECTION_LOST: '连接已丢失',
  AP_LINGERING: '等待空闲',
  NONE: '无',
  LOG_NO_CONNECTION: '无法连接到日志服务',
  CHECK_SYSTEM_LOG: '请检查系统日志以了解可能的原因',
  VALUE_TYPE: '数值类型',
  DEFAULT_VALUE: '默认值',
  DEFAULT_NAME: '默认名称',
  ALWAYS_OFF: '始终关闭',
  ALWAYS_ON: '始终开启',
  NO_DATA:
    '尚无收藏的实体。请在{customizations}中标记，或在{devices}中查看所有实体。',
  STAY: '留下',
  LEAVE: '离开',
  MENU: '菜单',
  MORE: '更多',
  SHOW_PASSWORD: '显示密码',
  STATUS_RUNNING: 'EMS-ESP 正在运行',
  NUM_ERRORS: '{num} 个错误',
  NUM_WARNINGS: '{num} 个警告',
  LOG_SINCE_START: '自重启以来：', // draft, please review
  LOG_LATEST: '最近 {time}：{text}', // draft, please review
  HEAP: '堆内存',
  METER_USED: '已使用 {used} / {total} {unit}',
  MAX_BLOCK: '最大连续块 {num} KB',
  MAX_BLOCK_HELP:
    '最大连续块是一次可分配的最大堆内存块。低于 40 KB 时，Web 界面和 MQTT 可能会失败。',
  FLASH_CHIP: 'Flash 芯片',
  FILE_SYSTEM: '文件系统',
  DETAILS: '详情',
  RECONNECTS: '重连次数',
  CONNECTS: '连接次数',
  ACTIVITY_HELP:
    '少量 Rx 失败是正常的。Tx 失败很多通常意味着锅炉的发送模式设置不正确。',
  PAUSE: '暂停',
  RESUME: '继续',
  LOG_PAUSED: '已暂停，新的日志行已暂存：{num}',
  CLEAR: '清除',
  FILTER_LINES: '过滤日志行',
  SCHEDULER: '计划任务',
  SCHEDULER_HELP_1: '通过添加定时事件来自动执行命令',
  SCHEDULER_HELP_2: '在启动时',
  SCHEDULE: '定时',
  TIME: '时间',
  TIMER: '计时器',
  ONCHANGE: '数值变化时',
  CONDITION: '条件',
  SCHEDULE_UPDATED: '定时已更新',
  CUSTOM_ENTITIES: '自定义实体',
  ENTITIES_HELP_1: '定义自定义 EMS 实体或动态用户变量',
  ENTITIES_UPDATED: '实体已更新',
  WRITEABLE: '可写',
  SHOWING: '显示',
  SEARCH: '搜索',
  CERT: 'CA 证书（PEM）',
  ENABLE_TLS: '启用 TLS',
  TLS_CHECK: '验证 Broker 的方式',
  TLS_CHECK_CA: 'CA 证书',
  TLS_CHECK_FINGERPRINT: '证书指纹（SHA-1）',
  TLS_CHECK_NONE: '不验证',
  TLS_NOT_CHECKED: '连接已加密，但未验证 Broker，因此网络中的其他设备可能冒充它',
  TLS_CA_NEEDS_TIME: '证书日期检查需要正确的设备时间 - 启用 NTP，或手动设置时间', // DeepL
  ON: '开',
  OFF: '关',
  POLARITY: '极性',
  ACTIVEHIGH: '高电平有效',
  ACTIVELOW: '低电平有效',
  UNCHANGED: '保持不变',
  SECURITY_1: '添加或删除用户',
  DOWNLOAD_UPLOAD_1: '下载和上传设置',
  MODULES: '模块',
  MODULES_1: '启用或停用外部模块',
  NETWORK_DESC: 'Wi-Fi、以太网和主机名',
  AP_DESC: '用于设置和备用访问的自有热点',
  MQTT_DESC: 'Broker、主题和自动发现',
  APPLICATION_DESC: 'EMS 总线、板卡、传感器和格式化',
  NTP_DESC: '时间服务器和时区',
  FIRMWARE_DESC: '版本、更新和恢复',
  MODULES_UPDATED: '模块已更新',
  MODULES_NONE: '未检测到外部模块',
  RENAME: '重命名',
  ENABLE_MODBUS: '启用 Modbus',
  VIEW_LOG: '查看日志以诊断问题',
  SERVICES: '服务',
  ALLVALUES: '所有数值',
  WAIT_FIRMWARE: '固件正在上传和安装',
  INSTALL_VERSION: '即将安装版本 {0}',
  UPDATE_AVAILABLE: '有可用更新',
  LATEST_VERSION: '您正在使用最新的 {0} 固件版本',
  PLEASE_WAIT: '请稍候',
  RESTARTING_PRE: '启动中',
  RESTARTING_POST: '准备中',
  AUTO_SCROLL: '自动滚动',
  DASHBOARD: '仪表板',
  DEVELOPER_MODE: '开发者模式',
  DISABLE_RESET: '禁用恢复出厂设置',
  AUTO_FW_CHECK: '自动检查固件更新',
  BYTES: '字节',
  BITMASK: '位掩码',
  DUPLICATE: '复制',
  DASHBOARD_1:
    '此处显示所有已激活并标记为收藏的 EMS 实体，以及所有自定义实体、计划任务和外部传感器数据。',
  NO_GPIO: '未找到可用的 GPIO',
  PLATFORM: '平台',
  RELEASE_TYPE: '发布类型',
  FIRMWARE_VERSION_INFO: '固件版本信息',
  USER_PROFILE: '用户配置',
  ONLINE_HELP: '在线帮助',
  UPGRADE_IMPORTANT_MESSAGES: '升级重要提示',
  UPGRADE_IMPORTANT_MESSAGES_2:
    '您正在升级到新的主版本。建议先进行系统备份，并查看在线帮助了解不兼容的变更。',
  UPGRADE_IMPORTANT_MESSAGES_3:
    '3.10 版本包含不兼容的安全变更。请先进行系统备份：升级后密码将以哈希形式存储，旧版本无法读取，因此回退时需要此备份。之后每次 API 调用都需要 API 密钥，Home Assistant 等集成必须相应更新。继续之前请阅读在线帮助中的不兼容变更说明。',
  WARNING_SYSTEM_BACKUP:
    '这将创建完整系统配置和设置的备份。除非在下方勾选包含，否则不会保存密码和密钥；恢复备份时会保留设备上现有的密码。命令始终会包含在内，且可能含有凭据，请谨慎分享。是否继续？',
  BACKUP_INCLUDE_SECRETS: '包含密码和密钥（恢复到新设备时需要）',
  TEST_EMAIL_SUCCESSFUL: '测试邮件发送成功',
  SYSTEM_NAME: '系统名称',
  COMMANDS: '命令',
  COMMANDS_HELP_1:
    '在下方定义可复用的命名命令。可以从控制台、API/MQTT 执行，或由计划任务引用',
  COMMAND_EXECUTED: '命令执行成功',
  PROFILES: '配置',
  PROFILE: '配置',
  PROFILES_HELP_1:
    '在下方定义命名的设置组合。调度器可一次应用整个配置；每一步都是带值的命令',
  PROFILES_UPDATED: '配置已更新',
  PROFILE_EXECUTED: '配置已执行',
  PROFILE_GUEST: '访客可运行此配置',
  PROFILE_NONE: '未找到配置',
  PROFILE_STEPS: '步骤',
  PROFILE_STEP_N: '步骤 {num}',
  ADD_PROFILE: '添加配置',
  EDIT_PROFILE: '编辑配置',
  ADD_STEP: '添加步骤',
  MOVE_UP: '上移',
  MOVE_DOWN: '下移',
  TARGET: '目标',
  SCHEDULER_NO_PROFILES: '请先在配置页面添加配置',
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
  ALERT_EMAIL_DISABLED: '请先在应用设置中启用电子邮件', // DeepL
  ALERT_MQTT_DISABLED: '请先在 MQTT 设置中启用 MQTT', // DeepL
  ALERT_WEBHOOK_DISABLED: '请先启用上方的 webhook', // DeepL
  CHANNEL_EMAIL: 'Email',
  CHANNEL_MQTT: 'MQTT message',
  CHANNEL_WEBHOOK: 'Webhook',
  MESSAGE_TRIG: 'Triggered message (optional)',
  MESSAGE_REST: 'Restored message (optional)',
  WEBHOOK: 'Webhook',
  WEBHOOK_HELP: 'Shared URL used by alerts that enable the webhook channel',
  WEBHOOK_URL: 'Webhook URL',
  ENABLE_WEBHOOK: 'Enable Webhook',

  SPOT_PRICE: 'Spot Price', // DeepL
  SPOT_PRICE_HELP:
    'Fetch day-ahead electricity prices and apply a Profile when a scenario matches', // DeepL
  SPOT_PRICE_DISCLAIMER:
    'You are responsible for comfort; the price feed is third-party; failed fetches leave settings unchanged', // DeepL
  ENABLE_SPOT_PRICE: 'Enable Spot Price', // DeepL
  PRICE_REGION: 'Region', // DeepL
  PRICE_VAT: 'VAT %', // DeepL
  PRICE_MARKUP: 'Markup (per kWh)', // DeepL
  PRICE_PROVIDER: 'Provider', // DeepL
  PRICE_PROVIDER_URL:
    'URL: https://api.energy-charts.info/price?bzn={region}&start=YYYY-MM-DD&end=YYYY-MM-DD', // DeepL
  PRICE_PROVIDER_FORMAT:
    'Format: day-ahead EUR/MWh (shown as EUR/kWh after VAT and markup)', // DeepL
  PRICE_SHADOW: 'Shadow Mode (log only)', // DeepL
  PRICE_SHADOW_HELP: 'Log the winning scenario without applying a Profile', // DeepL
  PRICE_SETTINGS_UPDATED: 'Price Settings Updated', // DeepL
  PRICE_FETCH_NOW: 'Fetch Now', // DeepL
  PRICE_FETCH_QUEUED: 'Price fetch queued', // DeepL
  PRICE_CURRENT: 'Current', // DeepL
  PRICE_AVERAGE: 'Average', // DeepL
  PRICE_RANK: 'Rank', // DeepL
  PRICE_MIN: 'Min', // DeepL
  PRICE_MAX: 'Max', // DeepL
  PRICE_LAST_FETCH: 'Last Fetch', // DeepL
  PRICE_UNDER: 'Price Under', // DeepL
  PRICE_OVER: 'Price Over', // DeepL
  PCT_OVER_AVG: '% Over Day Average', // DeepL
  PCT_UNDER_AVG: '% Under Day Average', // DeepL
  AMONG_LOWEST_N: 'Among Lowest N Hours', // DeepL
  AMONG_HIGHEST_N: 'Among Highest N Hours', // DeepL
  SCENARIOS: 'Scenarios', // DeepL
  SCENARIO: 'Scenario', // DeepL
  SCENARIOS_HELP:
    'Ordered rules that pick a Profile from the current price. Keep a final catch-all for normal operation', // DeepL
  SCENARIOS_UPDATED: 'Scenarios Updated', // DeepL
  SCENARIO_NONE: 'No Scenarios Found', // DeepL
  ADD_SCENARIO: 'Add Scenario', // DeepL
  EDIT_SCENARIO: 'Edit Scenario', // DeepL
  SCENARIO_PREVIEW: 'Preview Today', // DeepL
  SCENARIO_PREVIEW_TITLE: 'Preview - {date}', // DeepL
  SCENARIO_RUN_OK: 'Scenario evaluated', // DeepL
  SCENARIO_DAYS: 'Days', // DeepL
  SCENARIO_DAYS_ALWAYS: 'Always', // DeepL
  SCENARIO_DAYS_WEEKDAYS: 'Weekdays', // DeepL
  SCENARIO_DAYS_WEEKEND: 'Weekend', // DeepL
  CONDITIONS: 'Conditions', // DeepL
  ADD_CONDITION: 'Add Condition', // DeepL
  HOUR: 'Hour', // DeepL
  PRICE: 'Price', // DeepL
  TEST: 'Test',
  RUN: '运行',
  INTERNET_CONNECTION_CHECK: '正在在线检查可用版本',
  UPLOAD_BACKUP_TEXT: '点击选择，或将备份文件（.json）拖放到此处',
  UPLOAD_FIRMWARE_TEXT: '点击选择，或将固件 .bin/.md5 文件拖放到此处',
  UPLOAD_MD5_RECEIVED: '已收到摘要，现在上传固件 .bin 文件',
  UPLOAD_MD5_MATCHED: 'MD5 校验通过，正在安装固件...',
  UPLOAD_NOT_OFFICIAL: '这不是官方 EMS-ESP 构建。只安装您信任的固件',
  UPLOAD_NOT_OFFICIAL_HELP: '关于官方和自定义构建',
  UPLOAD_INSTALL_ANYWAY: '仍然安装',
  OFFICIAL_BUILD: '官方构建',
  CUSTOM_BUILD: '自定义构建',
  USING_CUSTOM_FIRMWARE: '您正在使用自定义构建的固件',
  PASSWORD_CONFIRM_TITLE: '请再次输入密码',
  PASSWORD_CONFIRM_TEXT:
    '为了您的安全，请在进行此更改前输入密码。5 分钟内不会再次询问。',
  PASSWORD_CONFIRM_BUTTON: '确认',
  PASSWORD_WRONG: '密码错误',
  PASSWORD_NOT_CONFIRMED: '已取消，未输入密码',
  RECOVERY_APP: '恢复应用',
  RECOVERY_NOT_INSTALLED: '未安装',
  RECOVERY_INSTALLED: '恢复固件已安装',
  RESTART_INTO_RECOVERY: '重启进入恢复应用',
  RECOVERY_NOT_FOUND: '在线未找到恢复应用',
  RECOVERY_START_FAILED: '无法启动恢复应用，它可能已过时或损坏。请先安装最新版本',
  PARTITION_START_FAILED: '无法启动此固件，它可能已损坏',
  INSTALLED_VERSIONS: '已安装版本',
  EMSESP_APP: 'EMS-ESP 应用',
  EMSESP_FIRMWARE: 'EMS-ESP Firmware',
  NO_UPDATES_AVAILABLE: '没有可用更新',
  SWITCH_TO_DEV: '切换到开发版 {0}',
  SWITCH_TO_STABLE: '切换到稳定版 {0}',
  SAVE: '保存',
  NEEDS_RESTART: '需要重启',
  CHANGED_SETTINGS: '{num} 项设置已更改',
  SAVED_RESTART: '已保存。重启 EMS-ESP 以使用新设置。',
  RESTART_NOW: '立即重启',
  COPY_FAILED: '无法复制，请选择文本并手动复制',
  DOCUMENTATION: '文档',
  COMMUNITY_CHAT: '社区聊天',
  REPORT_ISSUE: '报告问题或请求新功能',
  SUPPORT_PROJECT: '支持本项目',
  GET_HELP: '获取帮助',
  REPORT_PROBLEM: '报告问题',
  REPORT_STEP_1: '下载系统信息',
  REPORT_STEP_1_TEXT: '版本、板卡、EMS 总线状态、已连接设备和设置，不含密码',
  REPORT_STEP_2: '保存最近的日志',
  REPORT_STEP_2_TEXT: '如果问题与设备有关，请先将日志级别设置为 TRACE',
  REPORT_STEP_3: '提交 Issue 或在 Discord 上提问',
  REPORT_STEP_3_TEXT: '附上这两个文件，或将下面的简短摘要粘贴到聊天中',
  NEW_ISSUE: '新建 Issue',
  SHORT_SUMMARY: '简短摘要',
  LICENSE_TEXT: '基于 LGPL-3.0 许可证的开源项目',
  ADMIN_ACCESS_TEXT: '完全访问设置、设备和 API',
  GUEST_ACCESS_TEXT: '可以查看数值并运行访客可运行的命令',
  LANGUAGE_BROWSER_ONLY: '仅更改此浏览器',
  LANGUAGE_ENTITIES_HINT: 'MQTT 和 API 中设备实体名称的语言在以下位置设置：',
  ADMINISTRATION: '管理',
  API_KEYS_SHORT: '用于 Home Assistant 和脚本的密钥',
  ADDRESSES: '地址',
  SEARCH_SETTINGS: '搜索设置',
  NO_SETTINGS_MATCH: '没有与搜索匹配的设置',
  GENERAL: '常规',
  BOARD: '板卡',
  ADVANCED: '高级',
  EMS_BUS_DESC: 'EMS-ESP 如何与您的供暖系统通信。',
  BOARD_DESC: '引脚来自板卡配置。要自行设置，请开启开发者模式并选择自定义。',
  FORMAT_DESC: '数值在 Web 界面以及 MQTT/API 载荷中的显示方式。',
  BOARD_PINS: '来自配置的引脚',
  ENABLE_EMAIL: '启用电子邮件通知',
  SEND_TEST_EMAIL: '发送测试邮件',
  EMAIL_FROM: '发件人',
  EMAIL_TO: '收件人',
  EMAIL_SUBJECT: '主题',
  WIFI_SCAN: 'Wi-Fi 扫描',
  SCAN: '扫描',
  NETWORKS_NEARBY: '附近的网络',
  SIGNAL: '信号',
  CHANNEL: '信道',
  WIFI_OPEN: '开放',
  WIFI_SAVED: '已保存',
  NETWORK_ETHERNET_INFO: '当前通过以太网连接（{ip}）。Wi-Fi 仅在没有网线时使用。',
  HOSTNAME_ACCESS: '主机名和访问',
  IP_ADDRESS: 'IP 地址',
  NETWORK_ETH_10MBIT: '强制 10 Mbit 半双工',
  NETWORK_ETH_10MBIT_HELP: '仅用于有问题的交换机或长网线',
  NETWORK_DISABLE_SLEEP_HELP: '更稳定，但功耗略高',
  NETWORK_MDNS_HELP: '可通过 mDNS 以 {host}.local 访问',
  NETWORK_FIXED_IP_HELP: '否则使用 DHCP',
  NETWORK_CORS_HELP: '仅当其他网页调用 API 时需要',
  NTP_TIME_ON_DEVICE: 'EMS-ESP 上的时间',
  NTP_TIME_SERVER: '时间服务器',
  NTP_THERMOSTAT_CLOCK: '温控器时钟',
  NTP_THERMOSTAT_SYNC: '设置温控器时钟',
  NTP_THERMOSTAT_SYNC_HELP: '设置 EMS 温控器的日期和时间',
  NTP_THERMOSTAT_SYNC_1: '开启，使用 EMS-ESP 时区',
  NTP_THERMOSTAT_SYNC_2: '开启，使用独立时区',
  NTP_THERMOSTAT_TZ: '温控器时区',
  MQTT_PREVIEW: '发布内容',
  MQTT_PREVIEW_CMD: '作为命令接受',
  MQTT_PREVIEW_RESPONSE: '命令输出',
  MQTT_BEHAVIOUR: '行为',
  MQTT_TOPICS: '主题和载荷',
  MQTT_DISCOVERY: '自动发现',
  MQTT_INTERVALS_HELP: '发布之间的秒数，0 = 每次变化时发布。',
  MQTT_SINGLE_NO_DISCOVERY: '开启自动发现时不可用',
  MQTT_DISCOVERY_NO_SINGLE: '开启单值主题时不可用',
  MQTT_DISCOVERY_HELP: '自动在 Home Assistant 或 Domoticz 中创建实体',
  MQTT_ENTITY_FORMAT_WARN: '更改此项会重命名 Home Assistant 中的所有实体',
  USERS: '用户',
  USERS_TEXT: '管理员可以更改所有内容。访客可以查看，并运行标记为访客可用的命令。',
  ADD_USER: '添加用户',
  EDIT_USER: '编辑用户',
  ROLE: '角色',
  ROLE_ADMIN: '管理员',
  ROLE_GUEST: '访客',
  ADMIN: '管理员',
  YOU: '您',
  NEW_PASSWORD: '新密码',
  UNSAVED_CHANGES: '{num} 项未保存的更改',
  CREATE_KEY: '创建密钥',
  NEW_API_KEY: '新建 API 密钥',
  NO_API_KEYS: '尚无 API 密钥',
  API_KEYS_LIMIT: '最多可以有 {num} 个密钥。',
  REVOKE: '撤销',
  REVOKE_KEY: '撤销 API 密钥',
  REVOKE_KEY_TEXT: '任何使用 "{name}" 的内容都会立即停止工作。',
  MODULES_TEXT: '此固件内置的可选功能。在此开启或关闭。',
  BY_AUTHOR: '作者：{name}',
  LICENSE_KEY: '许可证密钥',
  MODULE_ACTIVATED: '已激活',
  MODULE_PENDING: '等待激活',
  ENABLED: '已启用',
  UNDO: '撤销',
  FW_UPDATES: '更新',
  FW_VERSION_AVAILABLE: '{version} 可用',
  FW_RELEASE_NOTES: '发行说明',
  FW_UPDATES_OFFLINE: '无法在线检查新版本。EMS-ESP 需要互联网连接才能执行此操作。',
  FW_RESTART_RESET: '重启并重置',
  FW_RECOVERY_TEXT:
    '重启进入恢复应用？它会连接到您的网络，并启动自己的接入点，您可以在那里上传固件。',
  FW_SIZE: '大小',
  FW_INSTALL_DATE: '安装于',
  FW_UPLOAD_FAILED: '上传失败：文件类型错误或固件不适用于此板卡',
  FILE_TYPE_INVALID: '不支持此文件类型，请选择 {types} 文件',
  WHO_CAN_RUN: '谁可以运行',
  CMD_NONE: '未找到命令',
  CMD_NONE_MATCH: '没有与搜索匹配的命令',
  SCHEDULE_NONE: '未找到计划任务',
  SCHEDULE_NONE_MATCH: '没有与搜索匹配的计划任务',
  CE_NONE: '未找到实体',
  CE_ALL: '全部',
  CE_STORAGE: '存储位置',
  CE_SOURCE: '来源',
  CE_EMS_SOURCE: '设备 {device} · 报文 {type} · 偏移 {offset}',
  CE_RAM_TEXT: '重启前保留',
  CE_NVS_TEXT: '重启后保留',
  CE_EXCLUDED: '不在 API/MQTT 中',
  SEARCH_SENSORS: '搜索名称、ID 或 GPIO',
  NO_SENSORS: '未找到传感器',
  NO_SENSORS_MATCH: '没有与搜索匹配的传感器',
  SENSORS_HELP_1: '管理连接到此设备的温度探头和模拟传感器', // DeepL
  TEMP_SENSORS_HELP: '自动检测。单击传感器可重命名或设置偏移量',
  FREE_GPIOS: '可用 GPIO',
  SYSTEM_SENSOR: '系统传感器',
  MASK_FAVORITE: '收藏',
  MASK_READONLY: '写入已禁用',
  MASK_NO_API: '不在 MQTT/API',
  MASK_HIDDEN: '隐藏',
  MASK_REMOVED: '已移除',
  FILTER_ALL: '全部',
  NUM_SELECTED: '已选择：{num}',
  ALL_SHOWN: '已全部显示：{num}',
  BULK_HINT: '这些按钮会更改已勾选的行；若未勾选，则更改当前显示的所有行。',
  CLEAR_SELECTION: '清除选择',
  NO_ENTITIES_MATCH: '没有匹配的实体',
  LIMIT_HELP: '留空则使用内置限制',
  MIN_ABOVE_MAX: '最小值不能大于最大值',
  RENAME_DEVICE: '重命名设备',
  WEEKLY: '每周',
  EVERY_DAY: '每天',
  EVERY_MONTH: '每月',
  SCHEDULE_MONTHS: '月份',
  SCHEDULE_MDAY: '日期',
  SCHEDULER_NO_COMMANDS: '请先在命令页面添加命令',
  DU_SETTINGS: 'EMS-ESP 设置',
  DU_SETTINGS_TEXT:
    'EMS-ESP 设置的备份：网络、MQTT、自定义、计划任务、自定义实体和模块。上传设置或备份文件将重启 EMS-ESP。',
  HB_TITLE: '供暖设置',
  HB_TEXT:
    '保存锅炉、温控器和其他 EMS 设备的当前数值，以便日后恢复，例如更换设备后。恢复操作永远不会更改只读实体和命令。',
  HB_BACKUP: '备份供暖设置',
  HB_RESTORE: '恢复供暖设置',
  DATA_EXPORT: '数据导出',
  DATA_EXPORT_TEXT: '用于支持和分析。这些文件无法再次上传。',
  NUM_VALUES: '{num} 个数值',
  HB_NOTHING: '没有可备份的内容',
  FILE_NAME: '文件名',
  HB_NOTE: '备注（可选，恢复时会再次显示）',
  HB_INCOMPLETE:
    '尚未从总线读取的数值会被跳过。重启后请等待几分钟以获得完整的备份。',
  HB_RESTORE_TEXT: '选择供暖设置备份。在您检查更改并确认之前，不会写入任何内容。',
  HB_DROP: '点击选择，或将供暖备份文件（.json）拖放到此处',
  HB_INVALID: '这不是供暖设置备份',
  HB_OTHER_FILE: '选择其他文件',
  HB_SAME_DEVICE: '同一设备',
  HB_NOT_CONNECTED: '未连接',
  HB_OTHER_DEVICE:
    '不同设备（备份中的产品 ID 为 {backup}，当前连接的是 {now}），已跳过',
  HB_UNIT_MISMATCH: '此备份的温度单位为 {unit}。恢复前请在应用设置中更改温度单位。',
  HB_CHANGED: '已更改',
  ALL: '全部',
  HB_NOW: '当前',
  HB_BACKUP_VALUE: '备份',
  HB_NOT_AVAILABLE: '不可用',
  HB_SENDING: '正在发送',
  HB_WRITTEN: '已写入',
  HB_RESTORE_NUM: '恢复 {num} 个数值',
  RESTORE: '恢复',
  HB_CONFIRM: '要将 {num} 个数值从 {file} 写入 EMS 设备吗？',
  HB_CONFIRM_TEXT:
    '数值会逐个发送。如果某个设备拒绝其中一个，其余数值仍会继续发送。',
  HB_DONE: '已写入 {num} 个数值',
  HB_DONE_FAILED:
    '{num} 个失败。设备通常会拒绝安装人员级别的数值；详情请查看系统日志。',
  HB_NO_CHANGES: '与备份没有差异',
  HB_DIFFERENT_DEVICE: '不同设备',
  SELECT_ALL: '全选',
  DASHBOARD_EMPTY: '尚无内容可显示',
  NO_DEVICES: '尚未找到 EMS 设备',
  ADD_COMMAND: '添加命令',
  EDIT_COMMAND: '编辑命令',
  RUN_COMMAND: '运行命令',
  ADD_SCHEDULE: '添加计划任务',
  EDIT_SCHEDULE: '编辑计划任务',
  ADD_ENTITY: '添加实体',
  EDIT_ENTITY: '编辑实体',
  ADD_ANALOG_SENSOR: '添加模拟传感器',
  EDIT_ANALOG_SENSOR: '编辑模拟传感器',
  REMOVE_ANALOG_SENSOR: '移除模拟传感器',
  REMOVE_SENSOR_TEXT: '传感器 "{name}" 将立即移除。',
  EDIT_TEMP_SENSOR: '编辑温度传感器',
  INSTALL_FIRMWARE: '安装固件（{channel}）',
  PARTITION: '分区',
  PULSE: '脉冲',
  SYS_HOME: '主页', // draft, please review
  SYS_HOME_HELP: '快速概览 - 拖动卡片标题即可重新排序。其他内容请见菜单。', // draft, please review
  SYS_DASHBOARD_DRAG: '拖动以重新排序', // draft, please review
  SYS_TILE_COLLAPSE: '收起', // draft, please review
  SYS_TILE_EXPAND: '展开', // draft, please review
  SYS_CONFIRM_TITLE: '更改供暖设置？', // draft, please review
  SYS_CONFIRM_TITLE_RESET: '发送复位？', // draft, please review
  SYS_CONFIRM_TEXT: '此更改将立即发送到您的供暖系统。', // draft, please review
  SYS_CONFIRM_IRREVERSIBLE: '此操作无法撤销。', // draft, please review
  SYS_CONFIRM_SETTING: '设置', // draft, please review
  SYS_CONFIRM_CHANGE: '更改', // draft, please review
  SYS_CONFIRM_NO_ASK: '在此浏览器中不再询问', // draft, please review
  SYS_CONFIRM_SEND: '发送', // draft, please review
  SYS_CONFIRM_HELP:
    '主页上的按钮在更改供暖系统前会先询问。如果您已关闭此提示，可在此重新开启。', // draft, please review
  SYS_CONFIRM_RESET: '更改前重新询问', // draft, please review
  SYS_DASHBOARD_EDIT_LAYOUT: '编辑布局', // draft, please review
  SYS_DASHBOARD_DONE_LAYOUT: '完成', // draft, please review
  SYS_DASHBOARD_ORDER_HELP:
    '在仪表盘主页点“编辑布局”，用箭头调整卡片顺序（电脑上也可拖动标题）。收藏的值也会固定显示在对应卡片中。仅保存在本浏览器。', // draft, please review
  SYS_DASHBOARD_ORDER_RESET: '重置卡片顺序', // draft, please review
  SYS_DASHBOARD_HIDE_CARD: '隐藏卡片', // draft, please review
  SYS_DASHBOARD_SHOW_CARD: '显示卡片', // draft, please review
  SYS_SENSORS_HELP: '连接到网关的传感器。如需更改，请在主菜单中打开“传感器”。', // draft, please review
  SYS_MENU: '系统菜单', // draft, please review
  SYS_MENU_HELP: '系统中 {name} 的所有数值。', // draft, please review
  SYS_SEARCH_HELP: '所有设备中匹配的数值。', // draft, please review
  SYS_FAV_HELP: '您最重要的设备实体。点击数值旁的星标即可修改此列表。', // draft, please review
  SYS_FAV_NONE: '暂无收藏。用星标标记数值。', // draft, please review
  SYS_FAV_REMOVED: '已从收藏中移除', // draft, please review
  SYS_GROUP_HEATING: '供暖', // draft, please review
  SYS_GROUP_PLANT: '设备', // draft, please review
  SYS_GROUP_OVERVIEW: '概览', // draft, please review
  SYS_LEVEL_MOVE_ALL: '仅在“全部值”中显示', // draft, please review
  SYS_LEVEL_MOVE_NORMAL: '在“必要”视图中显示',
  SYS_LEVEL_NOW_ALL: '现在仅在“全部值”中显示', // draft, please review
  SYS_LEVEL_NOW_NORMAL: '现在也在“必要”视图中显示',
  SYS_HC: '供暖回路 {0}', // draft, please review
  SYS_DHW: '热水', // draft, please review
  SYS_AHS: '辅助加热', // draft, please review
  SYS_HS: '热源', // draft, please review
  SYS_SRC: '来源', // draft, please review
  SYS_OTHER_DEVICES: '其他设备', // draft, please review
  SYS_SERVICE: '维护与故障', // draft, please review
  SYS_ENERGY: '能耗与运行时间', // draft, please review
  SYS_ENERGY_USE: '能耗', // draft, please review
  SYS_ENERGY_TAB_TOTAL: '总计', // draft, please review
  SYS_ENERGY_TAB_HEATING: '供暖', // draft, please review
  SYS_ENERGY_TAB_GAS: '燃气', // draft, please review
  SYS_ENERGY_TAB_COOLING: '制冷', // draft, please review
  SYS_ENERGY_DOWNLOAD: '下载历史记录 (CSV)', // draft, please review
  SYS_ENERGY_DOWNLOAD_EMPTY: '暂无可下载的数据。第一天的数据将在午夜保存。', // draft, please review
  SYS_ENERGY_HIDE_DAY: '隐藏这一天', // draft, please review
  SYS_ENERGY_HIDE_DAY_TEXT:
    '要在历史记录中隐藏 {0} 吗？适用于计数器被重置或修改导致的异常峰值。再次点击该天即可重新显示。', // draft, please review
  SYS_ENERGY_SHOW_DAY: '显示这一天', // draft, please review
  SYS_ENERGY_SHOW_DAY_TEXT: '要在历史记录中重新显示 {0} 吗？', // draft, please review
  SYS_ENERGY_DAY_HIDDEN: '已隐藏', // draft, please review
  SYS_ENERGY_DELETE: '删除能量历史', // draft, please review
  SYS_ENERGY_DELETE_TEXT:
    '这将从网关删除 {0} 天和 {1} 个月的能量历史，且无法撤销。如需留存这些数值，请先下载为 CSV 文件。该文件无法再上传恢复。', // draft, please review
  SYS_ENERGY_DELETED: '能量历史已删除', // draft, please review
  SYS_ENERGY_COMPRESSOR: '压缩机', // draft, please review
  SYS_ENERGY_BOOSTER: '辅助加热', // draft, please review
  SYS_ENERGY_ENV: '环境', // draft, please review
  SYS_ENERGY_SOLAR: '太阳能', // draft, please review
  SYS_ENERGY_COP: 'COP', // draft, please review
  SYS_ENERGY_EER: 'EER', // draft, please review
  SYS_ENERGY_SUPPLIED: '供能量', // draft, please review
  SYS_ENERGY_SUPPLIED_HEAT: '供热量', // draft, please review
  SYS_ENERGY_SUPPLIED_COOL: '供冷量', // draft, please review
  SYS_ENERGY_DEFROST: '除霜能量', // draft, please review
  SYS_ENERGY_DEFROST_NOTE: '供热量为净值：除霜时从供暖回路取回的热量已扣除。', // draft, please review
  SYS_ENERGY_CUMULATIVE: '数值为自投运或控制器复位以来的累计值。', // draft, please review
  SYS_ENERGY_HISTORY: '历史', // draft, please review
  SYS_ENERGY_HISTORY_DAY: '日', // draft, please review
  SYS_ENERGY_HISTORY_MONTH: '月', // draft, please review
  SYS_ENERGY_HISTORY_YEAR: '年', // draft, please review
  SYS_ENERGY_HISTORY_TODAY: '今天', // draft, please review
  SYS_ENERGY_HISTORY_EMPTY: '时钟设置完成并读取到第一批能耗计数器后开始记录历史。', // draft, please review
  SYS_ENERGY_COP_WEEK: '7 日能效比 {0}', // draft, please review
  SYS_ENERGY_COP_RANGE: '时段能效比 {0}', // draft, please review
  SYS_ENERGY_EER_WEEK: '7 日制冷能效比 {0}', // draft, please review
  SYS_ENERGY_EER_RANGE: '时段制冷能效比 {0}', // draft, please review
  SYS_HP_OVERVIEW: '热泵', // draft, please review
  SYS_HP_MODE_HEAT: '按需供暖', // draft, please review
  SYS_HP_MODE_IDLE: '待机', // draft, please review
  SYS_HP_ACTIVE: '运行', // draft, please review
  SYS_HP_OFF: '关闭', // draft, please review
  SYS_HP_DEFROST: '除霜', // draft, please review
  SYS_HP_UTILITY_BLOCK: '电网封锁', // draft, please review
  SYS_HP_BLOCKED: '已封锁', // draft, please review
  SYS_SCHED_MODE_ECO: '节能', // draft, please review
  SYS_SCHED_MODE_ECOPLUS: '节能+', // draft, please review
  SYS_SCHED_MODE_COMFORT: '舒适', // draft, please review
  SYS_SCHEDULE: '时间程序', // draft, please review
  SYS_SCHEDULE_UNUSED: '手动模式下不使用', // draft, please review
  SYS_SCHEDULE_LOAD: '点按加载', // draft, please review
  SYS_SCHEDULE_HINT: '点按某天以查看或编辑切换时间。', // draft, please review
  SYS_SCHEDULE_INVALID: '请检查时间：使用唯一的 15 分钟步长。', // draft, please review
  SYS_DAY_MO: '一', // draft, please review
  SYS_DAY_TU: '二', // draft, please review
  SYS_DAY_WE: '三', // draft, please review
  SYS_DAY_TH: '四', // draft, please review
  SYS_DAY_FR: '五', // draft, please review
  SYS_DAY_SA: '六', // draft, please review
  SYS_DAY_SU: '日', // draft, please review
  SYS_OVERRIDE_UNTIL: '已设为 {temp}°，至 {time}', // draft, please review
  SYS_OVERRIDE_NEXT: '已设为 {temp}°，至下一个切换点', // draft, please review
  SYS_OVERRIDE_STOP: '停止', // draft, please review
  SYS_SEC_MODE: '运行', // draft, please review
  SYS_SEC_TEMPS: '温度', // draft, please review
  SYS_SEC_STATUS: '状态', // draft, please review
  SYS_SEC_ADVANCED: '供暖曲线与安装', // draft, please review
  SYS_SEC_MEASURE: '测量值', // draft, please review
  SYS_SEC_OTHER: '其他数值', // draft, please review
  SYS_LEVEL_NORMAL: '必要',
  SYS_NO_RESULTS: '未找到结果。请尝试显示所有数值或更换关键词。', // draft, please review
  SYS_SEARCH_PLACES: '页面和模块', // draft, please review
  SYS_NOTHING_HERE: '在“必要”级别下此处没有可显示的内容。',
  SYS_HIDDEN: '{num} 隐藏',
  SYS_SEARCH_RESULTS: '搜索结果', // draft, please review
  SYS_CHANGED_WAS: '已更改(原值:{0})', // draft, please review
  SYS_NO_DEVICES: '尚未找到设备。', // draft, please review
  SYS_ROOM_TEMP: '室温', // draft, please review
  SYS_WISH: '目标', // draft, please review
  SYS_CURRENT: '当前温度', // draft, please review
  SYS_OUTDOOR: '室外温度', // draft, please review
  SYS_OUTDOOR_TODAY: '今日 {min}° – {max}°', // draft, please review
  SYS_HUMIDITY: '湿度', // draft, please review
  SYS_NO_ACTIVE_FAULTS: '无活动故障', // draft, please review
  SYS_FAULT_RESET: '复位故障', // draft, please review
  SYS_FAULT_RESET_SENT: '复位已发送。如果原因仍然存在，故障会再次出现。', // draft, please review
  SYS_ACTIVE_FAULT: '活动故障：{code}', // draft, please review
  SYS_AWAY: '外出与假期', // draft, please review
  SYS_AWAY_SET: '我外出了', // draft, please review
  SYS_AWAY_BACK: '我回来了', // draft, please review
  SYS_AWAY_ACTIVE: '外出模式已开启', // draft, please review
  SYS_AWAY_PLANNED: '已设置假期日期', // draft, please review
  SYS_AWAY_NONE: '无外出或假期日期', // draft, please review
  SYS_AWAY_EMPTY: '未设置', // draft, please review
  SYS_AWAY_FROM: '开始', // draft, please review
  SYS_AWAY_TO: '结束', // draft, please review
  SYS_AWAY_CLEAR: '清除', // draft, please review
  SYS_AWAY_HINT: '选择开始和结束日期。恒温器会将其存为假期时段。', // draft, please review
  SYS_AWAY_DATE_ORDER: '结束日期必须不早于开始日期。', // draft, please review
  SYS_VACATION: '假期', // draft, please review
  SYS_VACATION_N: '假期 {0}', // draft, please review
  SYS_HOLIDAY: '节日', // draft, please review
  SYS_FLOW: '供水', // draft, please review
  SYS_RETURN: '回水', // draft, please review
  SYS_PRESSURE: '系统压力', // draft, please review
  SYS_POWER: '功率', // draft, please review
  SYS_BURNER_ON: '燃烧器运行中', // draft, please review
  SYS_BURNER_OFF: '燃烧器已关闭', // draft, please review
  SYS_DHW_HEATING: '正在加热', // draft, please review
  SYS_READY: '就绪', // draft, please review
  SYS_ONE_TIME: '单次加热', // draft, please review
  SYS_DHW_CHARGING: '加热中…', // draft, please review
  SYS_NOTES: '提示', // draft, please review
  SYS_NOTES_SUB: '故障与维护', // draft, please review
  SYS_LAST_FAULT: '最近故障', // draft, please review
  SYS_MAINT_MSG: '维护信息', // draft, please review
  SYS_NEXT_MAINT: '下次维护', // draft, please review
  SYS_FAULT_LAST: '最近故障/信息', // draft, please review
  SYS_FAULT_CTRL: '控制器最近故障', // draft, please review
  SYS_FAULT_SERVICE: '服务代码', // draft, please review
  SYS_FAULT_CAUSE: '可能原因', // draft, please review
  SYS_FAULT_FIX: '处理措施', // draft, please review
  SYS_FAULT_CLASS: '故障等级', // draft, please review
  SYS_FAULT_ADD: '附加代码 {0}', // draft, please review
  SYS_FAULT_UNKNOWN: '数据库中没有', // draft, please review
  SYS_FAULT_SCOPE: '仅适用于:{0}', // draft, please review
  SYS_FAULT_MACHINE: '机器翻译,未经审核。', // draft, please review
  SYS_FAULT_FALLBACK: '尚未翻译:这是原语言的文本。', // draft, please review
  SYS_FAULT_RAW_ONLY: '此设备没有可用的说明。', // draft, please review
  SYS_FAULT_SEARCH: '查询故障代码', // draft, please review
  SYS_FAULT_SEARCH_HINT: '输入显示屏上的代码和附加代码,例如 H08、6A 227 或 1018。', // draft, please review
  SYS_FAULT_SOURCE: '{0} · {1} · 版本 {2} · {3} 条', // draft, please review
  SYS_FAULT_PACK_MISSING:
    '尚未安装 {0} 故障代码的说明。请在“下载/上传”页面安装该包；它会存储在网关上，并可在每个浏览器中使用。', // draft, please review
  SYS_FAULT_PACK_SHORT: '说明未安装', // draft, please review
  SYS_FAULT_PACK_REMOVE: '移除', // draft, please review
  SYS_FAULT_PACK_ERROR: '下载失败：{0}', // draft, please review
  SYS_FAULT_PACK_DISCLAIMER:
    '说明来自代码包，不保证其准确或完整。使用风险自负，请遵循您产品的文档。', // draft, please review
  SYS_FAULT_PACK_HELP: '下载适合您的制造商和语言的包，然后在“下载/上传”页面安装。', // draft, please review
  SYS_FAULT_PACK_DOWNLOAD: '代码包列表', // draft, please review
  SYS_FAULT_PACK_FILE: '前往下载/上传', // draft, please review
  SYS_FAULT_PACK_INSTALLED: '故障代码包已安装。', // draft, please review
  SYS_FAULT_PACK_UPLOAD_HINT:
    '某个制造商故障代码的说明：代码的含义、可能的原因以及应采取的措施。包（.json）会存储在网关上，无需重启。', // draft, please review
  SYS_FAULT_PACK_UPLOAD_TEXT: '点击选择，或将故障代码包（.json）拖放到此处', // draft, please review
  SYS_FAULT_PACK_NO_DEVICE:
    '此系统中没有 {0} 设备，因此未安装该包。包仅用于其品牌的设备。', // draft, please review
  SYS_FAULT_PACK_NO_BRAND:
    '该包未安装：没有品牌的设备（例如 {0}）无法使用它。请在“自定义”中设置品牌（选择设备，然后点击“重命名”），再重新安装该包。', // draft, please review
  SYS_FAULT_NO_BRAND:
    '此设备未报告品牌，因此无法解释其故障代码。请在“自定义”中设置品牌：选择设备，然后点击“重命名”。', // draft, please review
  SYS_FAULT_SET_BRAND: '打开自定义', // draft, please review
  CZ_NO_BRAND: '无品牌', // draft, please review
  SYS_FAULT_PACK_TITLE: '故障代码包', // draft, please review
  SYS_FAULT_PACK_UNSUPPORTED:
    '此网关无法存储故障代码包。需要更新的固件和至少 16 MB 的闪存。', // draft, please review
  SYS_FAULT_NONE: '没有已存储的故障。', // draft, please review
  SYS_FAULT_UNTIL_NOW: '至今', // draft, please review
  SYS_SEV_INFO: '运行信息', // draft, please review
  SYS_SEV_SERVICE: '服务/维护', // draft, please review
  SYS_SEV_WARN: '故障(受限运行)', // draft, please review
  SYS_SEV_ERROR: '严重故障', // draft, please review
  SYS_SEV_UNKNOWN: '未知', // draft, please review
  SYS_MAINTENANCE: '维护', // draft, please review
  REQUIRES_HARDWARE: '{0} 为必填项',
  UPLOAD_FIRMWARE: '上传',
  GPIO_RX: 'Rx',
  GPIO_TX: 'Tx',
  GPIO_LED: 'LED',
  NTP_STATUS: 'NTP {0}',
  FLASH_MEMORY: 'Flash',
  NUM_DEVICES: '{num} 设备',
  MAC_ADDRESS: 'MAC 地址',
  MQTT_STATUS: 'MQTT {0}',
  ACTIVE_STATUS: '激活',
  INACTIVE_STATUS: '未激活',
  CONNECTED_STATUS: '已连接',
  DISCONNECTED_STATUS: '已断开',
  MQTT_HEARTBEAT: 'Heartbeat'
};

export default zh;
