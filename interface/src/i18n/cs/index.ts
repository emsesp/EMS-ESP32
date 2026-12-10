import type { Translation } from '../i18n-types';

const cs: Translation = {
  LANGUAGE: 'Jazyk',
  RETRY: 'Zkusit znovu',
  IS_REQUIRED: 'Pole {0} je povinné', // DeepL
  SIGN_IN: 'Přihlásit se',
  SIGN_IN_SUBTITLE: 'Brána pro topné systémy EMS',
  SIGN_OUT: 'Odhlásit se',
  USERNAME: 'Uživatelské jméno',
  PASSWORD: 'Heslo',
  APPLICATION_SETTINGS: 'Nastavení aplikace',
  AP_SETTINGS: 'Nastavení přístupového bodu',
  NETWORK_SETTINGS: 'Nastavení sítě',
  NTP_SETTINGS: 'Nastavení NTP',
  MQTT_SETTINGS: 'Nastavení MQTT',
  EMS_BUS_SETTINGS: 'Nastavení sběrnice EMS',
  HELP: 'Nápověda',
  LOGGED_IN: 'Přihlášen jako {name}',
  IDLE_LOGOUT: 'Odhlášeno z důvodu nečinnosti', // DeepL
  IDLE_TIMEOUT: 'Odhlásit při nečinnosti', // DeepL
  PLEASE_SIGNIN: 'Přihlaste se, prosím, abyste mohli pokračovat', // DeepL
  UPLOAD_SUCCESSFUL: 'Nahrání proběhlo úspěšně', // DeepL
  DOWNLOAD_SUCCESSFUL: 'Stáhnout úspěšně', // DeepL
  INVALID_LOGIN: 'Nesprávné uživatelské jméno nebo heslo', // DeepL
  NETWORK: 'Síť',
  SECURITY: 'Zabezpečení',
  ONOFF_CAP: 'ZAP/VYP',
  ONOFF: 'zapnuto/vypnuto', // DeepL
  TYPE: 'Typ',
  ENTITIES: 'entity',
  EXPORT: 'Exportovat',
  FAVORITES: 'Oblíbené',
  CLIENT_ID: 'ID klienta',
  DEVICE_ID: 'ID zařízení',
  PRODUCT_ID: 'ID produktu',
  ENTITY_ID: 'ID entity',
  SENSOR_ID: 'ID senzoru',
  TYPE_ID: 'ID typu',
  DEVICE: 'Zařízení',
  BRAND: 'Značka',
  VERSION: 'Verze',
  ENTITY_NAME: 'Název entity',
  VALUE: 'Hodnota',
  DEVICES: 'Zařízení',
  SENSORS: 'Senzory',
  AUTOMATION: 'Automatizace',
  CONNECTIVITY: 'Připojení',
  MAINTENANCE: 'Údržba',
  CHANGE_VALUE: 'Změnit hodnotu',
  CANCEL: 'Zrušit',
  REMOVE_ALL: 'Odebrat Vše',
  APPLY_CHANGES: 'Použít změny ({0})',
  UPDATE: 'Aktualizace', // DeepL
  REMOVE: 'Odstranit', // DeepL
  RESET: 'Obnovit',
  PROBLEM_UPDATING: 'Problém s aktualizací',
  PROBLEM_LOADING: 'Problém s načítáním',
  ANALOG_SENSORS: 'Analogové senzory',
  SETTINGS: 'Nastavení',
  SETTINGS_UPDATED: 'Nastavení aktualizováno',
  NAME_UPDATED: 'Název aktualizován',
  SENSOR_UPDATED: 'Senzor aktualizován',
  ANALOG_SENSOR_UPDATED: 'Analogový senzor aktualizován',
  OFFSET: 'Offset',
  FACTOR: 'Faktor',
  FREQ: 'Četnost', // DeepL
  DUTY_CYCLE: 'Pracovní cyklus',
  UNIT: 'UoM', // DeepL
  STARTVALUE: 'Počáteční hodnota',
  EDIT: 'Upravit',
  TEMP_SENSORS: 'Teplotní senzory',
  WRITE_CMD_SENT: 'Odeslán příkaz', // DeepL
  EMS_BUS_WARNING:
    'Sběrnice EMS je odpojena. Pokud toto varování přetrvává i po několika sekundách, zkontrolujte prosím nastavení a profil desky.', // DeepL
  CONNECTED: 'Připojeno',
  TX_ISSUES: 'Problémy s vysíláním – zkontrolujte režim vysílání', // DeepL
  DISCONNECTED: 'Odpojeno',
  EMS_BUS_STATUS: 'EMS {0}',
  DATA_TRAFFIC: 'Datový provoz',
  EMS_DEVICE: 'Zařízení EMS', // DeepL
  SUCCESS: 'ÚSPĚCH',
  FAIL: 'NEÚSPĚCH', // DeepL
  QUALITY: 'KVALITA',
  STATUS_NAMES: [
    'Přijaté EMS telegramy (Rx)',
    'Čtení EMS (Tx)',
    'Zápisy EMS (Tx)',
    'Čtení teplotních senzorů',
    'Čtení analogových senzorů',
    'Publikace MQTT',
    'API volání',
    'Syslog zprávy'
  ],
  NUM_DAYS: '{num} d{{ní|en|ní|ní|ní|ní}}',
  NUM_SECONDS: '{num} sek{{und|unda|undy|undy|und|und}}',
  NUM_HOURS: '{num} hod{{in|ina|iny|iny|in|in}}',
  NUM_MINUTES: '{num} minu{{t|ta|ty|ty|t|t}}',
  APPLICATION: 'Aplikace',
  CUSTOMIZATIONS: 'Přizpůsobení',
  APPLICATION_RESTARTING: 'EMS-ESP se restartuje',
  BOARD_PROFILE: 'Profil desky',
  CUSTOM: 'Vlastní',
  GPIO_OF: '{0} GPIO', // DeepL
  BUTTON: 'Tlačítko',
  TEMPERATURE: 'Teplota',
  PHY_TYPE: 'Typ Eth PHY',
  DISABLED: 'zakázáno',
  TX_MODE: 'Režim EMS Tx', // DeepL
  EMS_BUS: 'EMS Bus',
  EMS_BUS_ID: 'ID EMS Bus',
  HARDWARE: 'Hardware',
  LANGUAGE_ENTITIES: 'Jazyk (pro entity zařízení)',
  HIDE_LED: 'Skrýt LED',
  ENABLE_TELNET: 'Zapnout konzoli Telnet', // DeepL
  ENABLE_ANALOG: 'Povolit analogové senzory',
  CONVERT_FAHRENHEIT: 'Převádějte hodnoty teploty na stupně Fahrenheita', // DeepL
  READONLY:
    'Zapněte režim pouze pro čtení (blokuje všechny odchozí příkazy EMS Tx pro zápis)', // DeepL
  WRITE_PROTECTION: 'Chraňte zařízení EMS před opakovaným a častým zapisováním', // DeepL
  WRITE_LIMIT: 'Max. počet zápisů za minutu (0 = bez omezení)', // DeepL
  WRITE_LIMIT_REFUSE:
    'Zápisy přesahující limit se odmítají (v opačném případě se zaznamená pouze varování)', // DeepL
  UNDERCLOCK_CPU: 'Snižte taktovací frekvenci procesoru', // DeepL
  REMOTE_TIMEOUT: 'Časový limit pro vzdálené připojení', // DeepL
  REMOTE_TIMEOUT_EN: 'Vypnout dálkové ovládání při chybějící teplotě v místnosti', // DeepL
  HEATINGOFF: 'Spustit kotel s vypnutým nuceným vytápěním', // DeepL
  MIN_DURATION: 'Doba čekání', // DeepL
  ENABLE_SHOWER_TIMER: 'Zapnout časovač sprchy', // DeepL
  ENABLE_SHOWER_ALERT: 'Zapnout upozornění na sprchu', // DeepL
  TRIGGER_TIME: 'Čas spuštění',
  COLD_SHOT_DURATION: 'Doba trvání studeného spouštění', // DeepL
  FORMATTING_OPTIONS: 'Možnosti formátování',
  BOOLEAN_FORMAT_DASHBOARD: 'Web ve formátu Boolean', // DeepL
  BOOLEAN_FORMAT_API: 'Boolovský formát API/MQTT', // DeepL
  ENUM_FORMAT: 'Formát Enum API/MQTT', // DeepL
  INDEX: 'Rejstřík', // DeepL
  ENABLE_PARASITE: 'Zapnout napájení z 1-Wire', // DeepL
  LOG_HEX: 'Zaznamenávejte telegramy EMS v hexadecimálním formátu', // DeepL
  ENABLE_SYSLOG: 'Zapnout Syslog', // DeepL
  LOG_LEVEL: 'Úroveň protokolování',
  MARK_INTERVAL: 'Označit interval', // DeepL
  SECONDS: 'sekund', // DeepL
  MINUTES: 'minut', // DeepL
  HOURS: 'hodiny',
  RESTART: 'Restartovat', // DeepL
  RESTART_TEXT:
    'Aby se změna nastavení systému projevila, je třeba EMS-ESP restartovat', // DeepL
  RESTART_CONFIRM: 'Opravdu chcete restartovat EMS-ESP?', // DeepL
  COMMAND: 'Příkaz',
  CUSTOMIZATIONS_RESTART: 'Všechna přizpůsobení byla odstraněna. Restartuji…', // DeepL
  CUSTOMIZATIONS_FULL:
    'Počet vybraných entit překročil limit. Ukládejte prosím po částech.', // DeepL
  CUSTOMIZATIONS_SAVED: 'Aktualizovány přizpůsobení', // DeepL
  CUSTOMIZATIONS_HELP_1: 'Vyberte zařízení a přizpůsobte si možnosti entit', // DeepL
  CUSTOMIZATIONS_HELP_2: 'označit jako oblíbené',
  CUSTOMIZATIONS_HELP_3: 'zakázat akci zápisu',
  CUSTOMIZATIONS_HELP_4: 'vyloučit z MQTT a API',
  CUSTOMIZATIONS_HELP_5: 'skrýt ze zařízení', // DeepL
  CUSTOMIZATIONS_HELP_6: 'vymazat z paměti', // DeepL
  SELECT_DEVICE: 'Vyberte zařízení',
  MODIFIED: 'Upraveno', // DeepL
  RESET_SELECTED: 'Vynulovat výběr', // DeepL
  OPTIONS: 'Možnosti',
  NAME: 'Název',
  CUSTOMIZATIONS_RESET: 'Opravdu chcete odstranit všechna přizpůsobení?',
  SYSTEM_INFORMATION: 'Informace o systému',
  HELP_INFORMATION_1:
    'Navštivte online wiki, kde najdete pokyny k nastavení EMS-ESP', // DeepL
  HELP_INFORMATION_2:
    'Chcete-li se zapojit do živého komunitního chatu, připojte se k našemu serveru Discord', // DeepL
  HELP_INFORMATION_3: 'Chcete-li požádat o novou funkci nebo nahlásit chybu', // DeepL
  HELP_INFORMATION_4:
    'Při hlášení problému uveďte informace o svém systému, aby byla reakce rychlejší', // DeepL
  HELP_INFORMATION_5:
    'EMS-ESP vytvářejí dobrovolníci. Spropitné na Ko-fi pomáhá projektu pokračovat',
  UPLOAD: 'Nahrát',
  DOWNLOAD: 'Stáhnout',
  INSTALL: 'Instalace', // DeepL
  REINSTALL: 'Přeinstalovat', // DeepL
  REINSTALL_CONFIRM: 'Opravdu chcete přeinstalovat verzi {0}?', // DeepL
  FAILED: 'selhalo', // DeepL
  SYSTEM: 'Systém',
  SYSTEM_LOG: 'Systémový protokol',
  STATUS: 'Stav',
  DOWNLOAD_UPLOAD: 'Stáhnout/Nahrát',
  CLOSE: 'Zavřít',
  COMMAND_GUEST: 'Hosté mohou spustit tento příkaz',
  TOKENS_RESET:
    'Tato aktualizace podepisuje přístupové tokeny novým klíčem zařízení, takže stávající přístupové tokeny API již nefungují. Vytvořte klíč API pro každou integraci, která API využívá, například Home Assistant, a použijte jej namísto starého tokenu.', // DeepL
  API_KEYS: 'Klíče API',
  API_KEYS_TEXT:
    'Díky API klíčům mohou integrace, jako je Home Assistant, a skripty využívat API. Klíč odešlete v hlavičce „Authorization: Bearer <KLÍČ>“. Klíče typu „Read“ mohou číst hodnoty a spouštět příkazy, které mohou spouštět hosté, zatímco klíče typu „Read“ a „Write“ mohou provádět vše, co může správce provádět prostřednictvím API.', // DeepL
  API_KEY_ACCESS: 'Přístup',
  API_KEY_READ: 'Číst', // DeepL
  API_KEY_READ_WRITE: 'Čtení a Zápis', // DeepL
  API_KEY_SHOW_ONCE:
    'Zkopírujte si tento klíč hned teď a uschovejte jej na bezpečném místě. Znovu se již nezobrazí.', // DeepL
  CREATED: 'Vytvořeno',
  COPY: 'Text', // DeepL
  COPIED: 'Zkopírováno',
  USE: 'Použijte', // DeepL
  FACTORY_RESET: 'Tovární Reset',
  SYSTEM_FACTORY_TEXT_DIALOG: 'Opravdu chcete obnovit tovární nastavení EMS-ESP?', // DeepL
  STABLE: 'Stabilní',
  DEVELOPMENT: 'Vývoj', // DeepL
  UPTIME: 'Dostupnost systému', // DeepL
  LAST_RESTART: 'Poslední restart',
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
  POWER_AND_RESET: 'Napájení a reset', // DeepL
  FREE_MEMORY: 'Volná paměť',
  BUFFER_SIZE: 'Maximální velikost vyrovnávací paměti',
  COMPACT: 'Stručně', // DeepL
  SUMMARY: 'Shrnutí', // DeepL
  SHOW_MORE: 'Zobrazit dalších {n}',
  SHOW_LESS: 'Zobrazit méně',
  COREDUMP: 'Crash Dump', // DeepL
  DOWNLOAD_SYSTEM_BACKUP: 'Záloha Systému', // DeepL
  ERROR: 'Došlo k neočekávané chybě, zkuste to prosím znovu', // DeepL
  TIME_SET: 'Nastavený čas', // DeepL
  MANAGE_USERS: 'Správa uživatelů', // DeepL
  USER_WARNING:
    'Musíte mít nakonfigurovaného alespoň jednoho uživatele s oprávněními správce', // DeepL
  ADD: 'Přidat',
  TELNET_ENABLED:
    'Telnetová konzole je zapnutá. Telnet není šifrovaný, proto jej v nastavení aplikace vypněte, pokud jej nepoužíváte.', // DeepL
  TOO_MANY_LOGINS:
    'Došlo k příliš mnoha neúspěšným pokusům o přihlášení, zkuste to znovu za několik minut', // DeepL
  PASSWORD_KEEP: 'Nechte pole prázdné, chcete-li zachovat aktuální heslo', // DeepL
  SETUP_TITLE: 'Nastavte si hesla',
  SETUP_TEXT:
    'Toto zařízení stále používá výchozí hesla. Než budete pokračovat, nastavte si vlastní.', // DeepL
  SETUP_ADMIN_PASSWORD: 'Nové heslo pro {name}',
  SETUP_AP_PASSWORD: 'Nové heslo k přístupovému bodu', // DeepL
  SETUP_AP_REQUIRED:
    'Wi-Fi síť zatím není nastavena, takže přístupovým bodem je vstupní brána. 8–63 znaků, použije se při příštím spuštění přístupového bodu.', // DeepL
  SETUP_AP_OPTIONAL:
    'Doporučeno: 8–63 znaků, použije se při příštím spuštění přístupového bodu. Nechte pole prázdné, chcete-li zachovat aktuální hodnotu.', // DeepL
  SETUP_AP_DEFAULT:
    'Přístupový bod stále používá tovární heslo. Nastavte si vlastní v nastavení přístupového bodu.',
  SETUP_VIEW_USER: 'Volitelně: přidejte hosta s právy pouze pro prohlížení.', // DeepL
  NETWORK_CORS_ORIGIN_HELP:
    'Webová adresa umožňující volání API z prohlížeče, například http://homeassistant.local:8123', // DeepL
  NETWORK_CORS_WILDCARD:
    'Pomocí * může API volat jakákoli webová stránka otevřená v prohlížeči ve vaší síti. Místo toho zadejte přesnou adresu.', // DeepL
  NETWORK_ALLOWED_HOSTS: 'Povolené názvy hostitelů', // DeepL
  NETWORK_ALLOWED_HOSTS_HELP:
    'Další názvy, pod kterými lze toto zařízení otevřít v prohlížeči, jsou například ems-esp.fritz.box nebo název reverzního proxy serveru. Jeho IP adresa, název hostitele a hostname.local fungují vždy.', // DeepL
  NOT_ENABLED: 'Není povoleno', // DeepL
  MQTT_ERRORS: 'Chyby MQTT',
  DISCONNECT_REASON: 'Důvod odpojení',
  MQTT_BASE_TOPIC: 'Základní téma',
  LAST_DISCONNECT: 'Poslední odpojení',
  CONNECTED_SINCE: 'Připojeno od',
  ENABLE_MQTT: 'Povolit MQTT',
  BROKER: 'Broker',
  BASE_TOPIC: 'Základ', // DeepL
  MQTT_FORMAT: 'Formát tématu/užitečného obsahu', // DeepL
  MQTT_NEST_1: 'Vnořeno do jediného tématu', // DeepL
  MQTT_NEST_2: 'Jako jednotlivá témata', // DeepL
  MQTT_RESPONSE: 'Zveřejňujte výstup příkazů do tématu `response`', // DeepL
  MQTT_PUBLISH_TEXT_1: 'Publikujte témata s jednou hodnotou při změně', // DeepL
  MQTT_PUBLISH_TEXT_2: 'Publikujte do témat příkazů (ioBroker)', // DeepL
  MQTT_PUBLISH_TEXT_3: 'Povolit vyhledávání MQTT', // DeepL
  MQTT_PUBLISH_TEXT_4: 'Předpona pro témata vyhledávání', // DeepL
  MQTT_PUBLISH_TEXT_5: 'Typ zjištění', // DeepL
  MQTT_INPUT_NUMBER_FORMAT: 'Formát zadávaných čísel', // DeepL
  MQTT_PUBLISH_INTERVALS: 'Intervaly publikování',
  MQTT_INT_BOILER: 'Kotle a tepelná čerpadla',
  MQTT_INT_THERMOSTATS: 'Termostaty',
  MQTT_INT_SOLAR: 'Solární moduly',
  MQTT_INT_MIXER: 'Moduly směšovačů', // DeepL
  MQTT_INT_WATER: 'Vodní moduly',
  MQTT_QUEUE: 'Fronta MQTT', // DeepL
  DEFAULT: 'Výchozí nastavení', // DeepL
  MQTT_ENTITY_FORMAT: 'Formát identifikátoru entity', // DeepL
  MQTT_ENTITY_FORMAT_0: 'Jedna instance, dlouhý název (v3.4)', // DeepL
  MQTT_ENTITY_FORMAT_1: 'Jedna instance, krátký název', // DeepL
  MQTT_ENTITY_FORMAT_2: 'Více instancí, krátký název',
  MQTT_CLEAN_SESSION: 'Nastavit čistou relaci',
  MQTT_RETAIN_FLAG: 'Vždy nastavte příznak zachování', // DeepL
  MQTT_COMMANDS: 'Příkazy přijaté přes MQTT',
  MQTT_COMMANDS_0: 'Vypnuto, pouze čtení hodnot',
  MQTT_COMMANDS_1: 'Změna hodnot a spouštění příkazů', // DeepL
  MQTT_COMMANDS_2: 'Vše, včetně systémových příkazů', // DeepL
  INACTIVE: 'Neaktivní',
  ACTIVE: 'Aktivní',
  UNKNOWN: 'Neznámé',
  SET_TIME: 'Nastavit Čas',
  SET_TIME_TEXT: 'Zadejte níže místní datum a čas pro nastavení času', // DeepL
  LOCAL_TIME: 'Místní čas',
  UTC_TIME: 'Čas UTC',
  ENABLE_NTP: 'Zapněte NTP', // DeepL
  NTP_SERVER: 'Server NTP', // DeepL
  TIME_ZONE: 'Časové pásmo', // DeepL
  ACCESS_POINT: 'Přístupový bod',
  AP_PROVIDE: 'Zapnout přístupový bod', // DeepL
  AP_PROVIDE_TEXT_2: 'Pokud není nalezeno síťové připojení', // DeepL
  AP_PROVIDE_TEXT_3: 'Nikdy',
  AP_PREFERRED_CHANNEL: 'Preferovaný kanál',
  AP_HIDE_SSID: 'Skrýt SSID',
  AP_CLIENTS: 'Klienti AP',
  AP_MAX_CLIENTS: 'Maximální počet klientů',
  AP_LOCAL_IP: 'Lokální IP adresa', // DeepL
  IDLE: 'Nečinnost', // DeepL
  SCAN_AGAIN: 'Zkontrolujte znovu', // DeepL
  NETWORK_NO_WIFI: 'Nebyly nalezeny žádné sítě Wi-Fi', // DeepL
  NETWORK_BLANK_BSSID: 'nechte prázdné, chcete-li použít pouze SSID', // DeepL
  TX_POWER: 'Výkon vysílače', // DeepL
  HOSTNAME: 'Název hostitele',
  NETWORK_DISABLE_SLEEP: 'Vypněte režim spánku Wi-Fi', // DeepL
  NETWORK_LOW_BAND: 'Využijte nižší šířku pásma Wi-Fi', // DeepL
  NETWORK_USE_DNS: 'Povolte službu mDNS', // DeepL
  NETWORK_ENABLE_CORS: 'Povolit CORS',
  NETWORK_CORS_ORIGIN: 'Původ CORS',
  NETWORK_FIXED_IP: 'Používejte pevnou IP adresu', // DeepL
  NETWORK_GATEWAY: 'Brána',
  NETWORK_SUBNET: 'Maska podsítě',
  NETWORK_DNS: 'DNS servery',
  ADDRESS_OF: 'Adresa {0}', // DeepL
  ADMINISTRATOR: 'Správce', // DeepL
  GUEST: 'Host',
  NEW: 'Nové', // DeepL
  NEW_ENTITY_NAME: 'Nový název entity',
  MIN: 'min',
  MAX: 'max',
  BLOCK_NAVIGATE_1: 'Máte neuložené změny',
  BLOCK_NAVIGATE_2:
    'Pokud přejdete na jinou stránku, vaše neuložené změny budou ztraceny. Opravdu chcete tuto stránku opustit?', // DeepL
  UPLOAD_ABORTED: 'Nahrávání bylo přerušeno', // DeepL
  BLOCK_BUSY_1: 'Stále ve vývoji', // DeepL
  BLOCK_BUSY_2: 'Opuštění této stránky ji zastaví. Opravdu chcete stránku opustit?', // DeepL
  DISCARD: 'Zrušit', // DeepL
  COMMANDS_UPDATED: 'Aktualizované příkazy', // DeepL
  V_REQUIRED: 'Povinné',
  V_BETWEEN: 'Musí být v rozmezí {min} a {max}', // DeepL
  V_MAX_CHARS: 'Musí mít maximálně {max} znaků', // DeepL
  V_CHARS: 'Musí mít {min}–{max} znaků',
  V_IN_USE: 'Již v používání', // DeepL
  V_IP: 'Musí se jednat o IP adresu', // DeepL
  V_HOSTNAME: 'Musí se jednat o platný název hostitele', // DeepL
  V_IP_OR_HOSTNAME: 'Musí se jednat o IP adresu nebo název hostitele', // DeepL
  V_NAME: 'Maximálně {max} znaků: písmena, číslice nebo _', // DeepL
  V_USERNAME: 'Maximálně {max} znaků: písmena, číslice, _ nebo .', // DeepL
  V_DAY: 'Vyberte alespoň jeden den',
  V_HEX: 'Musí se jednat o hexadecimální číslo', // DeepL
  V_FINGERPRINT: 'Musí se jednat o otisk SHA-1 (40 hexadecimálních číslic)', // DeepL
  V_EXAMPLE: 'Musí vypadat takto: {example}', // DeepL
  V_NOT_DEFAULT: 'Zvolte jiné heslo',
  ZERO_DISABLES: '0 vypne',
  MINUS_ONE_DISABLES: '-1 vypne zařízení', // DeepL
  LED_TYPE: 'Typ LED',
  PHY_POWER: 'Napájení PHY',
  PHY_CLOCK: 'Hodiny PHY',
  AUTO: 'Auto',
  PORT: 'Port',
  TIMEOUT: 'Časový limit',
  HOST: 'Hostitel',
  SMTP_SERVER: 'SMTP server', // DeepL
  KEEP_ALIVE: 'Udržujte spojení', // DeepL
  MQTT_REFRESH: 'Obnovit MQTT',
  MQTT_REFRESHED: 'MQTT aktualizováno', // DeepL
  MQTT_R_USER: 'Odpojeno uživatelem',
  MQTT_R_TCP: 'TCP připojení uzavřeno', // DeepL
  MQTT_R_PROTOCOL: 'Verze protokolu není přijata', // DeepL
  MQTT_R_ID: 'ID klienta bylo odmítnuto', // DeepL
  MQTT_R_SERVER: 'Server není k dispozici', // DeepL
  MQTT_R_CREDENTIALS: 'Nesprávně zadané přihlašovací údaje', // DeepL
  MQTT_R_AUTH: 'Bez oprávnění', // DeepL
  MQTT_R_FINGERPRINT: 'Otisek TLS se neshoduje', // DeepL
  GPIO_INVALID: 'Neplatná nastavení GPIO', // DeepL
  CONNECTED_VIA: 'Připojeno přes {0}',
  NETWORK_NOT_FOUND: 'Síť nebyla nalezena', // DeepL
  CONNECTION_FAILED: 'Připojení se nezdařilo', // DeepL
  CONNECTION_LOST: 'Ztráta připojení', // DeepL
  AP_LINGERING: 'Čekání v nečinnosti', // DeepL
  NONE: 'Žádné',
  LOG_NO_CONNECTION: 'Žádné připojení ke službě protokolování', // DeepL
  CHECK_SYSTEM_LOG: 'Zkontrolujte systémový protokol, zda nenajdete možné příčiny', // DeepL
  VALUE_TYPE: 'Typ hodnoty',
  DEFAULT_VALUE: 'Výchozí hodnota',
  DEFAULT_NAME: 'Výchozí název',
  ALWAYS_OFF: 'Vždy vypnuto',
  ALWAYS_ON: 'Vždy zapnuto',
  NO_DATA:
    'Zatím žádné oblíbené entity. Označte je v sekci {customizations} nebo si prohlédněte všechny entity v sekci {devices}.', // DeepL
  STAY: 'Zůstaňte', // DeepL
  LEAVE: 'Nechte', // DeepL
  MENU: 'Nabídka',
  MORE: 'Více',
  SHOW_PASSWORD: 'Zobrazit heslo',
  STATUS_RUNNING: 'EMS-ESP je spuštěno', // DeepL
  NUM_ERRORS: '{num} {{chyb|chyba|chyby|chyby|chyb|chyb}}',
  NUM_WARNINGS: '{num} varování',
  LOG_SINCE_START: 'Od restartu:', // draft, please review
  LOG_LATEST: 'Naposledy {time}: {text}', // draft, please review
  HEAP: 'Heap',
  METER_USED: '{used} / {total} {unit} spotřebováno', // DeepL
  MAX_BLOCK: 'Maximální velikost bloku {num} KB', // DeepL
  MAX_BLOCK_HELP:
    'Max block je největší část paměti heap, kterou lze najednou alokovat. Při velikosti pod 40 KB může dojít k selhání webového rozhraní a protokolu MQTT.', // DeepL
  FLASH_CHIP: 'Čip Flash', // DeepL
  FILE_SYSTEM: 'Souborový systém',
  DETAILS: 'Podrobnosti',
  RECONNECTS: 'Opětovné připojení', // DeepL
  CONNECTS: 'Připojuje', // DeepL
  ACTIVITY_HELP:
    'Několik selhání příjmu (Rx) je normální. Mnoho selhání vysílání (Tx) obvykle znamená, že je pro váš kotel nastaven nesprávný režim vysílání.', // DeepL
  PAUSE: 'Pauza', // DeepL
  RESUME: 'Životopis', // DeepL
  LOG_PAUSED: 'Pozastaveno, nové řádky zadrženy: {num}', // DeepL
  CLEAR: 'Vymazat',
  FILTER_LINES: 'Řádky filtru', // DeepL
  SCHEDULER: 'Plánovač',
  SCHEDULER_HELP_1: 'Automatizujte příkazy přidáním naplánovaných událostí níže',
  SCHEDULER_HELP_2: 'při spuštění', // DeepL
  SCHEDULE: 'Časový plán', // DeepL
  TIME: 'Čas',
  TIMER: 'Časovač',
  ONCHANGE: 'Při změně',
  CONDITION: 'Podmínka',
  SCHEDULE_UPDATED: 'Aktualizovaný rozvrh', // DeepL
  CUSTOM_ENTITIES: 'Vlastní entity',
  ENTITIES_HELP_1:
    'Definujte vlastní entity EMS nebo dynamické uživatelské proměnné', // DeepL
  ENTITIES_UPDATED: 'Aktualizované entity', // DeepL
  WRITEABLE: 'Upravitelné', // DeepL
  SHOWING: 'Zobrazit', // DeepL
  SEARCH: 'Hledat',
  CERT: 'Certifikát CA (PEM)',
  ENABLE_TLS: 'Zapněte TLS', // DeepL
  TLS_CHECK: 'Zkontrolujte zprostředkovatele pomocí', // DeepL
  TLS_CHECK_CA: 'Certifikát CA',
  TLS_CHECK_FINGERPRINT: 'Otisk certifikátu (SHA-1)',
  TLS_CHECK_NONE: 'Nic, nezaškrtnuto', // DeepL
  TLS_NOT_CHECKED:
    'Připojení je šifrované, ale zprostředkovatel není ověřován, takže se za něj může vydávat jiné zařízení v síti', // DeepL
  TLS_CA_NEEDS_TIME:
    'Kontrola data certifikátu vyžaduje správný čas zařízení - zapněte NTP, nebo nastavte čas ručně', // DeepL
  ON: 'Na', // DeepL
  OFF: 'Vypnuto',
  POLARITY: 'Polarita',
  ACTIVEHIGH: 'Aktivní vysoká úroveň', // DeepL
  ACTIVELOW: 'Aktivní nízká úroveň', // DeepL
  UNCHANGED: 'Beze změn', // DeepL
  SECURITY_1: 'Přidání nebo odebrání uživatelů', // DeepL
  DOWNLOAD_UPLOAD_1: 'Stahování a nahrávání nastavení', // DeepL
  MODULES: 'Moduly',
  MODULES_1: 'Aktivace nebo deaktivace externích modulů', // DeepL
  NETWORK_DESC: 'Wi-Fi, Ethernet a název hostitele',
  AP_DESC: 'Vlastní hotspot pro nastavení a záložní přístup',
  MQTT_DESC: 'Broker, témata a discovery',
  APPLICATION_DESC: 'Sběrnice EMS, deska, senzory a formátování',
  NTP_DESC: 'Časový server a časové pásmo',
  FIRMWARE_DESC: 'Verze, aktualizace a obnova',
  MODULES_UPDATED: 'Aktualizované moduly', // DeepL
  MODULES_NONE: 'Nebyly detekovány žádné externí moduly', // DeepL
  RENAME: 'Přejmenovat',
  ENABLE_MODBUS: 'Povolit Modbus',
  VIEW_LOG: 'Prohlédněte si protokol a diagnostikujte problémy', // DeepL
  SERVICES: 'Služby',
  ALLVALUES: 'Všechny hodnoty',
  WAIT_FIRMWARE: 'Probíhá nahrávání a instalace firmwaru', // DeepL
  INSTALL_VERSION: 'Tím se nainstaluje verze {0}',
  UPDATE_AVAILABLE: 'k dispozici je aktualizace', // DeepL
  LATEST_VERSION: 'Používáte nejnovější verzi firmwaru ({0})',
  PLEASE_WAIT: 'Prosím, počkejte', // DeepL
  RESTARTING_PRE: 'Spouštění', // DeepL
  RESTARTING_POST: 'Příprava',
  AUTO_SCROLL: 'Automatické posouvání', // DeepL
  DASHBOARD: 'Dashboard',
  DEVELOPER_MODE: 'Režim pro vývojáře', // DeepL
  DISABLE_RESET: 'Zakázat obnovení továrního nastavení',
  AUTO_FW_CHECK: 'Automaticky kontrolovat dostupnost aktualizací firmwaru', // DeepL
  BYTES: 'Bajty',
  BITMASK: 'Bitová maska', // DeepL
  DUPLICATE: 'Duplikát',
  DASHBOARD_1:
    'Níže jsou zobrazeny všechny aktivní entity systému EMS označené jako oblíbené, plus všechny vlastní entity, časové plány a externí senzory.', // DeepL
  NO_GPIO: 'Nebylo nalezeno žádné dostupné GPIO', // DeepL
  PLATFORM: 'Platforma',
  RELEASE_TYPE: 'Typ Vydání', // DeepL
  FIRMWARE_VERSION_INFO: 'Informace o Verzi Firmwaru',
  USER_PROFILE: 'Profil uživatele', // DeepL
  ONLINE_HELP: 'online nápověda',
  UPGRADE_IMPORTANT_MESSAGES: 'Důležité Zprávy o Aktualizacích', // DeepL
  UPGRADE_IMPORTANT_MESSAGES_2:
    'Provádíte aktualizaci na novou hlavní verzi. Doporučujeme nejprve vytvořit zálohu systému. Zkontrolujte také online nápovědu, zda neobsahuje nějaké zásadní změny.', // DeepL
  UPGRADE_IMPORTANT_MESSAGES_3:
    'Verze 3.10 obsahuje zásadní změny v oblasti zabezpečení. Nejprve si vytvořte zálohu systému: po aktualizaci jsou hesla ukládána v hashované podobě a starší verze je nedokážou přečíst, takže pro návrat k původnímu stavu je tato záloha nezbytná. Každé volání API pak vyžaduje API klíč, takže je nutné aktualizovat integrace, jako je například Home Assistant. Než budete pokračovat, přečtěte si informace o zásadních změnách v online nápovědě.', // DeepL
  WARNING_SYSTEM_BACKUP:
    'Tímto se vytvoří záloha celé konfigurace a nastavení vašeho systému. Hesla a klíče nejsou zahrnuty, pokud je níže neuvedete; při obnovení zálohy zůstanou hesla již uložená v zařízení zachována. Příkazy jsou vždy zahrnuty a mohou obsahovat přihlašovací údaje, proto buďte při sdílení opatrní. Chcete pokračovat?', // DeepL
  BACKUP_INCLUDE_SECRETS:
    'Uveďte hesla a klíče (potřebné k obnovení na novém zařízení)', // DeepL
  TEST_EMAIL_SUCCESSFUL: 'Odeslán testovací e-mail', // DeepL
  SYSTEM_NAME: 'Název systému',
  COMMANDS: 'Příkazy',
  COMMANDS_HELP_1:
    'Níže definujte opakovaně použitelné pojmenované příkazy. Ty lze spouštět z konzole, přes API/MQTT nebo na ně odkazovat v Plánovači.', // DeepL
  COMMAND_EXECUTED: 'Příkaz proveden', // DeepL
  PROFILES: 'Profily', // DeepL
  PROFILE: 'Profil', // DeepL
  PROFILES_HELP_1:
    'Níže definujte pojmenované sady nastavení. Plánovač může profil použít najednou; každý krok je příkaz s hodnotou', // DeepL
  PROFILES_UPDATED: 'Profily aktualizovány', // DeepL
  PROFILE_EXECUTED: 'Profil proveden', // DeepL
  PROFILE_GUEST: 'Hosté mohou tento profil spustit', // DeepL
  PROFILE_NONE: 'Nebyly nalezeny žádné profily', // DeepL
  PROFILE_STEPS: 'Kroky', // DeepL
  PROFILE_STEP_N: 'Krok {num}', // DeepL
  ADD_PROFILE: 'Přidat profil', // DeepL
  EDIT_PROFILE: 'Upravit profil', // DeepL
  ADD_STEP: 'Přidat krok', // DeepL
  MOVE_UP: 'Posunout nahoru', // DeepL
  MOVE_DOWN: 'Posunout dolů', // DeepL
  TARGET: 'Cíl', // DeepL
  SCHEDULER_NO_PROFILES: 'Nejprve přidejte profil na stránce Profily', // DeepL
  ALERTS: 'Alerts', // DeepL
  ALERTS_HELP_1:
    'Notify when a value crosses a threshold. Use email, MQTT message or a webhook', // DeepL
  ALERTS_UPDATED: 'Alerts Updated', // DeepL
  ALERT_NONE: 'No Alerts Found', // DeepL
  ADD_ALERT: 'Add Alert', // DeepL
  EDIT_ALERT: 'Edit Alert', // DeepL
  ALERT_STATE: 'State', // DeepL
  ALERT_CHANNELS: 'Channels', // DeepL
  ALERT_OK: 'OK', // DeepL
  ALERT_TRIGGERED: 'Triggered', // DeepL
  ALERT_RESTORED: 'Restored', // DeepL
  ALERT_BOTH: 'Both', // DeepL
  ALERT_ENTITY: 'Entity', // DeepL
  ALERT_TEST_SENT: 'Test notification sent', // DeepL
  THRESHOLD: 'Threshold', // DeepL
  HYSTERESIS: 'Hysteresis', // DeepL
  COOLDOWN_MIN: 'Cooldown (minutes)', // DeepL
  NOTIFY_ON: 'Notify On', // DeepL
  ALERT_EMAIL_DISABLED: 'Nejprve povolte e-mail v Nastavení aplikace', // DeepL
  ALERT_MQTT_DISABLED: 'Nejprve povolte MQTT v Nastavení MQTT', // DeepL
  ALERT_WEBHOOK_DISABLED: 'Nejprve povolte webhook výše', // DeepL
  CHANNEL_EMAIL: 'Email', // DeepL
  CHANNEL_MQTT: 'MQTT message', // DeepL
  CHANNEL_WEBHOOK: 'Webhook', // DeepL
  MESSAGE_TRIG: 'Triggered message (optional)', // DeepL
  MESSAGE_REST: 'Restored message (optional)', // DeepL
  WEBHOOK: 'Webhook', // DeepL
  WEBHOOK_HELP: 'Shared URL used by alerts that enable the webhook channel', // DeepL
  WEBHOOK_URL: 'Webhook URL', // DeepL
  ENABLE_WEBHOOK: 'Enable Webhook', // DeepL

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
  TEST: 'Test', // DeepL
  RUN: 'Spustit', // DeepL
  INTERNET_CONNECTION_CHECK: 'Kontrola dostupných verzí online', // DeepL
  UPLOAD_BACKUP_TEXT: 'Kliknutím vyberte nebo sem přetáhněte záložní soubor (.json)', // DeepL
  UPLOAD_FIRMWARE_TEXT:
    'Kliknutím vyberte nebo sem přetáhněte soubor firmwaru ve formátu .bin/.md5', // DeepL
  UPLOAD_MD5_RECEIVED: 'Shrnutí přijato, nyní nahrajte soubor firmwaru .bin', // DeepL
  UPLOAD_MD5_MATCHED: 'Shody MD5, instalace firmwaru…', // DeepL
  UPLOAD_NOT_OFFICIAL:
    'Toto není oficiální verze EMS-ESP. Instalujte pouze firmware, kterému důvěřujete.', // DeepL
  UPLOAD_NOT_OFFICIAL_HELP: 'O oficiálních a vlastních sestaveních',
  UPLOAD_INSTALL_ANYWAY: 'Nainstalujte to i tak', // DeepL
  OFFICIAL_BUILD: 'Oficiální Sestavení',
  CUSTOM_BUILD: 'Vlastní Sestavení',
  USING_CUSTOM_FIRMWARE: 'Používáte vlastní firmware',
  PASSWORD_CONFIRM_TITLE: 'Zadejte heslo znovu', // DeepL
  PASSWORD_CONFIRM_TEXT:
    'Z bezpečnostních důvodů zadejte před provedením této změny své heslo. Po dobu 5 minut již nebudete znovu vyzváni k jeho zadání.', // DeepL
  PASSWORD_CONFIRM_BUTTON: 'Potvrdit',
  PASSWORD_WRONG: 'Nesprávné heslo',
  PASSWORD_NOT_CONFIRMED: 'Zrušeno, heslo nebylo zadáno',
  RECOVERY_APP: 'Aplikace pro obnovení', // DeepL
  RECOVERY_NOT_INSTALLED: 'Není nainstalováno', // DeepL
  RECOVERY_INSTALLED: 'Nainstalován obnovovací firmware', // DeepL
  RESTART_INTO_RECOVERY: 'Restartovat do aplikace Recovery', // DeepL
  RECOVERY_NOT_FOUND: 'Aplikace Recovery nebyla nalezena online', // DeepL
  RECOVERY_START_FAILED:
    'Aplikaci Recovery nelze spustit, může být zastaralá nebo poškozená. Nejprve nainstalujte nejnovější verzi', // DeepL
  PARTITION_START_FAILED: 'Tento firmware nelze spustit, může být poškozen', // DeepL
  INSTALLED_VERSIONS: 'Nainstalované verze',
  EMSESP_APP: 'Aplikace EMS-ESP',
  EMSESP_FIRMWARE: 'EMS-ESP Firmware',
  NO_UPDATES_AVAILABLE: 'nejsou k dispozici žádné aktualizace', // DeepL
  SWITCH_TO_DEV: 'Přepněte na dev {0}', // DeepL
  SWITCH_TO_STABLE: 'Přepněte na stabilní verzi {0}', // DeepL
  SAVE: 'Uložit',
  NEEDS_RESTART: 'je třeba restartovat', // DeepL
  CHANGED_SETTINGS:
    '{num} {{změněných nastavení|změněné nastavení|změněná nastavení|změněná nastavení|změněných nastavení|změněného nastavení}}',
  SAVED_RESTART: 'Uloženo. Restartujte EMS-ESP, aby se nová nastavení uplatnila.', // DeepL
  RESTART_NOW: 'Restartovat nyní',
  COPY_FAILED: 'Kopírování se nezdařilo, vyberte text a zkopírujte jej ručně', // DeepL
  DOCUMENTATION: 'Dokumentace',
  COMMUNITY_CHAT: 'Komunitní chat',
  REPORT_ISSUE: 'Nahlásit chybu nebo požádat o novou funkci', // DeepL
  SUPPORT_PROJECT: 'Podpořte projekt',
  GET_HELP: 'Nápověda', // DeepL
  REPORT_PROBLEM: 'Nahlásit problém', // DeepL
  REPORT_STEP_1: 'Stáhnout informace o systému', // DeepL
  REPORT_STEP_1_TEXT:
    'verze, deska, stav sběrnice EMS, připojená zařízení a nastavení, bez hesel', // DeepL
  REPORT_STEP_2: 'Uložit poslední záznam', // DeepL
  REPORT_STEP_2_TEXT:
    'Pokud se problém týká zařízení, nejprve nastavte úroveň protokolování na TRACE', // DeepL
  REPORT_STEP_3: 'Otevřete ticket nebo se zeptejte na Discord', // DeepL
  REPORT_STEP_3_TEXT:
    'připojte oba soubory, nebo vložte krátké shrnutí níže do chatu', // DeepL
  NEW_ISSUE: 'Nový problém', // DeepL
  SHORT_SUMMARY: 'Stručné shrnutí', // DeepL
  LICENSE_TEXT: 'open source pod licencí LGPL-3.0',
  ADMIN_ACCESS_TEXT: 'plný přístup k nastavením, zařízením a API', // DeepL
  GUEST_ACCESS_TEXT:
    'mohou zobrazovat hodnoty a spouštět příkazy, které mohou spouštět hosté', // DeepL
  LANGUAGE_BROWSER_ONLY: 'tato změna se týká pouze tohoto prohlížeče', // DeepL
  LANGUAGE_ENTITIES_HINT:
    'Jazyk pro názvy entit zařízení v MQTT a API se nastavuje v', // DeepL
  ADMINISTRATION: 'Správa',
  API_KEYS_SHORT: 'klíče pro Home Assistant a skripty',
  ADDRESSES: 'Adresy',
  SEARCH_SETTINGS: 'Nastavení vyhledávání', // DeepL
  NO_SETTINGS_MATCH: 'Vašemu vyhledávání neodpovídá žádné nastavení', // DeepL
  GENERAL: 'Obecné informace', // DeepL
  BOARD: 'Deska',
  ADVANCED: 'Pokročilé',
  EMS_BUS_DESC: 'Jak EMS-ESP komunikuje s vaším topným systémem.', // DeepL
  BOARD_DESC:
    'Piny jsou převzaty z profilu desky. Chcete-li je nastavit sami, zapněte režim pro vývojáře a vyberte možnost Vlastní.', // DeepL
  FORMAT_DESC:
    'Jak hodnoty vypadají ve webovém uživatelském rozhraní a v datových paketech MQTT/API.', // DeepL
  BOARD_PINS: 'Piny z profilu',
  ENABLE_EMAIL: 'Zapněte e-mailová upozornění', // DeepL
  SEND_TEST_EMAIL: 'Odeslat testovací e-mail',
  EMAIL_FROM: 'Z', // DeepL
  EMAIL_TO: 'K', // DeepL
  EMAIL_SUBJECT: 'Předmět',
  WIFI_SCAN: 'Skenování Wi-Fi', // DeepL
  SCAN: 'Prohlédnout', // DeepL
  NETWORKS_NEARBY: 'Sítě v okolí',
  SIGNAL: 'Signál',
  CHANNEL: 'Kanál',
  WIFI_OPEN: 'otevřít', // DeepL
  WIFI_SAVED: 'uloženo', // DeepL
  NETWORK_ETHERNET_INFO:
    'Nyní připojeno přes Ethernet ({ip}). Wi-Fi se používá pouze bez kabelu.', // DeepL
  HOSTNAME_ACCESS: 'Název hostitele a přístup',
  IP_ADDRESS: 'IP Adresa',
  NETWORK_ETH_10MBIT: 'Nastavit 10 Mbit v režimu half-duplex', // DeepL
  NETWORK_ETH_10MBIT_HELP: 'pouze pro poruchové spínače nebo dlouhé kabely', // DeepL
  NETWORK_DISABLE_SLEEP_HELP: 'spolehlivější, spotřebovává o něco více energie', // DeepL
  NETWORK_MDNS_HELP: 'přístup k ní je možný jako {host}.local pomocí mDNS', // DeepL
  NETWORK_FIXED_IP_HELP: 'v opačném případě se používá DHCP', // DeepL
  NETWORK_CORS_HELP: 'potřebné pouze v případě, že API volá jiná webová stránka', // DeepL
  NTP_TIME_ON_DEVICE: 'čas strávený na EMS-ESP', // DeepL
  NTP_TIME_SERVER: 'Časový server',
  NTP_THERMOSTAT_CLOCK: 'Hodiny termostatu',
  NTP_THERMOSTAT_SYNC: 'Nastavte hodiny na termostatu', // DeepL
  NTP_THERMOSTAT_SYNC_HELP: 'nastaví datum a čas na termostatu EMS',
  NTP_THERMOSTAT_SYNC_1: 'Zapnuto, časové pásmo EMS-ESP', // DeepL
  NTP_THERMOSTAT_SYNC_2: 'Zapnuto, vlastní časové pásmo', // DeepL
  NTP_THERMOSTAT_TZ: 'Časové pásmo termostatu',
  MQTT_PREVIEW: 'Co se zveřejňuje', // DeepL
  MQTT_PREVIEW_CMD: 'přijato jako příkaz',
  MQTT_PREVIEW_RESPONSE: 'výstup příkazů',
  MQTT_BEHAVIOUR: 'Chování',
  MQTT_TOPICS: 'Témata a užitečná data', // DeepL
  MQTT_DISCOVERY: 'Objevování', // DeepL
  MQTT_INTERVALS_HELP:
    'Interval v sekundách mezi publikacemi, 0 = publikovat při každé změně.', // DeepL
  MQTT_SINGLE_NO_DISCOVERY: 'není k dispozici při vyhledávání na', // DeepL
  MQTT_DISCOVERY_NO_SINGLE: 'není k dispozici u témat s jednou hodnotou na', // DeepL
  MQTT_DISCOVERY_HELP: 'automaticky vytvoří entity v Home Assistant nebo Domoticz',
  MQTT_ENTITY_FORMAT_WARN:
    'Změna tohoto nastavení přejmenuje všechny entity v Home Assistant', // DeepL
  USERS: 'Uživatelé',
  USERS_TEXT:
    'Správci mohou měnit vše. Hosté mohou prohlížet obsah a spouštět příkazy označené pro hosty.', // DeepL
  ADD_USER: 'Přidat uživatele',
  EDIT_USER: 'Upravit uživatele',
  ROLE: 'Role',
  ROLE_ADMIN: 'admin', // DeepL
  ROLE_GUEST: 'host',
  ADMIN: 'Admin', // DeepL
  YOU: 'vy',
  NEW_PASSWORD: 'Nové heslo',
  UNSAVED_CHANGES:
    '{num} {{neuložených změn|neuložená změna|neuložené změny|neuložené změny|neuložených změn|neuložené změny}}',
  CREATE_KEY: 'Vytvořit Klíč',
  NEW_API_KEY: 'Nový Klíč API',
  NO_API_KEYS: 'Zatím nejsou k dispozici žádné klíče API', // DeepL
  API_KEYS_LIMIT: 'Můžete mít maximálně {num} kláves.', // DeepL
  REVOKE: 'Zrušit', // DeepL
  REVOKE_KEY: 'Zrušit Klíč API', // DeepL
  REVOKE_KEY_TEXT: 'Cokoli, co obsahuje „{name}“, přestane okamžitě fungovat.', // DeepL
  MODULES_TEXT:
    'Volitelné funkce zabudované do tohoto firmwaru. Zde je můžete zapnout nebo vypnout.', // DeepL
  BY_AUTHOR: 'autor: {name}',
  LICENSE_KEY: 'Licenční klíč',
  MODULE_ACTIVATED: 'aktivováno',
  MODULE_PENDING: 'čeká na aktivaci',
  ENABLED: 'Povoleno', // DeepL
  UNDO: 'Zpět', // DeepL
  FW_UPDATES: 'Aktualizace',
  FW_VERSION_AVAILABLE: 'K dispozici je {version}',
  FW_RELEASE_NOTES: 'Poznámky k vydání',
  FW_UPDATES_OFFLINE:
    'Nelze online zkontrolovat, zda jsou k dispozici nové verze. EMS-ESP k tomu potřebuje připojení k internetu.', // DeepL
  FW_RESTART_RESET: 'Restart a Reset', // DeepL
  FW_RECOVERY_TEXT:
    'Restartovat do aplikace Recovery? Aplikace se připojí k vaší síti a zároveň spustí vlastní přístupový bod, do kterého můžete nahrát firmware.', // DeepL
  FW_SIZE: 'Velikost',
  FW_INSTALL_DATE: 'Nainstalováno na', // DeepL
  FW_UPLOAD_FAILED:
    'Nahrání se nezdařilo: nesprávný typ souboru nebo firmware pro jinou desku', // DeepL
  FILE_TYPE_INVALID:
    'Tento typ souboru není podporován, vyberte soubor typu {types}', // DeepL
  WHO_CAN_RUN: 'Kdo může spustit',
  CMD_NONE: 'Nebyly nalezeny žádné příkazy', // DeepL
  CMD_NONE_MATCH: 'Vašemu vyhledávání neodpovídá žádný příkaz', // DeepL
  SCHEDULE_NONE: 'Nebyly nalezeny žádné časové plány', // DeepL
  SCHEDULE_NONE_MATCH: 'Vašemu vyhledávání neodpovídá žádný časový plán v Plánovači', // DeepL
  CE_NONE: 'Nebyly nalezeny žádné entity', // DeepL
  CE_ALL: 'Vše',
  CE_STORAGE: 'Úložiště',
  CE_SOURCE: 'Zdroj',
  CE_EMS_SOURCE: 'zařízení {device} · telegram {type} · offset {offset}',
  CE_RAM_TEXT: 'uchováno do restartu',
  CE_NVS_TEXT: 'zachovávají se i po restartu', // DeepL
  CE_EXCLUDED: 'ne v API/MQTT', // DeepL
  SEARCH_SENSORS: 'Vyhledat podle názvu, ID nebo GPIO', // DeepL
  NO_SENSORS: 'Nebyly nalezeny žádné senzory',
  NO_SENSORS_MATCH: 'Žádný senzor neodpovídá vašemu vyhledávání', // DeepL
  SENSORS_HELP_1:
    'Spravujte teplotní a analogové senzory připojené k tomuto zařízení', // DeepL
  TEMP_SENSORS_HELP:
    'Nalezeno automaticky. Kliknutím na senzor jej můžete přejmenovat nebo nastavit odchylku', // DeepL
  FREE_GPIOS: 'Volné GPIO',
  SYSTEM_SENSOR: 'Systémový senzor',
  MASK_FAVORITE: 'Oblíbené',
  MASK_READONLY: 'Psát s omezením', // DeepL
  MASK_NO_API: 'Žádné MQTT/API', // DeepL
  MASK_HIDDEN: 'Skryté',
  MASK_REMOVED: 'Odstraněno', // DeepL
  FILTER_ALL: 'Vše',
  NUM_SELECTED: 'Vybráno: {num}',
  ALL_SHOWN: 'Zobrazit vše: {num}', // DeepL
  BULK_HINT:
    'Tlačítka mění zaškrtnuté řádky, případně zobrazují všechny řádky, pokud není zaškrtnut žádný.', // DeepL
  CLEAR_SELECTION: 'Jasný výběr', // DeepL
  NO_ENTITIES_MATCH: 'Nenašly se žádné odpovídající entity', // DeepL
  LIMIT_HELP: 'nechte prázdné pro vestavěný limit', // DeepL
  MIN_ABOVE_MAX: 'Minimální hodnota nesmí být vyšší než maximální hodnota', // DeepL
  RENAME_DEVICE: 'Přejmenovat Zařízení',
  WEEKLY: 'Týdenní', // DeepL
  EVERY_DAY: 'Každý den',
  EVERY_MONTH: 'Každý měsíc',
  SCHEDULE_MONTHS: 'Měsíce',
  SCHEDULE_MDAY: 'Den v měsíci',
  SCHEDULER_NO_COMMANDS: 'Nejprve přidejte příkaz na stránce Příkazy',
  DU_SETTINGS: 'Nastavení EMS-ESP',
  DU_SETTINGS_TEXT:
    'Zálohování nastavení EMS-ESP: síť, MQTT, Přizpůsobení, Plánovač, vlastní entity a Moduly. Nahrání souboru s nastavením nebo zálohou způsobí restart EMS-ESP.', // DeepL
  HB_TITLE: 'Nastavení vytápění',
  HB_TEXT:
    'Ukládá aktuální hodnoty vašeho kotle, termostatu a dalších zařízení EMS, abyste je mohli později obnovit, například po výměně zařízení. Entity a Příkazy určené pouze ke čtení se při obnově nikdy nemění.', // DeepL
  HB_BACKUP: 'Zálohovat Nastavení Vytápění', // DeepL
  HB_RESTORE: 'Obnovit nastavení vytápění',
  DATA_EXPORT: 'Export dat',
  DATA_EXPORT_TEXT: 'Pro účely podpory a analýzy. Tyto soubory nelze nahrát zpět.', // DeepL
  NUM_VALUES: '{num} {{hodnot|hodnota|hodnoty|hodnoty|hodnot|hodnoty}}',
  HB_NOTHING: 'není co zálohovat', // DeepL
  FILE_NAME: 'Název souboru',
  HB_NOTE: 'Poznámka (volitelná, zobrazí se znovu při obnovení)', // DeepL
  HB_INCOMPLETE:
    'Hodnoty, které ještě nebyly načteny ze sběrnice, nejsou zobrazeny. Po restartu počkejte několik minut, než se načte kompletní záloha.', // DeepL
  HB_RESTORE_TEXT:
    'Vyberte si záložní nastavení vytápění. Dokud změny nezkontrolujete a nepotvrdíte, nic se nezapíše.', // DeepL
  HB_DROP: 'Kliknutím vyberte nebo sem přetáhněte záložní soubor topení (.json)', // DeepL
  HB_INVALID: 'Nejedná se o zálohu nastavení vytápění', // DeepL
  HB_OTHER_FILE: 'Vyberte jiný soubor', // DeepL
  HB_SAME_DEVICE: 'stejné zařízení',
  HB_NOT_CONNECTED: 'není připojeno', // DeepL
  HB_OTHER_DEVICE:
    'jiné zařízení (ID produktu {backup} v záloze, {now} připojeno), přeskočeno', // DeepL
  HB_UNIT_MISMATCH:
    'Tato záloha obsahuje teploty v jednotkách {unit}. Před obnovením zálohy změňte jednotku teploty v nastavení aplikace.', // DeepL
  HB_CHANGED: 'Změněno', // DeepL
  ALL: 'Vše',
  HB_NOW: 'Nyní',
  HB_BACKUP_VALUE: 'Záloha',
  HB_NOT_AVAILABLE: 'není k dispozici', // DeepL
  HB_SENDING: 'odesílání', // DeepL
  HB_WRITTEN: 'napsáno', // DeepL
  HB_RESTORE_NUM: 'Obnovit {num} {{hodnot|hodnotu|hodnoty|hodnoty|hodnot|hodnoty}}',
  RESTORE: 'Obnovit',
  HB_CONFIRM:
    'Zapsat {num} {{hodnot|hodnotu|hodnoty|hodnoty|hodnot|hodnoty}} ze souboru {file} do zařízení EMS?',
  HB_CONFIRM_TEXT:
    'Hodnoty se odesílají po jedné. Pokud zařízení jednu z nich odmítne, ostatní se i tak odešlou.', // DeepL
  HB_DONE:
    '{num} {{hodnot zapsáno|hodnota zapsána|hodnoty zapsány|hodnoty zapsány|hodnot zapsáno|hodnoty zapsáno}}',
  HB_DONE_FAILED:
    'Došlo k chybě {num}. Zařízení často odmítají hodnoty na úrovni instalátora; podrobnosti najdete v systémovém protokolu.', // DeepL
  HB_NO_CHANGES: 'Nic se neliší od záložní verze', // DeepL
  HB_DIFFERENT_DEVICE: 'různá zařízení', // DeepL
  SELECT_ALL: 'Vybrat vše',
  DASHBOARD_EMPTY: 'Zatím není co zobrazit',
  NO_DEVICES: 'Zatím nebyla nalezena žádná zařízení EMS',
  ADD_COMMAND: 'Přidat příkaz',
  EDIT_COMMAND: 'Upravit příkaz',
  RUN_COMMAND: 'Spustit příkaz',
  ADD_SCHEDULE: 'Přidat časový plán', // DeepL
  EDIT_SCHEDULE: 'Upravit plán', // DeepL
  ADD_ENTITY: 'Přidat entitu',
  EDIT_ENTITY: 'Upravit Entitu',
  ADD_ANALOG_SENSOR: 'Přidat analogový senzor',
  EDIT_ANALOG_SENSOR: 'Upravit analogový senzor',
  REMOVE_ANALOG_SENSOR: 'Odstranit Analogový Senzor', // DeepL
  REMOVE_SENSOR_TEXT: 'Senzor „{name}“ je okamžitě odstraněn.', // DeepL
  EDIT_TEMP_SENSOR: 'Upravit Teplotní Senzor',
  INSTALL_FIRMWARE: 'Nainstalovat Firmware ({channel})', // DeepL
  PARTITION: 'Oddíl',
  PULSE: 'Pulse', // DeepL
  SYS_HOME: 'Domů', // draft, please review
  SYS_HOME_HELP:
    'Rychlý přehled - přetažením názvů karet změníte pořadí. Vše ostatní je v nabídce.', // draft, please review
  SYS_DASHBOARD_DRAG: 'Přetáhněte pro změnu pořadí', // draft, please review
  SYS_TILE_COLLAPSE: 'Sbalit', // draft, please review
  SYS_TILE_EXPAND: 'Rozbalit', // draft, please review
  SYS_CONFIRM_TITLE: 'Změnit nastavení topení?', // draft, please review
  SYS_CONFIRM_TITLE_RESET: 'Odeslat reset?', // draft, please review
  SYS_CONFIRM_TEXT: 'Toto se okamžitě odešle do vašeho topného systému.', // draft, please review
  SYS_CONFIRM_IRREVERSIBLE: 'Tuto akci nelze vrátit zpět.', // draft, please review
  SYS_CONFIRM_SETTING: 'Nastavení', // draft, please review
  SYS_CONFIRM_CHANGE: 'Změna', // draft, please review
  SYS_CONFIRM_NO_ASK: 'V tomto prohlížeči se již neptat', // draft, please review
  SYS_CONFIRM_SEND: 'Odeslat', // draft, please review
  SYS_CONFIRM_HELP:
    'Tlačítka na domovské stránce se před změnou topení zeptají. Pokud jste to vypnuli, zde to můžete znovu zapnout.', // draft, please review
  SYS_CONFIRM_RESET: 'Znovu se ptát před změnami', // draft, please review
  SYS_DASHBOARD_EDIT_LAYOUT: 'Upravit rozvržení', // draft, please review
  SYS_DASHBOARD_DONE_LAYOUT: 'Hotovo', // draft, please review
  SYS_DASHBOARD_ORDER_HELP:
    'Na úvodní stránce Dashboardu klepněte na Upravit rozvržení a použijte šipky pro změnu pořadí (nebo na počítači přetáhněte název). Oblíbené se zobrazí i v jejich kartě. Uloženo jen v tomto prohlížeči.', // draft, please review
  SYS_DASHBOARD_ORDER_RESET: 'Obnovit pořadí karet', // draft, please review
  SYS_DASHBOARD_HIDE_CARD: 'Skrýt kartu', // draft, please review
  SYS_DASHBOARD_SHOW_CARD: 'Zobrazit kartu', // draft, please review
  SYS_SENSORS_HELP:
    'Senzory připojené k bráně. Chcete-li je změnit, otevřete Senzory v hlavní nabídce.', // draft, please review
  SYS_MENU: 'Systémová nabídka', // draft, please review
  SYS_MENU_HELP: 'Všechny hodnoty {name} ve vašem systému.', // draft, please review
  SYS_SEARCH_HELP: 'Odpovídající hodnoty všech zařízení.', // draft, please review
  SYS_FAV_HELP:
    'Vaše nejdůležitější entity zařízení. Hvězdičkou u hodnoty tento seznam změníte.', // draft, please review
  SYS_FAV_NONE: 'Zatím žádné oblíbené. Označte hodnoty hvězdičkou.', // draft, please review
  SYS_FAV_REMOVED: 'Odebráno z oblíbených', // draft, please review
  SYS_GROUP_HEATING: 'Topení', // draft, please review
  SYS_GROUP_PLANT: 'Zařízení', // draft, please review
  SYS_GROUP_OVERVIEW: 'Přehled', // draft, please review
  SYS_LEVEL_MOVE_ALL: 'Zobrazit jen ve všech hodnotách', // draft, please review
  SYS_LEVEL_MOVE_NORMAL: 'Zobrazit v nezbytném zobrazení',
  SYS_LEVEL_NOW_ALL: 'Nyní se zobrazuje jen ve všech hodnotách', // draft, please review
  SYS_LEVEL_NOW_NORMAL: 'Nyní se zobrazuje i v nezbytném zobrazení',
  SYS_HC: 'Topný okruh {0}', // draft, please review
  SYS_DHW: 'Teplá voda', // draft, please review
  SYS_AHS: 'Přídavné topení', // draft, please review
  SYS_HS: 'Zdroj tepla', // draft, please review
  SYS_SRC: 'Zdroj', // draft, please review
  SYS_OTHER_DEVICES: 'Další zařízení', // draft, please review
  SYS_SERVICE: 'Údržba a poruchy', // draft, please review
  SYS_ENERGY: 'Energie a doby provozu', // draft, please review
  SYS_ENERGY_USE: 'Spotřeba energie', // draft, please review
  SYS_ENERGY_TAB_TOTAL: 'Celkem', // draft, please review
  SYS_ENERGY_TAB_HEATING: 'Topení', // draft, please review
  SYS_ENERGY_TAB_GAS: 'Plyn', // draft, please review
  SYS_ENERGY_TAB_COOLING: 'Chlazení', // draft, please review
  SYS_ENERGY_DOWNLOAD: 'Stáhnout historii (CSV)', // draft, please review
  SYS_ENERGY_DOWNLOAD_EMPTY: 'Zatím není co stáhnout. První den se uloží o půlnoci.', // draft, please review
  SYS_ENERGY_HIDE_DAY: 'Skrýt den', // draft, please review
  SYS_ENERGY_HIDE_DAY_TEXT:
    'Skrýt {0} v historii? Pro skok způsobený vynulovaným nebo změněným počítadlem. Klepnutím na den jej znovu zobrazíte.', // draft, please review
  SYS_ENERGY_SHOW_DAY: 'Zobrazit den', // draft, please review
  SYS_ENERGY_SHOW_DAY_TEXT: 'Znovu zobrazit {0} v historii?', // draft, please review
  SYS_ENERGY_DAY_HIDDEN: 'Skryto', // draft, please review
  SYS_ENERGY_DELETE: 'Smazat historii energie', // draft, please review
  SYS_ENERGY_DELETE_TEXT:
    'Tímto se z brány smaže {0} dní a {1} měsíců historie energie. Akci nelze vrátit. Chcete-li si hodnoty ponechat pro své záznamy, nejprve si je stáhněte jako soubor CSV. Nelze jej znovu nahrát.', // draft, please review
  SYS_ENERGY_DELETED: 'Historie energie smazána', // draft, please review
  SYS_ENERGY_COMPRESSOR: 'Kompresor', // draft, please review
  SYS_ENERGY_BOOSTER: 'Přídavný ohřev', // draft, please review
  SYS_ENERGY_ENV: 'Prostředí', // draft, please review
  SYS_ENERGY_SOLAR: 'Solár', // draft, please review
  SYS_ENERGY_COP: 'COP', // draft, please review
  SYS_ENERGY_EER: 'EER', // draft, please review
  SYS_ENERGY_SUPPLIED: 'Dodaná energie', // draft, please review
  SYS_ENERGY_SUPPLIED_HEAT: 'Dodané teplo', // draft, please review
  SYS_ENERGY_SUPPLIED_COOL: 'Dodaný chlad', // draft, please review
  SYS_ENERGY_DEFROST: 'Energie na odmrazování', // draft, please review
  SYS_ENERGY_DEFROST_NOTE: 'Dodané teplo je čisté: teplo odebrané z topného okruhu při odmrazování je již odečteno.', // draft, please review
  SYS_ENERGY_CUMULATIVE:
    'Hodnoty jsou kumulativní od uvedení do provozu nebo resetu regulátoru.', // draft, please review
  SYS_ENERGY_HISTORY: 'Historie', // draft, please review
  SYS_ENERGY_HISTORY_DAY: 'Den', // draft, please review
  SYS_ENERGY_HISTORY_MONTH: 'Měsíc', // draft, please review
  SYS_ENERGY_HISTORY_YEAR: 'Rok', // draft, please review
  SYS_ENERGY_HISTORY_TODAY: 'Dnes', // draft, please review
  SYS_ENERGY_HISTORY_EMPTY:
    'Historie začne, jakmile jsou nastaveny hodiny a jsou hlášeny první počítadla energie.', // draft, please review
  SYS_ENERGY_COP_WEEK: '7denní COP {0}', // draft, please review
  SYS_ENERGY_COP_RANGE: 'COP období {0}', // draft, please review
  SYS_ENERGY_EER_WEEK: '7denní EER {0}', // draft, please review
  SYS_ENERGY_EER_RANGE: 'EER období {0}', // draft, please review
  SYS_HP_OVERVIEW: 'Tepelné čerpadlo', // draft, please review
  SYS_HP_MODE_HEAT: 'Topí dle potřeby', // draft, please review
  SYS_HP_MODE_IDLE: 'Pohotovost', // draft, please review
  SYS_HP_ACTIVE: 'Aktivní', // draft, please review
  SYS_HP_OFF: 'Vyp', // draft, please review
  SYS_HP_DEFROST: 'Odmrazování', // draft, please review
  SYS_HP_UTILITY_BLOCK: 'Blokace EVU', // draft, please review
  SYS_HP_BLOCKED: 'Blokováno', // draft, please review
  SYS_SCHED_MODE_ECO: 'Eco', // draft, please review
  SYS_SCHED_MODE_ECOPLUS: 'Eco+', // draft, please review
  SYS_SCHED_MODE_COMFORT: 'Komfort', // draft, please review
  SYS_SCHEDULE: 'Časový program', // draft, please review
  SYS_SCHEDULE_UNUSED: 'v ručním režimu se nepoužívá', // draft, please review
  SYS_SCHEDULE_LOAD: 'Klepnutím načíst', // draft, please review
  SYS_SCHEDULE_HINT: 'Klepněte na den pro zobrazení nebo úpravu časů.', // draft, please review
  SYS_SCHEDULE_INVALID: 'Zkontrolujte časy: jedinečné 15minutové kroky.', // draft, please review
  SYS_DAY_MO: 'po', // draft, please review
  SYS_DAY_TU: 'út', // draft, please review
  SYS_DAY_WE: 'st', // draft, please review
  SYS_DAY_TH: 'čt', // draft, please review
  SYS_DAY_FR: 'pá', // draft, please review
  SYS_DAY_SA: 'so', // draft, please review
  SYS_DAY_SU: 'ne', // draft, please review
  SYS_OVERRIDE_UNTIL: 'Nastaveno na {temp}° do {time}', // draft, please review
  SYS_OVERRIDE_NEXT: 'Nastaveno na {temp}° do dalšího spínacího bodu', // draft, please review
  SYS_OVERRIDE_STOP: 'Stop', // draft, please review
  SYS_SEC_MODE: 'Provoz', // draft, please review
  SYS_SEC_TEMPS: 'Teploty', // draft, please review
  SYS_SEC_STATUS: 'Stav', // draft, please review
  SYS_SEC_ADVANCED: 'Topná křivka a instalace', // draft, please review
  SYS_SEC_MEASURE: 'Naměřené hodnoty', // draft, please review
  SYS_SEC_OTHER: 'Další hodnoty', // draft, please review
  SYS_LEVEL_NORMAL: 'Nezbytné',
  SYS_NO_RESULTS: 'Nic nenalezeno. Zkuste všechny hodnoty nebo jiný výraz.', // draft, please review
  SYS_SEARCH_PLACES: 'Stránky a moduly', // draft, please review
  SYS_NOTHING_HERE: 'V úrovni Nezbytné se zde nic nezobrazuje.',
  SYS_HIDDEN: '{num} skryté',
  SYS_SEARCH_RESULTS: 'Výsledky hledání', // draft, please review
  SYS_CHANGED_WAS: 'změněno (dříve: {0})', // draft, please review
  SYS_NO_DEVICES: 'Zatím nebyla nalezena žádná zařízení.', // draft, please review
  SYS_ROOM_TEMP: 'Pokojová teplota', // draft, please review
  SYS_WISH: 'Cílová', // draft, please review
  SYS_CURRENT: 'Aktuální teplota', // draft, please review
  SYS_OUTDOOR: 'Venkovní teplota', // draft, please review
  SYS_OUTDOOR_TODAY: 'Dnes {min}° – {max}°', // draft, please review
  SYS_HUMIDITY: 'Vlhkost', // draft, please review
  SYS_NO_ACTIVE_FAULTS: 'Žádné aktivní poruchy', // draft, please review
  SYS_FAULT_RESET: 'Resetovat poruchu', // draft, please review
  SYS_FAULT_RESET_SENT: 'Reset odeslán. Pokud příčina trvá, porucha se vrátí.', // draft, please review
  SYS_ACTIVE_FAULT: 'Aktivní porucha: {code}', // draft, please review
  SYS_AWAY: 'Nepřítomnost a svátky', // draft, please review
  SYS_AWAY_SET: 'Jsem pryč', // draft, please review
  SYS_AWAY_BACK: 'Jsem zpět', // draft, please review
  SYS_AWAY_ACTIVE: 'Režim nepřítomnosti je zapnutý', // draft, please review
  SYS_AWAY_PLANNED: 'Termíny dovolené jsou nastaveny', // draft, please review
  SYS_AWAY_NONE: 'Žádné termíny nepřítomnosti ani svátků', // draft, please review
  SYS_AWAY_EMPTY: 'Nenastaveno', // draft, please review
  SYS_AWAY_FROM: 'Od', // draft, please review
  SYS_AWAY_TO: 'Do', // draft, please review
  SYS_AWAY_CLEAR: 'Vymazat', // draft, please review
  SYS_AWAY_HINT:
    'Vyberte datum začátku a konce. Termostat je uloží jako období dovolené.', // draft, please review
  SYS_AWAY_DATE_ORDER: 'Datum konce musí být stejný den jako začátek nebo později.', // draft, please review
  SYS_VACATION: 'Dovolená', // draft, please review
  SYS_VACATION_N: 'Dovolená {0}', // draft, please review
  SYS_HOLIDAY: 'Svátek', // draft, please review
  SYS_FLOW: 'Přívod', // draft, please review
  SYS_RETURN: 'Zpátečka', // draft, please review
  SYS_PRESSURE: 'Tlak v systému', // draft, please review
  SYS_POWER: 'Výkon', // draft, please review
  SYS_BURNER_ON: 'Hořák běží', // draft, please review
  SYS_BURNER_OFF: 'Hořák vypnut', // draft, please review
  SYS_DHW_HEATING: 'Probíhá ohřev', // draft, please review
  SYS_READY: 'Připraveno', // draft, please review
  SYS_ONE_TIME: 'Jednorázový ohřev', // draft, please review
  SYS_DHW_CHARGING: 'Nabíjí…', // draft, please review
  SYS_NOTES: 'Upozornění', // draft, please review
  SYS_NOTES_SUB: 'Poruchy a údržba', // draft, please review
  SYS_LAST_FAULT: 'Poslední porucha', // draft, please review
  SYS_MAINT_MSG: 'Hlášení údržby', // draft, please review
  SYS_NEXT_MAINT: 'Další údržba', // draft, please review
  SYS_FAULT_LAST: 'Poslední porucha / hlášení', // draft, please review
  SYS_FAULT_CTRL: 'Poslední porucha regulátoru', // draft, please review
  SYS_FAULT_SERVICE: 'Servisní kód', // draft, please review
  SYS_FAULT_CAUSE: 'Možná příčina', // draft, please review
  SYS_FAULT_FIX: 'Opatření', // draft, please review
  SYS_FAULT_CLASS: 'Třída poruchy', // draft, please review
  SYS_FAULT_ADD: 'Doplňkový kód {0}', // draft, please review
  SYS_FAULT_UNKNOWN: 'Není v databázi', // draft, please review
  SYS_FAULT_SCOPE: 'Pouze pro: {0}', // draft, please review
  SYS_FAULT_MACHINE: 'Strojově přeloženo, neověřeno.', // draft, please review
  SYS_FAULT_FALLBACK: 'Zatím nepřeloženo: toto je text v původním jazyce.', // draft, please review
  SYS_FAULT_RAW_ONLY: 'Pro toto zařízení není k dispozici vysvětlení.', // draft, please review
  SYS_FAULT_SEARCH: 'Vyhledat kód poruchy', // draft, please review
  SYS_FAULT_SEARCH_HINT:
    'Zadejte kód a doplňkový kód z displeje, např. H08, 6A 227 nebo 1018.', // draft, please review
  SYS_FAULT_SOURCE: '{0} · {1} · verze {2} · {3} záznamů', // draft, please review
  SYS_FAULT_PACK_MISSING:
    'Nejsou nainstalována vysvětlení pro chybové kódy {0}. Balíček nainstalujte na stránce Stáhnout/Nahrát; uloží se v bráně a je dostupný v každém prohlížeči.', // draft, please review
  SYS_FAULT_PACK_SHORT: 'Vysvětlení není nainstalováno', // draft, please review
  SYS_FAULT_PACK_REMOVE: 'Odebrat', // draft, please review
  SYS_FAULT_PACK_ERROR: 'Stažení se nezdařilo: {0}', // draft, please review
  SYS_FAULT_PACK_DISCLAIMER:
    'Vysvětlení pocházejí z balíčku a jsou poskytována bez záruky správnosti a úplnosti. Použití je na vlastní nebezpečí; řiďte se dokumentací svého produktu.', // draft, please review
  SYS_FAULT_PACK_HELP:
    'Stáhněte si balíček pro svého výrobce a jazyk a poté jej nainstalujte na stránce Stáhnout/Nahrát.', // draft, please review
  SYS_FAULT_PACK_DOWNLOAD: 'Seznam balíčků', // draft, please review
  SYS_FAULT_PACK_FILE: 'Přejít na Stáhnout/Nahrát', // draft, please review
  SYS_FAULT_PACK_INSTALLED: 'Balíček chybových kódů nainstalován.', // draft, please review
  SYS_FAULT_PACK_UPLOAD_HINT:
    'Vysvětlení chybových kódů výrobce: co kód znamená, možná příčina a co udělat. Balíček (.json) se uloží do brány bez restartu.', // draft, please review
  SYS_FAULT_PACK_UPLOAD_TEXT:
    'Klikněte pro výběr nebo sem přetáhněte balíček chybových kódů (.json)', // draft, please review
  SYS_FAULT_PACK_NO_DEVICE:
    'V tomto systému není žádné zařízení {0}, proto se balíček nenainstaloval. Balíček se používá jen pro zařízení své značky.', // draft, please review
  SYS_FAULT_PACK_NO_BRAND:
    'Balíček nebyl nainstalován: zařízení bez značky (například {0}) jej nemohou používat. Nastavte značku v části Přizpůsobení (vyberte zařízení, poté Přejmenovat) a balíček nainstalujte znovu.', // draft, please review
  SYS_FAULT_NO_BRAND:
    'Toto zařízení nehlásí žádnou značku, proto nelze vysvětlit jeho chybové kódy. Nastavte značku v části Přizpůsobení: vyberte zařízení, poté Přejmenovat.', // draft, please review
  SYS_FAULT_SET_BRAND: 'Otevřít Přizpůsobení', // draft, please review
  CZ_NO_BRAND: 'bez značky', // draft, please review
  SYS_FAULT_PACK_TITLE: 'Balíčky chybových kódů', // draft, please review
  SYS_FAULT_PACK_UNSUPPORTED:
    'Tato brána nemůže ukládat balíčky chybových kódů. Potřebuje novější firmware a flash alespoň 16 MB.', // draft, please review
  SYS_FAULT_NONE: 'Žádná uložená porucha.', // draft, please review
  SYS_FAULT_UNTIL_NOW: 'do nynějška', // draft, please review
  SYS_SEV_INFO: 'Provozní hlášení', // draft, please review
  SYS_SEV_SERVICE: 'Servis / údržba', // draft, please review
  SYS_SEV_WARN: 'Porucha (omezený provoz)', // draft, please review
  SYS_SEV_ERROR: 'Závažná porucha', // draft, please review
  SYS_SEV_UNKNOWN: 'Neznámé', // draft, please review
  SYS_MAINTENANCE: 'Údržba', // draft, please review
  REQUIRES_HARDWARE: 'Pole {0} je povinné',
  UPLOAD_FIRMWARE: 'Nahrát',
  GPIO_RX: 'Rx',
  GPIO_TX: 'Tx',
  GPIO_LED: 'LED',
  NTP_STATUS: 'NTP {0}',
  FLASH_MEMORY: 'Flash',
  NUM_DEVICES: '{num} Zařízení',
  MAC_ADDRESS: 'Adresa MAC',
  MQTT_STATUS: 'MQTT {0}',
  ACTIVE_STATUS: 'Aktivní',
  INACTIVE_STATUS: 'Neaktivní',
  CONNECTED_STATUS: 'Připojeno',
  DISCONNECTED_STATUS: 'Odpojeno',
  MQTT_HEARTBEAT: 'Heartbeat'
};

export default cs;
