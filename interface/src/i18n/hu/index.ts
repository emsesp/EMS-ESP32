import type { Translation } from '../i18n-types';

const hu: Translation = {
  LANGUAGE: 'Nyelv',
  RETRY: 'Újrapróbálás', // DeepL
  IS_REQUIRED: 'A {0} mező kitöltése kötelező', // DeepL
  SIGN_IN: 'Bejelentkezés',
  SIGN_IN_SUBTITLE: 'Átjáró az EMS fűtési rendszerekhez', // DeepL
  SIGN_OUT: 'Kijelentkezés',
  USERNAME: 'Felhasználónév',
  PASSWORD: 'Jelszó',
  APPLICATION_SETTINGS: 'Alkalmazásbeállítások',
  AP_SETTINGS: 'Hozzáférési pont beállításai',
  NETWORK_SETTINGS: 'Hálózati beállítások',
  NTP_SETTINGS: 'NTP-beállítások',
  MQTT_SETTINGS: 'MQTT-beállítások',
  EMS_BUS_SETTINGS: 'EMS busz beállításai',
  HELP: 'Súgó',
  LOGGED_IN: 'Bejelentkezett: {name}', // DeepL
  IDLE_LOGOUT: 'Kijelentkeztetve inaktivitás miatt', // DeepL
  IDLE_TIMEOUT: 'Kijelentkezés inaktivitás esetén', // DeepL
  PLEASE_SIGNIN: 'Kérjük, jelentkezzen be a folytatáshoz', // DeepL
  UPLOAD_SUCCESSFUL: 'A feltöltés sikeresen megtörtént', // DeepL
  DOWNLOAD_SUCCESSFUL: 'Sikeres letöltés',
  INVALID_LOGIN: 'Helytelen felhasználónév vagy jelszó', // DeepL
  NETWORK: 'Hálózat',
  SECURITY: 'Biztonság',
  ONOFF_CAP: 'BE/KI',
  ONOFF: 'be/ki',
  TYPE: 'Típus',
  ENTITIES: 'entitások',
  EXPORT: 'Export', // DeepL
  FAVORITES: 'Kedvencek',
  CLIENT_ID: 'Kliensazonosító',
  DEVICE_ID: 'Eszközazonosító',
  PRODUCT_ID: 'Termékazonosító',
  ENTITY_ID: 'Entitásazonosító',
  SENSOR_ID: 'Szenzorazonosító',
  TYPE_ID: 'Típusazonosító',
  DEVICE: 'Eszköz',
  BRAND: 'Márka',
  VERSION: 'Verzió',
  ENTITY_NAME: 'Entitás neve',
  VALUE: 'Érték',
  DEVICES: 'Eszközök',
  SENSORS: 'Szenzorok',
  AUTOMATION: 'Automatizálás',
  CONNECTIVITY: 'Kapcsolódás',
  MAINTENANCE: 'Karbantartás',
  CHANGE_VALUE: 'Érték módosítása',
  CANCEL: 'Mégse', // DeepL
  REMOVE_ALL: 'Összes Eltávolítása', // DeepL
  APPLY_CHANGES: 'Változtatások alkalmazása ({0})',
  UPDATE: 'Frissítés',
  REMOVE: 'Törlés', // DeepL
  RESET: 'Visszaállítás', // DeepL
  PROBLEM_UPDATING: 'Frissítési probléma', // DeepL
  PROBLEM_LOADING: 'Betöltési hiba', // DeepL
  ANALOG_SENSORS: 'Analóg szenzorok',
  SETTINGS: 'Beállítások',
  SETTINGS_UPDATED: 'Beállítások frissítve',
  NAME_UPDATED: 'Név frissítve',
  SENSOR_UPDATED: 'Szenzor frissítve',
  ANALOG_SENSOR_UPDATED: 'Analóg szenzor frissítve',
  OFFSET: 'Eltolás', // DeepL
  FACTOR: 'Tényező', // DeepL
  FREQ: 'Gyakoriság', // DeepL
  DUTY_CYCLE: 'Működési ciklus', // DeepL
  UNIT: 'UoM', // DeepL
  STARTVALUE: 'Kezdőérték', // DeepL
  EDIT: 'Szerkesztés',
  TEMP_SENSORS: 'Hőmérséklet-szenzorok',
  WRITE_CMD_SENT: 'Parancs elküldve', // DeepL
  EMS_BUS_WARNING:
    'Az EMS-busz kapcsolata megszakadt. Ha ez a figyelmeztetés néhány másodperc elteltével is fennáll, kérjük, ellenőrizze a beállításokat és a kártya profilját.', // DeepL
  CONNECTED: 'Csatlakoztatva', // DeepL
  TX_ISSUES: 'Adási problémák – ellenőrizze az adási módot', // DeepL
  DISCONNECTED: 'Nincs kapcsolat', // DeepL
  EMS_BUS_STATUS: 'EMS {0}',
  DATA_TRAFFIC: 'Adatforgalom',
  EMS_DEVICE: 'EMS-eszköz', // DeepL
  SUCCESS: 'SIKER',
  FAIL: 'HIBA', // DeepL
  QUALITY: 'MINŐSÉG',
  STATUS_NAMES: [
    'Fogadott EMS táviratok (Rx)',
    'EMS olvasások (Tx)',
    'EMS írások (Tx)',
    'Hőmérséklet-szenzor olvasások',
    'Analóg szenzor olvasások',
    'MQTT publikálások',
    'API hívások',
    'Syslog üzenetek'
  ],
  NUM_DAYS: '{num} nap{{s}}',
  NUM_SECONDS: '{num} másodperc{{s}}',
  NUM_HOURS: '{num} óra{{s}}',
  NUM_MINUTES: '{num} perc{{s}}',
  APPLICATION: 'Alkalmazás',
  CUSTOMIZATIONS: 'Egyedi beállítások',
  APPLICATION_RESTARTING: 'Az EMS-ESP újraindul',
  BOARD_PROFILE: 'Fórumprofil', // DeepL
  CUSTOM: 'Egyéni', // DeepL
  GPIO_OF: '{0} GPIO',
  BUTTON: 'Gomb',
  TEMPERATURE: 'Hőmérséklet',
  PHY_TYPE: 'Eth PHY típus', // DeepL
  DISABLED: 'letiltva',
  TX_MODE: 'EMS Tx üzemmód', // DeepL
  EMS_BUS: 'EMS busz',
  EMS_BUS_ID: 'EMS busz azonosító',
  HARDWARE: 'Hardver',
  LANGUAGE_ENTITIES: 'Nyelv (eszközök esetében)', // DeepL
  HIDE_LED: 'LED elrejtése',
  ENABLE_TELNET: 'Telnet-konzol engedélyezése', // DeepL
  ENABLE_ANALOG: 'Analóg szenzorok engedélyezése',
  CONVERT_FAHRENHEIT: 'A hőmérsékleti értékeket alakítsa át Fahrenheit-re', // DeepL
  READONLY:
    'Olvasási mód engedélyezése (minden kimenő EMS Tx írási parancsot blokkol)', // DeepL
  WRITE_PROTECTION:
    'Védje az EMS-eszközöket az ismételt és gyakori írási műveletektől', // DeepL
  WRITE_LIMIT: 'Maximális írási műveletek száma percenként (0 = nincs korlát)', // DeepL
  WRITE_LIMIT_REFUSE:
    'A korlátot meghaladó szövegek elutasítása (ellenkező esetben csak figyelmeztetés kerül naplózásra)', // DeepL
  UNDERCLOCK_CPU: 'A CPU sebességének csökkentése', // DeepL
  REMOTE_TIMEOUT: 'Távoli időkorlát', // DeepL
  REMOTE_TIMEOUT_EN: 'A távvezérlés letiltása hiányzó szobahőmérséklet esetén', // DeepL
  HEATINGOFF: 'Indítsa el a kazánt kikapcsolt kényszerfűtés mellett', // DeepL
  MIN_DURATION: 'Várakozási idő',
  ENABLE_SHOWER_TIMER: 'Zuhanyidőzítő engedélyezése',
  ENABLE_SHOWER_ALERT: 'Zuhanyozási figyelmeztetés engedélyezése', // DeepL
  TRIGGER_TIME: 'Kiváltási idő', // DeepL
  COLD_SHOT_DURATION: 'Hidegindítás időtartama', // DeepL
  FORMATTING_OPTIONS: 'Formázási beállítások', // DeepL
  BOOLEAN_FORMAT_DASHBOARD: 'Boole-formátumú web', // DeepL
  BOOLEAN_FORMAT_API: 'Boole-formátumú API/MQTT', // DeepL
  ENUM_FORMAT: 'Enum formátumú API/MQTT', // DeepL
  INDEX: 'Tartalomjegyzék', // DeepL
  ENABLE_PARASITE: 'Engedélyezze az 1-Wire parazita tápellátást', // DeepL
  LOG_HEX: 'Az EMS-telegramok hexadecimális formátumban történő naplózása', // DeepL
  ENABLE_SYSLOG: 'Syslog engedélyezése',
  LOG_LEVEL: 'Naplózási szint',
  MARK_INTERVAL: 'Jelölje meg az intervallumot', // DeepL
  SECONDS: 'másodperc',
  MINUTES: 'percek', // DeepL
  HOURS: 'órák', // DeepL
  RESTART: 'Újraindítás',
  RESTART_TEXT:
    'A rendszerbeállítások módosításainak érvénybe lépéséhez az EMS-ESP-t újra kell indítani.', // DeepL
  RESTART_CONFIRM: 'Biztosan újra szeretné indítani az EMS-ESP-t?', // DeepL
  COMMAND: 'Parancsok', // DeepL
  CUSTOMIZATIONS_RESTART: 'Minden egyedi beállítást eltávolítottunk. Újraindítás…', // DeepL
  CUSTOMIZATIONS_FULL:
    'A kiválasztott entitások száma meghaladta a korlátot. Kérjük, többszörös lépésekben mentse el őket!', // DeepL
  CUSTOMIZATIONS_SAVED: 'Egyedi beállítások frissítve', // DeepL
  CUSTOMIZATIONS_HELP_1:
    'Válasszon ki egy eszközt, és testreszabja az entitások beállításait', // DeepL
  CUSTOMIZATIONS_HELP_2: 'kedvencnek jelölés', // DeepL
  CUSTOMIZATIONS_HELP_3: 'írási művelet letiltása', // DeepL
  CUSTOMIZATIONS_HELP_4: 'kizárás a MQTT-ből és az API-ból', // DeepL
  CUSTOMIZATIONS_HELP_5: 'elrejtés az Eszközökből', // DeepL
  CUSTOMIZATIONS_HELP_6: 'törlés a memóriából', // DeepL
  SELECT_DEVICE: 'Válasszon ki egy eszközt', // DeepL
  MODIFIED: 'Módosítva',
  RESET_SELECTED: 'A kijelölt visszaállítása', // DeepL
  OPTIONS: 'Beállítások', // DeepL
  NAME: 'Név',
  CUSTOMIZATIONS_RESET: 'Biztosan el akarja távolítani az összes egyedi beállítást?', // DeepL
  SYSTEM_INFORMATION: 'Rendszerinformációk',
  HELP_INFORMATION_1:
    'Látogasson el az online wikire, ahol megtalálja az EMS-ESP beállításához szükséges utasításokat.', // DeepL
  HELP_INFORMATION_2:
    'Ha élő közösségi csevegésben szeretnél részt venni, csatlakozz a Discord-szerverünkhöz', // DeepL
  HELP_INFORMATION_3: 'Funkció igénylése vagy hiba jelentése', // DeepL
  HELP_INFORMATION_4:
    'Probléma bejelentésekor adja meg a rendszer adatait a gyorsabb válasz érdekében', // DeepL
  HELP_INFORMATION_5:
    'Az EMS-ESP-t önkéntesek fejlesztik. Egy borravaló a Ko-fi-n segít a projekt folytatásában',
  UPLOAD: 'Feltöltés',
  DOWNLOAD: 'Letöltés',
  INSTALL: 'Telepítés',
  REINSTALL: 'Újratelepítés',
  REINSTALL_CONFIRM: 'Biztosan újra szeretné telepíteni a(z) {0} verziót?',
  FAILED: 'sikertelen',
  SYSTEM: 'Rendszer',
  SYSTEM_LOG: 'Rendszernapló',
  STATUS: 'Állapot',
  DOWNLOAD_UPLOAD: 'Letöltés/Feltöltés',
  CLOSE: 'Bezárás',
  COMMAND_GUEST: 'A vendégek futtathatják ezt a parancsot', // DeepL
  TOKENS_RESET:
    'Ez a frissítés az hozzáférési tokeneket egy új eszközkulccsal írja alá, így a meglévő API-hozzáférési tokenek már nem működnek. Hozzon létre egy API-kulcsot minden olyan integrációhoz, amely az API-t használja (például a Home Assistant), és azt használja a régi token helyett.', // DeepL
  API_KEYS: 'API-kulcsok',
  API_KEYS_TEXT:
    'Az API-kulcsok lehetővé teszik, hogy olyan integrációk, mint a Home Assistant és a szkriptek, használhassák az API-t. A kulcsot az „Authorization: Bearer <KULCS>” fejlécben kell elküldeni. Az olvasási kulcsok értékeket olvashatnak és olyan parancsokat futtathatnak, amelyeket a vendégek is futtathatnak, míg az olvasási és írási kulcsok mindent megtehetnek, amit egy rendszergazda az API-n keresztül megtehet.', // DeepL
  API_KEY_ACCESS: 'Hozzáférés',
  API_KEY_READ: 'Olvasás',
  API_KEY_READ_WRITE: 'Olvasás és Írás', // DeepL
  API_KEY_SHOW_ONCE:
    'Másolja ki most ezt a kulcsot, és őrizze meg biztonságos helyen. Ezután már nem jelenik meg újra.', // DeepL
  CREATED: 'Létrehozva',
  COPY: 'Szöveg', // DeepL
  COPIED: 'Másolva',
  USE: 'Használja', // DeepL
  FACTORY_RESET: 'Gyári Beállítások', // DeepL
  SYSTEM_FACTORY_TEXT_DIALOG:
    'Biztosan vissza szeretné állítani az EMS-ESP-t a gyári alapbeállításokra?', // DeepL
  STABLE: 'Stabil',
  DEVELOPMENT: 'Fejlesztés', // DeepL
  UPTIME: 'A rendszer rendelkezésre állási ideje', // DeepL
  LAST_RESTART: 'Utolsó újraindítás',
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
  POWER_AND_RESET: 'Bekapcsolás és visszaállítás', // DeepL
  FREE_MEMORY: 'Szabad memória',
  BUFFER_SIZE: 'Maximális pufferméret', // DeepL
  COMPACT: 'Tömör', // DeepL
  SUMMARY: 'Összefoglalás', // DeepL
  SHOW_MORE: '{n} további elem megjelenítése', // DeepL
  SHOW_LESS: 'Kevesebbet mutatni', // DeepL
  COREDUMP: 'Crash Dump', // DeepL
  DOWNLOAD_SYSTEM_BACKUP: 'Rendszermentés', // DeepL
  ERROR: 'Váratlan hiba történt, kérjük, próbálja meg újra', // DeepL
  TIME_SET: 'Beállított idő', // DeepL
  MANAGE_USERS: 'Felhasználók kezelése',
  USER_WARNING: 'Legalább egy rendszergazdai felhasználót kell beállítania', // DeepL
  ADD: 'Hozzáadás',
  TELNET_ENABLED:
    'A Telnet-konzol engedélyezve van. A Telnet nem titkosított, ezért ha nem használja, kapcsolja ki az Alkalmazásbeállítások menüben.', // DeepL
  TOO_MANY_LOGINS:
    'Túl sok sikertelen bejelentkezési kísérlet történt, próbálja meg újra néhány perc múlva', // DeepL
  PASSWORD_KEEP: 'Hagyja üresen, ha meg kívánja tartani a jelenlegi jelszót', // DeepL
  SETUP_TITLE: 'Állítsa be a jelszavait',
  SETUP_TEXT:
    'Ez az eszköz még mindig a gyári jelszavakat használja. Mielőtt továbbmenne, állítsa be a saját jelszavát.', // DeepL
  SETUP_ADMIN_PASSWORD: '{name} új jelszava', // DeepL
  SETUP_AP_PASSWORD: 'Új hozzáférési pont jelszava', // DeepL
  SETUP_AP_REQUIRED:
    'Még nincs beállítva Wi-Fi-hálózat, ezért az hozzáférési ponton keresztül lehet belépni. 8–63 karakter, az hozzáférési pont következő indításakor kerül felhasználásra.', // DeepL
  SETUP_AP_OPTIONAL:
    'Ajánlott. 8–63 karakter, a hozzáférési pont következő indításakor lép érvénybe. Ha üresen hagyja, a jelenlegi beállítás marad érvényben.', // DeepL
  SETUP_AP_DEFAULT:
    'A hozzáférési pont még mindig a gyári jelszót használja. Állítsa be a sajátját a Hozzáférési pont beállításaiban.', // DeepL
  SETUP_VIEW_USER:
    'Opcionális: hozzon létre egy csak olvasási jogosultsággal rendelkező vendégfelhasználót.', // DeepL
  NETWORK_CORS_ORIGIN_HELP:
    'A böngészőből az API-t meghívó webcím, például http://homeassistant.local:8123', // DeepL
  NETWORK_CORS_WILDCARD:
    'A * jel használatával a hálózatodon lévő bármely, böngészőben megnyitott weboldal meghívhatja az API-t. Ehelyett inkább állítsd be a pontos címet.', // DeepL
  NETWORK_ALLOWED_HOSTS: 'Megengedett gazdagépnevek', // DeepL
  NETWORK_ALLOWED_HOSTS_HELP:
    'Az eszköz böngészőben megnyitható további nevek, például EMS-ESP.fritz.box vagy egy fordított proxy neve. IP-címe, gazdagépneve és gazdagépnév.local mindig működnek.', // DeepL
  NOT_ENABLED: 'Nincs engedélyezve',
  MQTT_ERRORS: 'MQTT hibák',
  DISCONNECT_REASON: 'A kapcsolat megszakításának oka', // DeepL
  MQTT_BASE_TOPIC: 'Alapvető téma', // DeepL
  LAST_DISCONNECT: 'Utolsó lekapcsolás', // DeepL
  CONNECTED_SINCE: 'Csatlakozva:', // DeepL
  ENABLE_MQTT: 'MQTT engedélyezése',
  BROKER: 'Broker', // DeepL
  BASE_TOPIC: 'Alap', // DeepL
  MQTT_FORMAT: 'Téma/adatformátum', // DeepL
  MQTT_NEST_1: 'Egyetlen témakörbe ágyazva', // DeepL
  MQTT_NEST_2: 'Egyes témák', // DeepL
  MQTT_RESPONSE: 'A parancsok kimenetét tegyük közzé egy `response` témában', // DeepL
  MQTT_PUBLISH_TEXT_1: 'Az egyértékű témákat változáskor tegyük közzé', // DeepL
  MQTT_PUBLISH_TEXT_2: 'Közzététel parancsok témákban (ioBroker)', // DeepL
  MQTT_PUBLISH_TEXT_3: 'Engedélyezze az MQTT-felfedezést', // DeepL
  MQTT_PUBLISH_TEXT_4: 'Előtag a felfedezési témákhoz', // DeepL
  MQTT_PUBLISH_TEXT_5: 'Felfedezés típusa', // DeepL
  MQTT_INPUT_NUMBER_FORMAT: 'Számformátum bevitele', // DeepL
  MQTT_PUBLISH_INTERVALS: 'Közzétételi időközök', // DeepL
  MQTT_INT_BOILER: 'Kazánok és hőszivattyúk',
  MQTT_INT_THERMOSTATS: 'Termosztátok',
  MQTT_INT_SOLAR: 'Napelemek', // DeepL
  MQTT_INT_MIXER: 'Keverőmodulok', // DeepL
  MQTT_INT_WATER: 'Vízmodulok', // DeepL
  MQTT_QUEUE: 'MQTT-sor', // DeepL
  DEFAULT: 'Alapértelmezett',
  MQTT_ENTITY_FORMAT: 'Entitás-azonosító formátum', // DeepL
  MQTT_ENTITY_FORMAT_0: 'Egyetlen példány, hosszú név (v3.4)', // DeepL
  MQTT_ENTITY_FORMAT_1: 'Egyetlen példány, rövid név', // DeepL
  MQTT_ENTITY_FORMAT_2: 'Több példány, rövid név', // DeepL
  MQTT_CLEAN_SESSION: 'Tiszta munkamenet beállítása', // DeepL
  MQTT_RETAIN_FLAG: 'Mindig állítsa be a retain jelzőt', // DeepL
  MQTT_COMMANDS: 'MQTT-n keresztül fogadott parancsok', // DeepL
  MQTT_COMMANDS_0: 'Ki, csak értékek olvasása', // DeepL
  MQTT_COMMANDS_1: 'Értékek módosítása és parancsok végrehajtása', // DeepL
  MQTT_COMMANDS_2: 'Minden, beleértve a rendszerparancsokat is', // DeepL
  INACTIVE: 'Inaktív',
  ACTIVE: 'Aktív',
  UNKNOWN: 'Ismeretlen',
  SET_TIME: 'Idő Beállítása',
  SET_TIME_TEXT:
    'Az idő beállításához írja be az alábbi mezőbe a helyi dátumot és időt', // DeepL
  LOCAL_TIME: 'Helyi idő',
  UTC_TIME: 'UTC-idő', // DeepL
  ENABLE_NTP: 'NTP engedélyezése',
  NTP_SERVER: 'NTP-kiszolgáló', // DeepL
  TIME_ZONE: 'Időzóna',
  ACCESS_POINT: 'Hozzáférési pont', // DeepL
  AP_PROVIDE: 'Hozzáférési pont engedélyezése',
  AP_PROVIDE_TEXT_2: 'Ha nincs hálózati kapcsolat', // DeepL
  AP_PROVIDE_TEXT_3: 'Soha',
  AP_PREFERRED_CHANNEL: 'Előnyben részesített csatorna',
  AP_HIDE_SSID: 'SSID elrejtése',
  AP_CLIENTS: 'AP-ügyfelek', // DeepL
  AP_MAX_CLIENTS: 'Maximális ügyfélszám', // DeepL
  AP_LOCAL_IP: 'Helyi IP-cím', // DeepL
  IDLE: 'Tétlen',
  SCAN_AGAIN: 'Újra beolvasás', // DeepL
  NETWORK_NO_WIFI: 'Nem található Wi-Fi-hálózat', // DeepL
  NETWORK_BLANK_BSSID: 'hagyja üresen, ha csak az SSID-t szeretné használni', // DeepL
  TX_POWER: 'Adási teljesítmény', // DeepL
  HOSTNAME: 'Gépnév', // DeepL
  NETWORK_DISABLE_SLEEP: 'A Wi-Fi alvó üzemmód letiltása', // DeepL
  NETWORK_LOW_BAND: 'Használjon alacsonyabb Wi-Fi sávszélességet', // DeepL
  NETWORK_USE_DNS: 'Engedélyezze az mDNS szolgáltatást', // DeepL
  NETWORK_ENABLE_CORS: 'Engedélyezze a CORS-t', // DeepL
  NETWORK_CORS_ORIGIN: 'CORS eredet',
  NETWORK_FIXED_IP: 'Használjon fix IP-címet', // DeepL
  NETWORK_GATEWAY: 'Átjáró', // DeepL
  NETWORK_SUBNET: 'Alhálózati maszk',
  NETWORK_DNS: 'DNS-kiszolgálók', // DeepL
  ADDRESS_OF: '{0} cím',
  ADMINISTRATOR: 'Rendszergazda',
  GUEST: 'Vendég',
  NEW: 'Új',
  NEW_ENTITY_NAME: 'Az entitás új neve',
  MIN: 'min',
  MAX: 'max',
  BLOCK_NAVIGATE_1: 'Vannak mentetlen módosításai', // DeepL
  BLOCK_NAVIGATE_2:
    'Ha másik oldalra lép, a mentetlen módosítások elvesznek. Biztosan el akarja hagyni ezt az oldalt?', // DeepL
  UPLOAD_ABORTED: 'A feltöltés megszakadt', // DeepL
  BLOCK_BUSY_1: 'Még folyamatban', // DeepL
  BLOCK_BUSY_2:
    'Ha most elhagyja ezt az oldalt, az alkalmazás leáll. Biztosan el akarja hagyni az oldalt?', // DeepL
  DISCARD: 'Elvetés',
  COMMANDS_UPDATED: 'Parancsok frissítve',
  V_REQUIRED: 'Kötelező',
  V_BETWEEN: 'Hosszuknak {min} és {max} között kell lennie', // DeepL
  V_MAX_CHARS: '{max} karakter vagy annál kevesebb lehet', // DeepL
  V_CHARS: 'Hossza {min}–{max} karakter között kell lennie', // DeepL
  V_IN_USE: 'Már használatban', // DeepL
  V_IP: 'IP-címnek kell lennie',
  V_HOSTNAME: 'Érvényes gazdagépnévnek kell lennie', // DeepL
  V_IP_OR_HOSTNAME: 'IP-címnek vagy gazdagépnévnek kell lennie', // DeepL
  V_NAME: 'Legfeljebb {max} karakter: betűk, számok vagy _', // DeepL
  V_USERNAME: 'Legfeljebb {max} karakter: betűk, számok, _ vagy .', // DeepL
  V_DAY: 'Válasszon ki legalább egy napot', // DeepL
  V_HEX: 'Hexadecimális számnak kell lennie',
  V_FINGERPRINT: 'SHA-1 ujjlenyomatnak kell lennie (40 hexadecimális számjegy)',
  V_EXAMPLE: 'Így kell kinéznie: {example}',
  V_NOT_DEFAULT: 'Válasszon másik jelszót', // DeepL
  ZERO_DISABLES: 'A 0 kikapcsolja', // DeepL
  MINUS_ONE_DISABLES: '-1 kikapcsolja',
  LED_TYPE: 'LED-típus', // DeepL
  PHY_POWER: 'PHY tápellátás',
  PHY_CLOCK: 'PHY óra', // DeepL
  AUTO: 'Auto',
  PORT: 'Port',
  TIMEOUT: 'Időkorlát', // DeepL
  HOST: 'Gazdagép', // DeepL
  SMTP_SERVER: 'SMTP-kiszolgáló', // DeepL
  KEEP_ALIVE: 'Tartsa életben', // DeepL
  MQTT_REFRESH: 'MQTT frissítése',
  MQTT_REFRESHED: 'MQTT frissítve',
  MQTT_R_USER: 'A felhasználó által leválasztva', // DeepL
  MQTT_R_TCP: 'A TCP-kapcsolat lezárult', // DeepL
  MQTT_R_PROTOCOL: 'A protokoll verziója nem elfogadott', // DeepL
  MQTT_R_ID: 'Ügyfél-azonosító elutasítva', // DeepL
  MQTT_R_SERVER: 'A szerver nem elérhető', // DeepL
  MQTT_R_CREDENTIALS: 'Hibás hitelesítő adatok',
  MQTT_R_AUTH: 'Nincs jogosultság',
  MQTT_R_FINGERPRINT: 'A TLS ujjlenyomat nem egyezik',
  GPIO_INVALID: 'Érvénytelen GPIO-beállítások',
  CONNECTED_VIA: 'Kapcsolat: {0}',
  NETWORK_NOT_FOUND: 'A hálózat nem található', // DeepL
  CONNECTION_FAILED: 'A csatlakozás nem sikerült', // DeepL
  CONNECTION_LOST: 'Megszakadt a kapcsolat',
  AP_LINGERING: 'Várakozás tétlen állapotig', // DeepL
  NONE: 'Nincs',
  LOG_NO_CONNECTION: 'Nincs kapcsolódás a naplózási szolgáltatással', // DeepL
  CHECK_SYSTEM_LOG:
    'Ellenőrizze a rendszer naplóját az esetleges okok felderítése érdekében', // DeepL
  VALUE_TYPE: 'Értéktípus',
  DEFAULT_VALUE: 'Alapértelmezett érték',
  DEFAULT_NAME: 'Alapértelmezett név',
  ALWAYS_OFF: 'Mindig ki',
  ALWAYS_ON: 'Mindig be van kapcsolva', // DeepL
  NO_DATA:
    'Még nincsenek kedvencek. Jelölje meg őket a {customizations} menüpontban, vagy tekintse meg az összes entitást a {devices} menüpontban.', // DeepL
  STAY: 'Maradjon', // DeepL
  LEAVE: 'Hagyja', // DeepL
  MENU: 'Menü',
  MORE: 'Tovább', // DeepL
  SHOW_PASSWORD: 'Jelszó megjelenítése',
  STATUS_RUNNING: 'Az EMS-ESP fut',
  NUM_ERRORS: '{num} hiba',
  NUM_WARNINGS: '{num} figyelmeztetés',
  LOG_SINCE_START: 'Újraindítás óta:', // draft, please review
  LOG_LATEST: 'Legutóbb {time}: {text}', // draft, please review
  HEAP: 'Heap',
  METER_USED: '{used} / {total} {unit} felhasználva', // DeepL
  MAX_BLOCK: '{num} KB maximális blokk', // DeepL
  MAX_BLOCK_HELP:
    'A „Max block” az a legnagyobb heap-tömb, amelyet egyszerre lehet allokálni. 40 KB alatt a webes felület és a MQTT meghibásodhat.', // DeepL
  FLASH_CHIP: 'Flash-chip', // DeepL
  FILE_SYSTEM: 'Fájlrendszer',
  DETAILS: 'Részletek',
  RECONNECTS: 'Újracsatlakozás', // DeepL
  CONNECTS: 'Csatlakozik', // DeepL
  ACTIVITY_HELP:
    'Néhány Rx-hiba normális. A sok Tx-hiba általában azt jelenti, hogy a kazánhoz nem megfelelő Tx-mód van beállítva.', // DeepL
  PAUSE: 'Szünet',
  RESUME: 'Önéletrajz', // DeepL
  LOG_PAUSED: 'Szüneteltetve, új sorok visszatartva: {num}', // DeepL
  CLEAR: 'Törlés',
  FILTER_LINES: 'Szűrősorok', // DeepL
  SCHEDULER: 'Ütemező',
  SCHEDULER_HELP_1:
    'Parancsokat automatizálhatja az alábbiakban megadott ütemezett események hozzáadásával', // DeepL
  SCHEDULER_HELP_2: 'indításkor',
  SCHEDULE: 'Ütemező', // DeepL
  TIME: 'Idő', // DeepL
  TIMER: 'Időzítő',
  ONCHANGE: 'Változás esetén', // DeepL
  CONDITION: 'Feltétel',
  SCHEDULE_UPDATED: 'Ütemező frissült', // DeepL
  CUSTOM_ENTITIES: 'Egyéni entitások', // DeepL
  ENTITIES_HELP_1:
    'Egyéni EMS-entitások vagy dinamikus felhasználói változók definiálása', // DeepL
  ENTITIES_UPDATED: 'Frissített entitások', // DeepL
  WRITEABLE: 'Írható',
  SHOWING: 'Megjelenítés', // DeepL
  SEARCH: 'Keresés',
  CERT: 'CA-tanúsítvány (PEM)',
  ENABLE_TLS: 'TLS engedélyezése',
  TLS_CHECK: 'Ellenőrizze a brókert a', // DeepL
  TLS_CHECK_CA: 'CA-tanúsítvány',
  TLS_CHECK_FINGERPRINT: 'Tanúsítvány ujjlenyomata (SHA-1)',
  TLS_CHECK_NONE: 'Nincs, nem jelölve', // DeepL
  TLS_NOT_CHECKED:
    'A kapcsolat titkosított, de a közvetítő hitelességét nem ellenőrzik, így a hálózaton lévő egy másik eszköz is eljátszhatja a szerepét.', // DeepL
  TLS_CA_NEEDS_TIME:
    'A tanúsítvány dátumellenőrzéséhez helyes eszközidő szükséges - engedélyezze az NTP-t, vagy állítsa be az időt kézzel', // DeepL
  ON: 'A', // DeepL
  OFF: 'Ki',
  POLARITY: 'Polaritás',
  ACTIVEHIGH: 'Aktív magas', // DeepL
  ACTIVELOW: 'Aktív alacsony', // DeepL
  UNCHANGED: 'Változatlan',
  SECURITY_1: 'Felhasználók hozzáadása vagy eltávolítása',
  DOWNLOAD_UPLOAD_1: 'Beállítások letöltése és feltöltése',
  MODULES: 'Modulok',
  MODULES_1: 'Külső modulok aktiválása vagy deaktiválása',
  NETWORK_DESC: 'Wi-Fi, Ethernet és gépnév',
  AP_DESC: 'Saját hotspot a beállításhoz és tartalék hozzáféréshez',
  MQTT_DESC: 'Broker, témák és felderítés',
  APPLICATION_DESC: 'EMS busz, panel, szenzorok és formázás',
  NTP_DESC: 'Időszerver és időzóna',
  FIRMWARE_DESC: 'Verzió, frissítések és helyreállítás',
  MODULES_UPDATED: 'Frissített modulok', // DeepL
  MODULES_NONE: 'Nem észlelt külső modulokat', // DeepL
  RENAME: 'Átnevezés',
  ENABLE_MODBUS: 'Modbus engedélyezése',
  VIEW_LOG: 'A problémák diagnosztizálásához tekintse meg a naplófájlt', // DeepL
  SERVICES: 'Szolgáltatások',
  ALLVALUES: 'Minden érték', // DeepL
  WAIT_FIRMWARE: 'A firmware feltöltése és telepítése folyamatban van', // DeepL
  INSTALL_VERSION: 'Ez telepíti a következő verziót: {0}',
  UPDATE_AVAILABLE: 'frissítés elérhető', // DeepL
  LATEST_VERSION: 'A legújabb firmware-verziót használja ({0})',
  PLEASE_WAIT: 'Kérjük, várjon', // DeepL
  RESTARTING_PRE: 'Indítás',
  RESTARTING_POST: 'Előkészítés',
  AUTO_SCROLL: 'Automatikus görgetés',
  DASHBOARD: 'Vezérlőpult',
  DEVELOPER_MODE: 'Fejlesztői mód',
  DISABLE_RESET: 'Gyári beállítások visszaállítása letiltása', // DeepL
  AUTO_FW_CHECK: 'A firmware-frissítések automatikus ellenőrzése', // DeepL
  BYTES: 'Bájt', // DeepL
  BITMASK: 'Bitmaszk',
  DUPLICATE: 'Duplikátum', // DeepL
  DASHBOARD_1:
    'Az alábbiakban az összes kedvenceként megjelölt aktív EMS-entitás, valamint az összes egyéni entitás, ütemezés és külső szenzor látható.', // DeepL
  NO_GPIO: 'Nincs elérhető GPIO', // DeepL
  PLATFORM: 'Platform',
  RELEASE_TYPE: 'Kiadás Típusa',
  FIRMWARE_VERSION_INFO: 'Firmware-verzió Információk', // DeepL
  USER_PROFILE: 'Felhasználói profil',
  ONLINE_HELP: 'online súgó',
  UPGRADE_IMPORTANT_MESSAGES: 'Fontos Frissítési Üzenetek', // DeepL
  UPGRADE_IMPORTANT_MESSAGES_2:
    'Új főverzióra frissít. Célszerű először biztonsági másolatot készíteni a rendszerről. Ellenőrizze az online súgót is, hátha vannak olyan változások, amelyek a rendszer működését megzavarhatják.', // DeepL
  UPGRADE_IMPORTANT_MESSAGES_3:
    'A 3.10-es verzió jelentős biztonsági változásokat tartalmaz. Először készítsen rendszermentést: a frissítés után a jelszavak hash-elt formában kerülnek tárolásra, és a régebbi verziók nem tudják azokat olvasni, ezért a visszaállításhoz szükség van erre a mentésre. Minden API-híváshoz API-kulcsra lesz szükség, ezért az olyan integrációkat, mint például a Home Assistant, frissíteni kell. Mielőtt továbbmenne, olvassa el a jelentős változásokat az online súgóban.', // DeepL
  WARNING_SYSTEM_BACKUP:
    'Ezzel biztonsági másolatot készít a rendszer teljes konfigurációjáról és beállításairól. A jelszavak és kulcsok nem kerülnek bele, hacsak azokat alább nem adja meg; a biztonsági másolat visszaállítása során az eszközön már meglévő jelszavak megmaradnak. A parancsok mindig benne vannak, és tartalmazhatnak hitelesítő adatokat, ezért legyen óvatos a megosztásukkal. Folytatni szeretné?', // DeepL
  BACKUP_INCLUDE_SECRETS:
    'Foglalja bele a jelszavakat és kulcsokat (amelyek szükségesek az új eszközre való visszaállításhoz)', // DeepL
  TEST_EMAIL_SUCCESSFUL: 'Teszt-e-mail elküldve', // DeepL
  SYSTEM_NAME: 'Rendszer neve',
  COMMANDS: 'Parancsok',
  COMMANDS_HELP_1:
    'Az alábbiakban határozza meg az újrafelhasználható, névvel ellátott parancsokat. Ezeket a konzolról, API/MQTT-n keresztül lehet végrehajtani, vagy az Ütemező hivatkozhat rájuk.', // DeepL
  COMMAND_EXECUTED: 'Parancsok végrehajtva', // DeepL
  PROFILES: 'Profilok', // DeepL
  PROFILE: 'Profil', // DeepL
  PROFILES_HELP_1:
    'Határozzon meg alább elnevezett beállításcsomagokat. Az ütemező egyszerre alkalmazhat egy profilt; minden lépés egy értékkel rendelkező parancs', // DeepL
  PROFILES_UPDATED: 'Profilok frissítve', // DeepL
  PROFILE_EXECUTED: 'Profil végrehajtva', // DeepL
  PROFILE_GUEST: 'Vendégek futtathatják ezt a profilt', // DeepL
  PROFILE_NONE: 'Nem található profil', // DeepL
  PROFILE_STEPS: 'Lépések', // DeepL
  PROFILE_STEP_N: 'Lépés {num}', // DeepL
  ADD_PROFILE: 'Profil hozzáadása', // DeepL
  EDIT_PROFILE: 'Profil szerkesztése', // DeepL
  ADD_STEP: 'Lépés hozzáadása', // DeepL
  MOVE_UP: 'Fel', // DeepL
  MOVE_DOWN: 'Le', // DeepL
  TARGET: 'Cél', // DeepL
  SCHEDULER_NO_PROFILES: 'Először adjon hozzá egy profilt a Profilok oldalon', // DeepL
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
  ALERT_EMAIL_DISABLED: 'Enable email in Application Settings first', // DeepL
  ALERT_MQTT_DISABLED: 'Enable MQTT in MQTT Settings first', // DeepL
  ALERT_WEBHOOK_DISABLED: 'Enable the webhook above first', // DeepL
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
  RUN: 'Futtatás',
  INTERNET_CONNECTION_CHECK: 'Az elérhető verziók online ellenőrzése', // DeepL
  UPLOAD_BACKUP_TEXT:
    'Kattintson a kiválasztáshoz, vagy helyezzen el itt egy biztonsági másolatot (.json)', // DeepL
  UPLOAD_FIRMWARE_TEXT:
    'Kattintson a kiválasztáshoz, vagy helyezzen el itt egy .bin/.md5 firmware-fájlt', // DeepL
  UPLOAD_MD5_RECEIVED: 'A kivonat beérkezett, most töltsd fel a firmware .bin fájlt', // DeepL
  UPLOAD_MD5_MATCHED: 'MD5-egyezés, firmware telepítése…', // DeepL
  UPLOAD_NOT_OFFICIAL:
    'Ez nem egy hivatalos EMS-ESP-verzió. Csak olyan firmware-t telepítsen, amelyben megbízik.', // DeepL
  UPLOAD_NOT_OFFICIAL_HELP: 'A hivatalos és az egyéni összeállításokról', // DeepL
  UPLOAD_INSTALL_ANYWAY: 'Telepítsd mindenképp', // DeepL
  OFFICIAL_BUILD: 'Hivatalos Kiadás',
  CUSTOM_BUILD: 'Egyedi Kiadás', // DeepL
  USING_CUSTOM_FIRMWARE: 'Egyedi firmware-t használ', // DeepL
  PASSWORD_CONFIRM_TITLE: 'Írja be újra a jelszavát', // DeepL
  PASSWORD_CONFIRM_TEXT:
    'Biztonsági okokból kérjük, adja meg jelszavát a módosítás előtt. 5 percig nem kell újra megadnia.', // DeepL
  PASSWORD_CONFIRM_BUTTON: 'Megerősítés',
  PASSWORD_WRONG: 'Helytelen jelszó', // DeepL
  PASSWORD_NOT_CONFIRMED: 'Mégsem, a jelszót nem adták meg', // DeepL
  RECOVERY_APP: 'Recovery App', // DeepL
  RECOVERY_NOT_INSTALLED: 'Nincs telepítve',
  RECOVERY_INSTALLED: 'A helyreállítási firmware telepítve', // DeepL
  RESTART_INTO_RECOVERY: 'Indítsa újra a Recovery App alkalmazást', // DeepL
  RECOVERY_NOT_FOUND: 'A Recovery App nem található az interneten', // DeepL
  RECOVERY_START_FAILED:
    'A Recovery App nem indítható el, lehet, hogy elavult vagy sérült. Először telepítse a legújabb verziót', // DeepL
  PARTITION_START_FAILED: 'Ez a firmware nem indítható el, valószínűleg megsérült', // DeepL
  INSTALLED_VERSIONS: 'Telepített verziók',
  EMSESP_APP: 'EMS-ESP alkalmazás',
  EMSESP_FIRMWARE: 'EMS-ESP Firmware',
  NO_UPDATES_AVAILABLE: 'nincs elérhető frissítés',
  SWITCH_TO_DEV: 'Válts át a dev {0} verzióra', // DeepL
  SWITCH_TO_STABLE: 'Váltson a stabil kiadásra {0}', // DeepL
  SAVE: 'Mentés',
  NEEDS_RESTART: 'újraindításra van szükség', // DeepL
  CHANGED_SETTINGS: '{num} módosított beállítás',
  SAVED_RESTART:
    'Mentve. Indítsa újra az EMS-ESP-t az új beállítások alkalmazásához.', // DeepL
  RESTART_NOW: 'Indítsa újra most', // DeepL
  COPY_FAILED:
    'A másolás nem sikerült, jelölje ki a szöveget, és másolja át saját maga', // DeepL
  DOCUMENTATION: 'Dokumentáció',
  COMMUNITY_CHAT: 'Közösségi csevegés',
  REPORT_ISSUE: 'Hiba jelentése vagy funkciókérés', // DeepL
  SUPPORT_PROJECT: 'Támogassa a projektet',
  GET_HELP: 'Segítség', // DeepL
  REPORT_PROBLEM: 'Probléma jelentése', // DeepL
  REPORT_STEP_1: 'A rendszerinformációk letöltése', // DeepL
  REPORT_STEP_1_TEXT:
    'verzió, alaplap, EMS busz állapota, csatlakoztatott eszközök és beállítások, jelszavak nélkül', // DeepL
  REPORT_STEP_2: 'A legutóbbi napló mentése', // DeepL
  REPORT_STEP_2_TEXT:
    'ha a probléma egy eszközzel kapcsolatos, először állítsa a naplószintet TRACE-re', // DeepL
  REPORT_STEP_3:
    'Nyisson meg egy hibajelentést, vagy tegyen fel kérdést a Discordon', // DeepL
  REPORT_STEP_3_TEXT:
    'Csatolja mindkét fájlt, vagy illessze be az alábbi rövid összefoglalót a csevegésbe', // DeepL
  NEW_ISSUE: 'Új probléma', // DeepL
  SHORT_SUMMARY: 'Rövid összefoglaló',
  LICENSE_TEXT: 'nyílt forráskódú, az LGPL-3.0 licenc alapján', // DeepL
  ADMIN_ACCESS_TEXT:
    'teljes hozzáférés a beállításokhoz, az Eszközökhöz és az API-hoz', // DeepL
  GUEST_ACCESS_TEXT:
    'megtekintheti az értékeket és végrehajthatja azokat a parancsokat, amelyeket a vendégek is végrehajthatnak', // DeepL
  LANGUAGE_BROWSER_ONLY: 'csak ebben a böngészőben változik', // DeepL
  LANGUAGE_ENTITIES_HINT:
    'Az MQTT-ben és az API-ban használt eszköznevek nyelvét a következő helyen lehet beállítani:', // DeepL
  ADMINISTRATION: 'Adminisztráció',
  API_KEYS_SHORT: 'gombok a Home Assistanthez és szkriptekhez', // DeepL
  ADDRESSES: 'Címek',
  SEARCH_SETTINGS: 'Keresési beállítások', // DeepL
  NO_SETTINGS_MATCH: 'A keresésnek nem talált megfelelő beállítást', // DeepL
  GENERAL: 'Általános',
  BOARD: 'Fórum', // DeepL
  ADVANCED: 'Haladó', // DeepL
  EMS_BUS_DESC: 'Hogyan kommunikál az EMS-ESP a fűtési rendszerével?', // DeepL
  BOARD_DESC:
    'A kimeneti csatlakozók a kártya profiljából származnak. Ha saját magad szeretnéd beállítani őket, kapcsold be a Fejlesztői módot, és válaszd az Egyéni lehetőséget.', // DeepL
  FORMAT_DESC:
    'Hogyan jelennek meg az értékek a webes felhasználói felületen és az MQTT/API adatcsomagokban.', // DeepL
  BOARD_PINS: 'A profilból származó címkék', // DeepL
  ENABLE_EMAIL: 'E-mailes értesítések engedélyezése', // DeepL
  SEND_TEST_EMAIL: 'Teszt-e-mail küldése', // DeepL
  EMAIL_FROM: 'Forrás:', // DeepL
  EMAIL_TO: 'Hogy', // DeepL
  EMAIL_SUBJECT: 'Tárgy',
  WIFI_SCAN: 'Wi-Fi-letapogatás', // DeepL
  SCAN: 'Beolvasás', // DeepL
  NETWORKS_NEARBY: 'Közeli hálózatok',
  SIGNAL: 'Jel', // DeepL
  CHANNEL: 'Csatorna',
  WIFI_OPEN: 'nyitott', // DeepL
  WIFI_SAVED: 'mentve', // DeepL
  NETWORK_ETHERNET_INFO:
    'Jelenleg Ethernet-kapcsolaton keresztül csatlakozik ({ip}). A Wi-Fi-t csak kábel nélkül használjuk.', // DeepL
  HOSTNAME_ACCESS: 'Gépnév és hozzáférés', // DeepL
  IP_ADDRESS: 'IP-cím',
  NETWORK_ETH_10MBIT: '10 Mbit-es kényszerített félduplex', // DeepL
  NETWORK_ETH_10MBIT_HELP: 'csak problémás kapcsolók vagy hosszú kábelek esetén', // DeepL
  NETWORK_DISABLE_SLEEP_HELP: 'megbízhatóbb, valamivel több energiát fogyaszt', // DeepL
  NETWORK_MDNS_HELP: '{host}.local néven érhető el mDNS-en keresztül', // DeepL
  NETWORK_FIXED_IP_HELP: 'ellenkező esetben a DHCP kerül használatra', // DeepL
  NETWORK_CORS_HELP:
    'csak akkor szükséges, ha egy másik weboldal hívja meg az API-t', // DeepL
  NTP_TIME_ON_DEVICE: 'idő az EMS-ESP-n',
  NTP_TIME_SERVER: 'Időszerver',
  NTP_THERMOSTAT_CLOCK: 'Termosztát Óra', // DeepL
  NTP_THERMOSTAT_SYNC: 'Állítsa be a termosztát óráját', // DeepL
  NTP_THERMOSTAT_SYNC_HELP: 'beállítja a dátumot és az időt az EMS termosztáton',
  NTP_THERMOSTAT_SYNC_1: 'Be, EMS-ESP időzóna', // DeepL
  NTP_THERMOSTAT_SYNC_2: 'Be, saját időzóna',
  NTP_THERMOSTAT_TZ: 'A termosztát időzónája', // DeepL
  MQTT_PREVIEW: 'Mi kerül közzétételre',
  MQTT_PREVIEW_CMD: 'parancsként elfogadott', // DeepL
  MQTT_PREVIEW_RESPONSE: 'parancsok kimenete',
  MQTT_BEHAVIOUR: 'Viselkedés',
  MQTT_TOPICS: 'Témák és hasznos adatok', // DeepL
  MQTT_DISCOVERY: 'Felfedezés', // DeepL
  MQTT_INTERVALS_HELP:
    'A közzétételek közötti idő másodpercben, 0 = minden változáskor közzététel.', // DeepL
  MQTT_SINGLE_NO_DISCOVERY: 'nem érhető el a felfedezés funkcióval', // DeepL
  MQTT_DISCOVERY_NO_SINGLE: 'nem érhető el egyértékű témáknál a', // DeepL
  MQTT_DISCOVERY_HELP:
    'automatikusan létrehozza az entitásokat a Home Assistantben vagy a Domoticzban', // DeepL
  MQTT_ENTITY_FORMAT_WARN:
    'ennek megváltoztatása a Home Assistant minden entitásának átnevezését eredményezi', // DeepL
  USERS: 'Felhasználók',
  USERS_TEXT:
    'A rendszergazdák mindent módosíthatnak. A vendégek csak böngészhetnek, és a vendégek számára kijelölt parancsokat hajthatnak végre.', // DeepL
  ADD_USER: 'Felhasználó hozzáadása',
  EDIT_USER: 'Felhasználó szerkesztése',
  ROLE: 'Szerep', // DeepL
  ROLE_ADMIN: 'admin', // DeepL
  ROLE_GUEST: 'vendég',
  ADMIN: 'Admin', // DeepL
  YOU: 'te', // DeepL
  NEW_PASSWORD: 'Új jelszó',
  UNSAVED_CHANGES: '{num} nem mentett módosítás',
  CREATE_KEY: 'Kulcs Létrehozása', // DeepL
  NEW_API_KEY: 'Új API-kulcs',
  NO_API_KEYS: 'Még nincsenek API-kulcsok', // DeepL
  API_KEYS_LIMIT: 'Legfeljebb {num} gombot használhat.', // DeepL
  REVOKE: 'Visszavonás',
  REVOKE_KEY: 'API-kulcs Visszavonása',
  REVOKE_KEY_TEXT: 'Bármi, ami a „{name}” kifejezést tartalmazza, azonnal leáll.', // DeepL
  MODULES_TEXT:
    'A firmware-be beépített opcionális funkciók. Itt kapcsolhatja be vagy ki őket.', // DeepL
  BY_AUTHOR: 'szerző: {name}',
  LICENSE_KEY: 'Licenckulcs',
  MODULE_ACTIVATED: 'aktiválva',
  MODULE_PENDING: 'aktiválásra vár',
  ENABLED: 'Engedélyezve',
  UNDO: 'Visszavonás',
  FW_UPDATES: 'Frissítések',
  FW_VERSION_AVAILABLE: 'A {version}-es verzió elérhető', // DeepL
  FW_RELEASE_NOTES: 'Kiadási megjegyzések',
  FW_UPDATES_OFFLINE:
    'Nem sikerült online ellenőrizni az új verziókat. Ehhez az EMS-ESP-nek internetkapcsolatra van szüksége.', // DeepL
  FW_RESTART_RESET: 'Újraindítás és Visszaállítás',
  FW_RECOVERY_TEXT:
    'Újraindítás a Recovery App alkalmazásba? Csatlakozik a hálózatához, és elindítja a saját hozzáférési pontját is, ahová feltöltheti a firmware-t.', // DeepL
  FW_SIZE: 'Méret',
  FW_INSTALL_DATE: 'Telepítve a', // DeepL
  FW_UPLOAD_FAILED:
    'A feltöltés sikertelen: helytelen fájltípus vagy egy másik kártyához tartozó firmware', // DeepL
  FILE_TYPE_INVALID: 'Ez a fájltípus nem támogatott, válasszon egy {types} fájlt', // DeepL
  WHO_CAN_RUN: 'Ki futtathatja',
  CMD_NONE: 'Nem található parancs', // DeepL
  CMD_NONE_MATCH: 'A kereséshez nem találtak megfelelő parancsokat', // DeepL
  SCHEDULE_NONE: 'Nincs ütemezés', // DeepL
  SCHEDULE_NONE_MATCH: 'A keresésnek nem felel meg egyetlen ütemezés sem', // DeepL
  CE_NONE: 'Nem található elem', // DeepL
  CE_ALL: 'Minden', // DeepL
  CE_STORAGE: 'Tárolás',
  CE_SOURCE: 'Forrás',
  CE_EMS_SOURCE: 'eszköz {device} · telegram {type} · eltolás {offset}', // DeepL
  CE_RAM_TEXT: 'az újraindításig megmarad', // DeepL
  CE_NVS_TEXT: 'az újraindítások után is megmaradnak', // DeepL
  CE_EXCLUDED: 'nem az API/MQTT-ben', // DeepL
  SEARCH_SENSORS: 'Név, azonosító vagy GPIO keresése', // DeepL
  NO_SENSORS: 'Nem található senkivel sem', // DeepL
  NO_SENSORS_MATCH: 'A keresésnek nem felel meg egyetlen szensor sem', // DeepL
  SENSORS_HELP_1:
    'Kezelje az ehhez az eszközhöz csatlakoztatott hőmérséklet- és analóg érzékelőket', // DeepL
  TEMP_SENSORS_HELP:
    'Automatikusan felismerve. Kattintson egy szenzorra annak átnevezéséhez vagy az eltolás beállításához', // DeepL
  FREE_GPIOS: 'Szabad GPIO-k',
  SYSTEM_SENSOR: 'Rendszer-szenzor', // DeepL
  MASK_FAVORITE: 'Kedvencek', // DeepL
  MASK_READONLY: 'Írási korlátozás', // DeepL
  MASK_NO_API: 'Nincs MQTT/API',
  MASK_HIDDEN: 'Rejtett',
  MASK_REMOVED: 'Eltávolítva',
  FILTER_ALL: 'Minden', // DeepL
  NUM_SELECTED: 'Kiválasztva: {num}', // DeepL
  ALL_SHOWN: 'Összes megjelenítése: {num}', // DeepL
  BULK_HINT:
    'A gombok a bejelölt sorokat módosítják, illetve ha egyik sem bejelölve, akkor az összes megjelenített sort.', // DeepL
  CLEAR_SELECTION: 'Egyértelmű kiválasztás', // DeepL
  NO_ENTITIES_MATCH: 'Nincs találat', // DeepL
  LIMIT_HELP: 'hagyja üresen a beépített korlát miatt', // DeepL
  MIN_ABOVE_MAX: 'A minimum nem haladhatja meg a maximumot', // DeepL
  RENAME_DEVICE: 'Eszköz Átnevezése',
  WEEKLY: 'Heti',
  EVERY_DAY: 'Minden nap',
  EVERY_MONTH: 'Minden hónap',
  SCHEDULE_MONTHS: 'Hónapok',
  SCHEDULE_MDAY: 'A hónap napja',
  SCHEDULER_NO_COMMANDS: 'Először adjon hozzá egy parancsot a Parancsok oldalon',
  DU_SETTINGS: 'EMS-ESP beállítások',
  DU_SETTINGS_TEXT:
    'Az EMS-ESP beállításainak biztonsági mentése: hálózat, MQTT, egyedi beállítások, Ütemező, egyéni entitások és Modulok. A beállítások vagy a biztonsági mentés fájljának feltöltése újraindítja az EMS-ESP-t.', // DeepL
  HB_TITLE: 'Fűtési beállítások',
  HB_TEXT:
    'Elmentek a kazán, a termosztát és más EMS-eszközök aktuális értékeit, így azokat később visszaállíthatja, például egy eszköz cseréje után. Az írásvédett entitások és parancsok soha nem változnak meg egy visszaállítás során.', // DeepL
  HB_BACKUP: 'Fűtési Beállítások Mentése', // DeepL
  HB_RESTORE: 'Fűtési beállítások visszaállítása',
  DATA_EXPORT: 'Adatexport', // DeepL
  DATA_EXPORT_TEXT:
    'Támogatás és elemzés céljából. Ezeket a fájlokat nem lehet visszatölteni.', // DeepL
  NUM_VALUES: '{num} érték',
  HB_NOTHING: 'nincs mit alátámasztani', // DeepL
  FILE_NAME: 'Fájlnév',
  HB_NOTE: 'Megjegyzés (opcionális, a visszaállításkor újra megjelenik)', // DeepL
  HB_INCOMPLETE:
    'Azok az értékek, amelyeket még nem olvastak ki a buszról, kimaradnak. Újraindítás után várjon néhány percet a teljes biztonsági mentés elkészültéig.', // DeepL
  HB_RESTORE_TEXT:
    'Válasszon egy fűtési beállítások mentést. A változtatások ellenőrzése és megerősítése előtt semmi sem kerül rögzítésre.', // DeepL
  HB_DROP:
    'Kattintson a kiválasztáshoz, vagy helyezzen el itt egy fűtési biztonsági másolatot (.json)', // DeepL
  HB_INVALID: 'Ez nem a fűtési beállítások biztonsági mentése', // DeepL
  HB_OTHER_FILE: 'Válasszon egy másik fájlt', // DeepL
  HB_SAME_DEVICE: 'ugyanaz az eszköz',
  HB_NOT_CONNECTED: 'nincs csatlakoztatva',
  HB_OTHER_DEVICE:
    'másik eszköz (termékazonosító {backup} a tartalékban, {now} csatlakoztatva), kihagyva', // DeepL
  HB_UNIT_MISMATCH:
    'Ez a biztonsági másolat a hőmérsékleteket {unit} mértékegységben tartalmazza. A visszaállítás előtt módosítsa a hőmérséklet mértékegységét az Alkalmazás beállításaiban.', // DeepL
  HB_CHANGED: 'Módosítva', // DeepL
  ALL: 'Minden', // DeepL
  HB_NOW: 'Most',
  HB_BACKUP_VALUE: 'Biztonsági másolat', // DeepL
  HB_NOT_AVAILABLE: 'nem elérhető',
  HB_SENDING: 'küldés',
  HB_WRITTEN: 'írva', // DeepL
  HB_RESTORE_NUM: '{num} érték visszaállítása',
  RESTORE: 'Visszaállítás',
  HB_CONFIRM: 'Kiírja a(z) {file} fájlból a(z) {num} értéket az EMS-eszközökre?',
  HB_CONFIRM_TEXT:
    'Az értékeket egyenként küldjük el. Ha egy eszköz egy értéket elutasít, a többit akkor is elküldjük.', // DeepL
  HB_DONE: '{num} érték kiírva',
  HB_DONE_FAILED:
    '{num} hiba történt. Az eszközök gyakran elutasítják a telepítői szintű értékeket; a rendszernapló tartalmazza a részleteket.', // DeepL
  HB_NO_CHANGES: 'Semmi sem különbözik a biztonsági másolattól', // DeepL
  HB_DIFFERENT_DEVICE: 'különböző eszközök', // DeepL
  SELECT_ALL: 'Összes kijelölése',
  DASHBOARD_EMPTY: 'Még nincs mit megjeleníteni', // DeepL
  NO_DEVICES: 'Még nem találtak EMS-eszközöket', // DeepL
  ADD_COMMAND: 'Parancsok hozzáadása', // DeepL
  EDIT_COMMAND: 'Szerkesztés parancs', // DeepL
  RUN_COMMAND: 'Parancs futtatása',
  ADD_SCHEDULE: 'Ütemezés hozzáadása',
  EDIT_SCHEDULE: 'Ütemezés szerkesztése',
  ADD_ENTITY: 'Entitások hozzáadása', // DeepL
  EDIT_ENTITY: 'Entitás Szerkesztése', // DeepL
  ADD_ANALOG_SENSOR: 'Analóg szenzor hozzáadása',
  EDIT_ANALOG_SENSOR: 'Analóg szenzor szerkesztése',
  REMOVE_ANALOG_SENSOR: 'Analóg Szenzor Eltávolítása', // DeepL
  REMOVE_SENSOR_TEXT: 'A „{name}” szenzort azonnal eltávolítjuk.', // DeepL
  EDIT_TEMP_SENSOR: 'Hőmérséklet-érzékelő Szerkesztése', // DeepL
  INSTALL_FIRMWARE: 'Firmware Telepítése ({channel})',
  PARTITION: 'Partíció',
  PULSE: 'Pulse', // DeepL
  SYS_HOME: 'Főoldal', // draft, please review
  SYS_HOME_HELP:
    'Gyors áttekintés - a kártyacímek húzásával rendezheti át. Minden más a menüben van.', // draft, please review
  SYS_DASHBOARD_DRAG: 'Húzza az átrendezéshez', // draft, please review
  SYS_TILE_COLLAPSE: 'Összecsukás', // draft, please review
  SYS_TILE_EXPAND: 'Kibontás', // draft, please review
  SYS_CONFIRM_TITLE: 'Fűtési beállítás módosítása?', // draft, please review
  SYS_CONFIRM_TITLE_RESET: 'Elküldi a visszaállítást?', // draft, please review
  SYS_CONFIRM_TEXT: 'Ez azonnal elküldésre kerül a fűtési rendszerhez.', // draft, please review
  SYS_CONFIRM_IRREVERSIBLE: 'Ez nem vonható vissza.', // draft, please review
  SYS_CONFIRM_SETTING: 'Beállítás', // draft, please review
  SYS_CONFIRM_CHANGE: 'Változás', // draft, please review
  SYS_CONFIRM_NO_ASK: 'Ne kérdezzen újra ebben a böngészőben', // draft, please review
  SYS_CONFIRM_SEND: 'Küldés', // draft, please review
  SYS_CONFIRM_HELP:
    'A Kezdőlap gombjai rákérdeznek, mielőtt módosítják a fűtést. Ha ezt kikapcsolta, itt visszakapcsolhatja.', // draft, please review
  SYS_CONFIRM_RESET: 'Újra kérdezzen módosítás előtt', // draft, please review
  SYS_DASHBOARD_EDIT_LAYOUT: 'Elrendezés szerkesztése', // draft, please review
  SYS_DASHBOARD_DONE_LAYOUT: 'Kész', // draft, please review
  SYS_DASHBOARD_ORDER_HELP:
    'A Dashboard kezdőoldalon koppintson az Elrendezés szerkesztése gombra, és a nyilakkal rendezze át (asztalin a címet is húzhatja). A kedvencek a saját kártyájukban is megjelennek. Csak ebben a böngészőben tárolva.', // draft, please review
  SYS_DASHBOARD_ORDER_RESET: 'Kártyasorrend visszaállítása', // draft, please review
  SYS_DASHBOARD_HIDE_CARD: 'Kártya elrejtése', // draft, please review
  SYS_DASHBOARD_SHOW_CARD: 'Kártya megjelenítése', // draft, please review
  SYS_SENSORS_HELP:
    'Az átjáróra csatlakoztatott érzékelők. Módosításukhoz nyisd meg az Érzékelők oldalt a főmenüben.', // draft, please review
  SYS_MENU: 'Rendszer menü', // draft, please review
  SYS_MENU_HELP: 'A(z) {name} összes értéke a rendszeredben.', // draft, please review
  SYS_SEARCH_HELP: 'Az összes eszköz egyező értékei.', // draft, please review
  SYS_FAV_HELP:
    'A legfontosabb eszközentitásaid. Az érték melletti csillaggal módosíthatod a listát.', // draft, please review
  SYS_FAV_NONE: 'Még nincs kedvenc. Jelölj meg értékeket a csillaggal.', // draft, please review
  SYS_FAV_REMOVED: 'Eltávolítva a kedvencek közül', // draft, please review
  SYS_GROUP_HEATING: 'Fűtés', // draft, please review
  SYS_GROUP_PLANT: 'Berendezések', // draft, please review
  SYS_GROUP_OVERVIEW: 'Áttekintés', // draft, please review
  SYS_LEVEL_MOVE_ALL: 'Csak az összes értéknél jelenjen meg', // draft, please review
  SYS_LEVEL_MOVE_NORMAL: 'Megjelenítés a lényeges nézetben',
  SYS_LEVEL_NOW_ALL: 'Mostantól csak az összes értéknél jelenik meg', // draft, please review
  SYS_LEVEL_NOW_NORMAL: 'Mostantól a lényeges nézetben is megjelenik',
  SYS_HC: 'Fűtési kör {0}', // draft, please review
  SYS_DHW: 'Melegvíz', // draft, please review
  SYS_AHS: 'Kiegészítő fűtés', // draft, please review
  SYS_HS: 'Hőforrás', // draft, please review
  SYS_SRC: 'Forrás', // draft, please review
  SYS_OTHER_DEVICES: 'További eszközök', // draft, please review
  SYS_SERVICE: 'Karbantartás és hibák', // draft, please review
  SYS_ENERGY: 'Energia és üzemidők', // draft, please review
  SYS_ENERGY_USE: 'Energiafelhasználás', // draft, please review
  SYS_ENERGY_TAB_TOTAL: 'Összesen', // draft, please review
  SYS_ENERGY_TAB_HEATING: 'Fűtés', // draft, please review
  SYS_ENERGY_TAB_GAS: 'Gáz', // draft, please review
  SYS_ENERGY_TAB_COOLING: 'Hűtés', // draft, please review
  SYS_ENERGY_DOWNLOAD: 'Előzmények letöltése (CSV)', // draft, please review
  SYS_ENERGY_DOWNLOAD_EMPTY: 'Még nincs mit letölteni. Az első nap éjfélkor kerül mentésre.', // draft, please review
  SYS_ENERGY_HIDE_DAY: 'Nap elrejtése', // draft, please review
  SYS_ENERGY_HIDE_DAY_TEXT:
    'Elrejti a(z) {0} napot az előzményekből? Visszaállított vagy módosított számláló okozta kiugrás esetén. Koppintson újra a napra a megjelenítéshez.', // draft, please review
  SYS_ENERGY_SHOW_DAY: 'Nap megjelenítése', // draft, please review
  SYS_ENERGY_SHOW_DAY_TEXT: 'Újra megjeleníti a(z) {0} napot az előzményekben?', // draft, please review
  SYS_ENERGY_DAY_HIDDEN: 'Elrejtve', // draft, please review
  SYS_ENERGY_DELETE: 'Energiaelőzmények törlése', // draft, please review
  SYS_ENERGY_DELETE_TEXT:
    'Ez {0} nap és {1} hónap energiaelőzményt töröl az átjáróról, és nem vonható vissza. Ha meg szeretné őrizni az értékeket a saját nyilvántartásához, előbb töltse le őket CSV-fájlként. Ez nem tölthető vissza.', // draft, please review
  SYS_ENERGY_DELETED: 'Energiaelőzmények törölve', // draft, please review
  SYS_ENERGY_COMPRESSOR: 'Kompresszor', // draft, please review
  SYS_ENERGY_BOOSTER: 'Kiegészítő fűtés', // draft, please review
  SYS_ENERGY_ENV: 'Környezet', // draft, please review
  SYS_ENERGY_SOLAR: 'Szolár', // draft, please review
  SYS_ENERGY_COP: 'COP', // draft, please review
  SYS_ENERGY_EER: 'EER', // draft, please review
  SYS_ENERGY_SUPPLIED: 'Leadott energia', // draft, please review
  SYS_ENERGY_SUPPLIED_HEAT: 'Leadott hő', // draft, please review
  SYS_ENERGY_SUPPLIED_COOL: 'Leadott hűtés', // draft, please review
  SYS_ENERGY_DEFROST: 'Leolvasztási energia', // draft, please review
  SYS_ENERGY_DEFROST_NOTE: 'A leadott hő nettó érték: a leolvasztáshoz a fűtőkörből elvont hő már le van vonva.', // draft, please review
  SYS_ENERGY_CUMULATIVE:
    'Az értékek az üzembe helyezés vagy a szabályozó resetje óta kumulatívak.', // draft, please review
  SYS_ENERGY_HISTORY: 'Előzmények', // draft, please review
  SYS_ENERGY_HISTORY_DAY: 'Nap', // draft, please review
  SYS_ENERGY_HISTORY_MONTH: 'Hónap', // draft, please review
  SYS_ENERGY_HISTORY_YEAR: 'Év', // draft, please review
  SYS_ENERGY_HISTORY_TODAY: 'Ma', // draft, please review
  SYS_ENERGY_HISTORY_EMPTY:
    'Az előzmények az óra beállítása és az első energiaszámlálók beolvasása után indulnak.', // draft, please review
  SYS_ENERGY_COP_WEEK: '7 napos COP {0}', // draft, please review
  SYS_ENERGY_COP_RANGE: 'Időszak COP {0}', // draft, please review
  SYS_ENERGY_EER_WEEK: '7 napos EER {0}', // draft, please review
  SYS_ENERGY_EER_RANGE: 'Időszak EER {0}', // draft, please review
  SYS_HP_OVERVIEW: 'Hőszivattyú', // draft, please review
  SYS_HP_MODE_HEAT: 'Igény szerint fűt', // draft, please review
  SYS_HP_MODE_IDLE: 'Készenlét', // draft, please review
  SYS_HP_ACTIVE: 'Aktív', // draft, please review
  SYS_HP_OFF: 'Ki', // draft, please review
  SYS_HP_DEFROST: 'Leolvasztás', // draft, please review
  SYS_HP_UTILITY_BLOCK: 'EVU tiltás', // draft, please review
  SYS_HP_BLOCKED: 'Blokkolva', // draft, please review
  SYS_SCHED_MODE_ECO: 'Eco', // draft, please review
  SYS_SCHED_MODE_ECOPLUS: 'Eco+', // draft, please review
  SYS_SCHED_MODE_COMFORT: 'Komfort', // draft, please review
  SYS_SCHEDULE: 'Időprogram', // draft, please review
  SYS_SCHEDULE_UNUSED: 'kézi üzemmódban nincs használatban', // draft, please review
  SYS_SCHEDULE_LOAD: 'Érintsd meg a betöltéshez', // draft, please review
  SYS_SCHEDULE_HINT:
    'Érintsd meg a napot a kapcsolási idők megtekintéséhez vagy szerkesztéséhez.', // draft, please review
  SYS_SCHEDULE_INVALID: 'Ellenőrizze az időket: egyedi 15 perces lépések.', // draft, please review
  SYS_DAY_MO: 'H', // draft, please review
  SYS_DAY_TU: 'K', // draft, please review
  SYS_DAY_WE: 'Sze', // draft, please review
  SYS_DAY_TH: 'Cs', // draft, please review
  SYS_DAY_FR: 'P', // draft, please review
  SYS_DAY_SA: 'Szo', // draft, please review
  SYS_DAY_SU: 'V', // draft, please review
  SYS_OVERRIDE_UNTIL: '{temp}°-ra állítva {time}-ig', // draft, please review
  SYS_OVERRIDE_NEXT: '{temp}°-ra állítva a következő kapcsolási pontig', // draft, please review
  SYS_OVERRIDE_STOP: 'Stop', // draft, please review
  SYS_SEC_MODE: 'Üzemmód', // draft, please review
  SYS_SEC_TEMPS: 'Hőmérsékletek', // draft, please review
  SYS_SEC_STATUS: 'Állapot', // draft, please review
  SYS_SEC_ADVANCED: 'Fűtési görbe és telepítés', // draft, please review
  SYS_SEC_MEASURE: 'Mért értékek', // draft, please review
  SYS_SEC_OTHER: 'További értékek', // draft, please review
  SYS_LEVEL_NORMAL: 'Lényeges',
  SYS_NO_RESULTS: 'Nincs találat. Próbáld az összes értéket vagy másik kifejezést.', // draft, please review
  SYS_SEARCH_PLACES: 'Oldalak és modulok', // draft, please review
  SYS_NOTHING_HERE: 'Lényeges szinten itt nincs megjeleníthető elem.',
  SYS_HIDDEN: '{num} elrejtve',
  SYS_SEARCH_RESULTS: 'Keresési találatok', // draft, please review
  SYS_CHANGED_WAS: 'módosítva (előtte: {0})', // draft, please review
  SYS_NO_DEVICES: 'Még nem található eszköz.', // draft, please review
  SYS_ROOM_TEMP: 'Szobahőmérséklet', // draft, please review
  SYS_WISH: 'Kívánt', // draft, please review
  SYS_CURRENT: 'Aktuális hőmérséklet', // draft, please review
  SYS_OUTDOOR: 'Külső hőmérséklet', // draft, please review
  SYS_OUTDOOR_TODAY: 'Ma {min}° – {max}°', // draft, please review
  SYS_HUMIDITY: 'Páratartalom', // draft, please review
  SYS_NO_ACTIVE_FAULTS: 'Nincs aktív hiba', // draft, please review
  SYS_FAULT_RESET: 'Hiba törlése', // draft, please review
  SYS_FAULT_RESET_SENT:
    'Törlés elküldve. Ha az ok továbbra is fennáll, a hiba visszatér.', // draft, please review
  SYS_ACTIVE_FAULT: 'Aktív hiba: {code}', // draft, please review
  SYS_AWAY: 'Távollét és ünnepnapok', // draft, please review
  SYS_AWAY_SET: 'Távol vagyok', // draft, please review
  SYS_AWAY_BACK: 'Visszatértem', // draft, please review
  SYS_AWAY_ACTIVE: 'Távollét mód be van kapcsolva', // draft, please review
  SYS_AWAY_PLANNED: 'Szabadság dátumok beállítva', // draft, please review
  SYS_AWAY_NONE: 'Nincs távollét vagy ünnepnap', // draft, please review
  SYS_AWAY_EMPTY: 'Nincs beállítva', // draft, please review
  SYS_AWAY_FROM: 'Tól', // draft, please review
  SYS_AWAY_TO: 'Ig', // draft, please review
  SYS_AWAY_CLEAR: 'Törlés', // draft, please review
  SYS_AWAY_HINT:
    'Válasszon kezdő- és végdátumot. A termosztát ünnepi időszakként tárolja.', // draft, please review
  SYS_AWAY_DATE_ORDER: 'A befejezés dátuma a kezdéssel egyező vagy későbbi legyen.', // draft, please review
  SYS_VACATION: 'Szabadság', // draft, please review
  SYS_VACATION_N: 'Szabadság {0}', // draft, please review
  SYS_HOLIDAY: 'Ünnepnap', // draft, please review
  SYS_FLOW: 'Előremenő', // draft, please review
  SYS_RETURN: 'Visszatérő', // draft, please review
  SYS_PRESSURE: 'Rendszernyomás', // draft, please review
  SYS_POWER: 'Teljesítmény', // draft, please review
  SYS_BURNER_ON: 'Az égő működik', // draft, please review
  SYS_BURNER_OFF: 'Az égő ki van kapcsolva', // draft, please review
  SYS_DHW_HEATING: 'Fűtés alatt', // draft, please review
  SYS_READY: 'Kész', // draft, please review
  SYS_ONE_TIME: 'Egyszeri töltés', // draft, please review
  SYS_DHW_CHARGING: 'Töltés…', // draft, please review
  SYS_NOTES: 'Megjegyzések', // draft, please review
  SYS_NOTES_SUB: 'Hibák és karbantartás', // draft, please review
  SYS_LAST_FAULT: 'Utolsó hiba', // draft, please review
  SYS_MAINT_MSG: 'Karbantartási üzenet', // draft, please review
  SYS_NEXT_MAINT: 'Következő karbantartás', // draft, please review
  SYS_FAULT_LAST: 'Utolsó hiba / üzenet', // draft, please review
  SYS_FAULT_CTRL: 'A szabályozó utolsó hibája', // draft, please review
  SYS_FAULT_SERVICE: 'Szervizkód', // draft, please review
  SYS_FAULT_CAUSE: 'Lehetséges ok', // draft, please review
  SYS_FAULT_FIX: 'Teendő', // draft, please review
  SYS_FAULT_CLASS: 'Hibaosztály', // draft, please review
  SYS_FAULT_ADD: 'Kiegészítő kód {0}', // draft, please review
  SYS_FAULT_UNKNOWN: 'Nincs az adatbázisban', // draft, please review
  SYS_FAULT_SCOPE: 'Csak ehhez: {0}', // draft, please review
  SYS_FAULT_MACHINE: 'Gépi fordítás, nem ellenőrzött.', // draft, please review
  SYS_FAULT_FALLBACK: 'Még nincs lefordítva: ez az eredeti nyelvű szöveg.', // draft, please review
  SYS_FAULT_RAW_ONLY: 'Ehhez a készülékhez nincs elérhető magyarázat.', // draft, please review
  SYS_FAULT_SEARCH: 'Hibakód keresése', // draft, please review
  SYS_FAULT_SEARCH_HINT:
    'Add meg a kijelzőn látható kódot és kiegészítő kódot, pl. H08, 6A 227 vagy 1018.', // draft, please review
  SYS_FAULT_SOURCE: '{0} · {1} · verzió {2} · {3} bejegyzés', // draft, please review
  SYS_FAULT_PACK_MISSING:
    'Nincs telepítve magyarázat a(z) {0} hibakódokhoz. Telepítse a csomagot a Letöltés/Feltöltés oldalon; az átjárón tárolódik, és minden böngészőben elérhető.', // draft, please review
  SYS_FAULT_PACK_SHORT: 'A magyarázat nincs telepítve', // draft, please review
  SYS_FAULT_PACK_REMOVE: 'Eltávolítás', // draft, please review
  SYS_FAULT_PACK_ERROR: 'A letöltés sikertelen: {0}', // draft, please review
  SYS_FAULT_PACK_DISCLAIMER:
    'A magyarázatok a csomagból származnak, és a helyességükre és teljességükre nincs garancia. A felhasználás saját felelősségre történik; kövesse a termék dokumentációját.', // draft, please review
  SYS_FAULT_PACK_HELP:
    'Töltse le a gyártójához és nyelvéhez tartozó csomagot, majd telepítse a Letöltés/Feltöltés oldalon.', // draft, please review
  SYS_FAULT_PACK_DOWNLOAD: 'Csomagok listája', // draft, please review
  SYS_FAULT_PACK_FILE: 'Ugrás a Letöltés/Feltöltés oldalra', // draft, please review
  SYS_FAULT_PACK_INSTALLED: 'A hibakód-csomag telepítve.', // draft, please review
  SYS_FAULT_PACK_UPLOAD_HINT:
    'Magyarázatok egy gyártó hibakódjaihoz: mit jelent a kód, mi lehet az oka és mit kell tenni. A csomag (.json) újraindítás nélkül tárolódik az átjárón.', // draft, please review
  SYS_FAULT_PACK_UPLOAD_TEXT:
    'Kattintson a kiválasztáshoz, vagy húzzon ide egy hibakód-csomagot (.json)', // draft, please review
  SYS_FAULT_PACK_NO_DEVICE:
    'Ebben a rendszerben nincs {0} eszköz, ezért a csomag nem települt. A csomagot csak a saját márkájú eszközökhöz használják.', // draft, please review
  SYS_FAULT_PACK_NO_BRAND:
    'A csomag nem települt: a márka nélküli eszközök (például {0}) nem tudják használni. Állítsa be a márkát az Egyedi beállításoknál (válassza ki az eszközt, majd Átnevezés), és telepítse újra a csomagot.', // draft, please review
  SYS_FAULT_NO_BRAND:
    'Ez az eszköz nem jelez márkát, ezért a hibakódjai nem magyarázhatók. Állítsa be a márkát az Egyedi beállításoknál: válassza ki az eszközt, majd Átnevezés.', // draft, please review
  SYS_FAULT_SET_BRAND: 'Egyedi beállítások megnyitása', // draft, please review
  CZ_NO_BRAND: 'nincs márka', // draft, please review
  SYS_FAULT_PACK_TITLE: 'Hibakód-csomagok', // draft, please review
  SYS_FAULT_PACK_UNSUPPORTED:
    'Ez az átjáró nem tud hibakód-csomagokat tárolni. Újabb firmware és legalább 16 MB flash szükséges.', // draft, please review
  SYS_FAULT_NONE: 'Nincs tárolt hiba.', // draft, please review
  SYS_FAULT_UNTIL_NOW: 'mostanáig', // draft, please review
  SYS_SEV_INFO: 'Üzemi üzenet', // draft, please review
  SYS_SEV_SERVICE: 'Szerviz / karbantartás', // draft, please review
  SYS_SEV_WARN: 'Hiba (korlátozott működés)', // draft, please review
  SYS_SEV_ERROR: 'Súlyos hiba', // draft, please review
  SYS_SEV_UNKNOWN: 'Ismeretlen', // draft, please review
  SYS_MAINTENANCE: 'Karbantartás', // draft, please review
  REQUIRES_HARDWARE: 'A {0} mező kitöltése kötelező',
  UPLOAD_FIRMWARE: 'Feltöltés',
  GPIO_RX: 'Rx',
  GPIO_TX: 'Tx',
  GPIO_LED: 'LED',
  NTP_STATUS: 'NTP {0}',
  FLASH_MEMORY: 'Flash',
  NUM_DEVICES: '{num} Eszközök',
  MAC_ADDRESS: 'MAC cím',
  MQTT_STATUS: 'MQTT {0}',
  ACTIVE_STATUS: 'Aktív',
  INACTIVE_STATUS: 'Inaktív',
  CONNECTED_STATUS: 'Csatlakoztatva',
  DISCONNECTED_STATUS: 'Nincs kapcsolat',
  MQTT_HEARTBEAT: 'Heartbeat'
};

export default hu;
