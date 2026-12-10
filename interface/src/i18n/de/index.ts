import type { Translation } from '../i18n-types';

const de: Translation = {
  LANGUAGE: 'Sprache',
  RETRY: 'Erneut versuchen', // DeepL
  IS_REQUIRED: '{0} ist erforderlich',
  SIGN_IN: 'Anmelden', // DeepL
  SIGN_IN_SUBTITLE: 'Gateway für EMS-Heizungsanlagen',
  SIGN_OUT: 'Abmelden', // DeepL
  USERNAME: 'Benutzername', // DeepL
  PASSWORD: 'Passwort',
  APPLICATION_SETTINGS: 'Anwendungseinstellungen',
  AP_SETTINGS: 'Access-Point-Einstellungen',
  NETWORK_SETTINGS: 'Netzwerkeinstellungen',
  NTP_SETTINGS: 'NTP-Einstellungen',
  MQTT_SETTINGS: 'MQTT-Einstellungen',
  EMS_BUS_SETTINGS: 'EMS-Bus-Einstellungen',
  HELP: 'Hilfe',
  LOGGED_IN: 'Angemeldet als {name}', // DeepL
  IDLE_LOGOUT: 'Wegen Inaktivität abgemeldet', // DeepL
  IDLE_TIMEOUT: 'Bei Inaktivität abmelden', // DeepL
  PLEASE_SIGNIN: 'Bitte melden Sie sich an, um fortzufahren', // DeepL
  UPLOAD_SUCCESSFUL: 'Upload erfolgreich', // DeepL
  DOWNLOAD_SUCCESSFUL: 'Erfolgreicher Download', // DeepL
  INVALID_LOGIN: 'Falscher Benutzername oder falsches Passwort', // DeepL
  NETWORK: 'Netzwerk',
  SECURITY: 'Sicherheit',
  ONOFF_CAP: 'EIN/AUS', // DeepL
  ONOFF: 'Ein/Aus', // DeepL
  TYPE: 'Typ',
  ENTITIES: 'Entitäten',
  EXPORT: 'Exportieren',
  FAVORITES: 'Favoriten',
  CLIENT_ID: 'Client-ID',
  DEVICE_ID: 'Geräte-ID',
  PRODUCT_ID: 'Produkt-ID',
  ENTITY_ID: 'Entitäts-ID',
  SENSOR_ID: 'Sensor-ID',
  TYPE_ID: 'Typ-ID',
  DEVICE: 'Geräte',
  BRAND: 'Marke',
  VERSION: 'Version',
  ENTITY_NAME: 'Entitätsname',
  VALUE: 'Wert',
  DEVICES: 'Geräte',
  SENSORS: 'Sensoren',
  AUTOMATION: 'Automatisierung',
  CONNECTIVITY: 'Konnektivität',
  MAINTENANCE: 'Wartung',
  CHANGE_VALUE: 'Wert ändern',
  CANCEL: 'Abbrechen',
  REMOVE_ALL: 'Alle entfernen', // DeepL
  APPLY_CHANGES: 'Änderungen übernehmen ({0})', // DeepL
  UPDATE: 'Aktualisierung', // DeepL
  REMOVE: 'Entfernen',
  RESET: 'Zurücksetzen',
  PROBLEM_UPDATING: 'Problem bei der Aktualisierung', // DeepL
  PROBLEM_LOADING: 'Problem beim Laden',
  ANALOG_SENSORS: 'Analogsensoren',
  SETTINGS: 'Einstellungen',
  SETTINGS_UPDATED: 'Einstellungen aktualisiert',
  NAME_UPDATED: 'Name aktualisiert',
  SENSOR_UPDATED: 'Sensor aktualisiert',
  ANALOG_SENSOR_UPDATED: 'Analogsensor aktualisiert',
  OFFSET: 'Versatz', // DeepL
  FACTOR: 'Faktor',
  FREQ: 'Häufigkeit', // DeepL
  DUTY_CYCLE: 'Einschaltdauer', // DeepL
  UNIT: 'Maßeinheit',
  STARTVALUE: 'Startwert',
  EDIT: 'Bearbeiten', // DeepL
  TEMP_SENSORS: 'Temperatursensoren',
  WRITE_CMD_SENT: 'Befehl „Write“ gesendet', // DeepL
  EMS_BUS_WARNING:
    'EMS-Bus getrennt. Sollte diese Warnung nach einigen Sekunden weiterhin bestehen, überprüfen Sie bitte die Einstellungen und das Board-Profil.', // DeepL
  CONNECTED: 'Verbunden',
  TX_ISSUES: 'Probleme bei der Übertragung – Übertragungsmodus überprüfen', // DeepL
  DISCONNECTED: 'Keine Verbindung', // DeepL
  EMS_BUS_STATUS: 'EMS {0}',
  DATA_TRAFFIC: 'Datenverkehr',
  EMS_DEVICE: 'EMS-Gerät', // DeepL
  SUCCESS: 'ERFOLG',
  FAIL: 'FEHLER',
  QUALITY: 'QUALITÄT',
  STATUS_NAMES: [
    'EMS-Telegramme empfangen (Rx)',
    'EMS-Telegramme gelesen (Tx)',
    'EMS-Telegramme geschrieben (Tx)',
    'Temperatursensoren gelesen',
    'Analogsensoren gelesen',
    'MQTT-Nachrichten gesendet',
    'API-Aufrufe',
    'Syslog-Mitteilungen'
  ],
  NUM_DAYS: '{num} Tag{{e}}',
  NUM_SECONDS: '{num} Sekunde{{n}}',
  NUM_HOURS: '{num} Stunde{{n}}',
  NUM_MINUTES: '{num} Minute{{n}}',
  APPLICATION: 'Anwendung',
  CUSTOMIZATIONS: 'Anpassungen',
  APPLICATION_RESTARTING: 'EMS-ESP wird neu gestartet', // DeepL
  BOARD_PROFILE: 'Board-Profil',
  CUSTOM: 'Benutzerdefiniert',
  GPIO_OF: '{0} GPIO',
  BUTTON: 'Taster',
  TEMPERATURE: 'Temperatur',
  PHY_TYPE: 'Eth-PHY-Typ', // DeepL
  DISABLED: 'deaktiviert',
  TX_MODE: 'EMS-Tx-Modus', // DeepL
  EMS_BUS: 'EMS Bus',
  EMS_BUS_ID: 'ID EMS Bus',
  HARDWARE: 'Hardware',
  LANGUAGE_ENTITIES: 'Sprache (für Geräte-Entitäten)', // DeepL
  HIDE_LED: 'LED ausblenden',
  ENABLE_TELNET: 'Telnet-Konsole aktivieren', // DeepL
  ENABLE_ANALOG: 'Analogsensoren aktivieren', // DeepL
  CONVERT_FAHRENHEIT: 'Rechnen Sie Temperaturwerte in Fahrenheit um', // DeepL
  READONLY:
    'Schalten Sie den schreibgeschützten Modus ein (blockiert alle ausgehenden EMS-Tx-Schreibbefehle)', // DeepL
  WRITE_PROTECTION:
    'Schützen Sie die EMS-Geräte vor wiederholten und häufigen Schreibvorgängen', // DeepL
  WRITE_LIMIT: 'Max. Anzahl von Schreibvorgängen pro Minute (0 = keine Begrenzung)', // DeepL
  WRITE_LIMIT_REFUSE:
    'Schreiben über die zulässige Länge hinaus ist nicht zulässig (andernfalls wird lediglich eine Warnung protokolliert)', // DeepL
  UNDERCLOCK_CPU: 'CPU-Taktfrequenz herabsetzen', // DeepL
  REMOTE_TIMEOUT: 'Zeitlimit für Fernzugriff', // DeepL
  REMOTE_TIMEOUT_EN: 'Fernsteuerung bei fehlender Raumtemperatur deaktivieren', // DeepL
  HEATINGOFF: 'Heizkessel starten, wobei die Zwangsheizung ausgeschaltet ist', // DeepL
  MIN_DURATION: 'Wartezeit', // DeepL
  ENABLE_SHOWER_TIMER: 'Dusch-Timer aktivieren', // DeepL
  ENABLE_SHOWER_ALERT: 'Duschalarm aktivieren',
  TRIGGER_TIME: 'Auslösezeit',
  COLD_SHOT_DURATION: 'Dauer der Kaltzufuhr', // DeepL
  FORMATTING_OPTIONS: 'Formatierungsoptionen',
  BOOLEAN_FORMAT_DASHBOARD: 'Web im Booleschen Format', // DeepL
  BOOLEAN_FORMAT_API: 'API/MQTT im booleschen Format', // DeepL
  ENUM_FORMAT: 'Enum-Format API/MQTT', // DeepL
  INDEX: 'Inhaltsverzeichnis', // DeepL
  ENABLE_PARASITE: '1-Wire-Parasitstrom aktivieren', // DeepL
  LOG_HEX: 'Protokollieren Sie EMS-Telegramme im Hexadezimalformat', // DeepL
  ENABLE_SYSLOG: 'Syslog aktivieren',
  LOG_LEVEL: 'Protokollierungsstufe', // DeepL
  MARK_INTERVAL: 'Intervall markieren', // DeepL
  SECONDS: 'Sekunden',
  MINUTES: 'Minuten',
  HOURS: 'Stunden',
  RESTART: 'Neustart', // DeepL
  RESTART_TEXT:
    'EMS-ESP muss neu gestartet werden, damit geänderte Systemeinstellungen übernommen werden.', // DeepL
  RESTART_CONFIRM: 'Sind Sie sicher, dass Sie EMS-ESP neu starten möchten?', // DeepL
  COMMAND: 'Befehl',
  CUSTOMIZATIONS_RESTART:
    'Alle individuellen Anpassungen wurden entfernt. Neustart…', // DeepL
  CUSTOMIZATIONS_FULL:
    'Die Anzahl der ausgewählten Entitäten hat das Limit überschritten. Bitte speichern Sie in mehreren Schritten.', // DeepL
  CUSTOMIZATIONS_SAVED: 'Anpassungen aktualisiert', // DeepL
  CUSTOMIZATIONS_HELP_1:
    'Wählen Sie ein Gerät aus und passen Sie die Optionen der Entitäten an', // DeepL
  CUSTOMIZATIONS_HELP_2: 'Als Favorit markieren',
  CUSTOMIZATIONS_HELP_3: 'Schreibaktion deaktivieren',
  CUSTOMIZATIONS_HELP_4: 'Aus MQTT und API ausschließen', // DeepL
  CUSTOMIZATIONS_HELP_5: 'Von „Geräten“ ausblenden', // DeepL
  CUSTOMIZATIONS_HELP_6: 'Aus dem Speicher entfernen',
  SELECT_DEVICE: 'Wählen Sie ein Gerät aus',
  MODIFIED: 'Geändert',
  RESET_SELECTED: 'Ausgewählte zurücksetzen', // DeepL
  OPTIONS: 'Optionen',
  NAME: 'Name',
  CUSTOMIZATIONS_RESET:
    'Sind Sie sicher, dass Sie alle individuellen Anpassungen entfernen möchten?', // DeepL
  SYSTEM_INFORMATION: 'Systeminformationen', // DeepL
  HELP_INFORMATION_1:
    'Besuchen Sie das Online-Wiki, um Anleitungen zur Konfiguration von EMS-ESP zu erhalten.', // DeepL
  HELP_INFORMATION_2:
    'Für einen Live-Chat mit der Community treten Sie bitte unserem Discord-Server bei', // DeepL
  HELP_INFORMATION_3: 'Um eine Funktion anzufragen oder einen Fehler zu melden', // DeepL
  HELP_INFORMATION_4:
    'Geben Sie bei der Meldung eines Problems Ihre Systeminformationen an, um eine schnellere Bearbeitung zu gewährleisten', // DeepL
  HELP_INFORMATION_5:
    'EMS-ESP wird von Freiwilligen entwickelt. Ein Tip über Ko-fi hilft, das Projekt am Leben zu halten',
  UPLOAD: 'Hochladen',
  DOWNLOAD: 'Herunterladen',
  INSTALL: 'Installieren',
  REINSTALL: 'Erneut installieren',
  REINSTALL_CONFIRM: 'Möchten Sie Version {0} wirklich erneut installieren?',
  FAILED: 'fehlgeschlagen', // DeepL
  SYSTEM: 'System',
  SYSTEM_LOG: 'Systemprotokoll',
  STATUS: 'Status',
  DOWNLOAD_UPLOAD: 'Herunterladen/Hochladen',
  CLOSE: 'Schließen',
  COMMAND_GUEST: 'Gäste können diesen Befehl ausführen', // DeepL
  TOKENS_RESET:
    'Bei diesem Update werden Zugriffstoken mit einem neuen Geräteschlüssel signiert, sodass bestehende API-Zugriffstoken nicht mehr funktionieren. Erstellen Sie für jede Integration, die die API nutzt – beispielsweise Home Assistant –, einen API-Schlüssel und verwenden Sie diesen anstelle des alten Tokens.', // DeepL
  API_KEYS: 'API-Schlüssel',
  API_KEYS_TEXT:
    'API-Schlüssel ermöglichen es Integrationen wie Home Assistant und Skripten, die API zu nutzen. Senden Sie den Schlüssel im Header „Authorization: Bearer <SCHLÜSSEL>“. Lese-Schlüssel können Werte auslesen und Befehle ausführen, die auch Gäste ausführen dürfen; Lese- und Schreib-Schlüssel können alles tun, was ein Administrator über die API tun kann.', // DeepL
  API_KEY_ACCESS: 'Zugriff',
  API_KEY_READ: 'Lesen',
  API_KEY_READ_WRITE: 'Lesen und Schreiben',
  API_KEY_SHOW_ONCE:
    'Kopieren Sie diesen Schlüssel jetzt und bewahren Sie ihn sicher auf. Er wird nicht erneut angezeigt.', // DeepL
  CREATED: 'Erstellt',
  COPY: 'Text', // DeepL
  COPIED: 'Kopiert',
  USE: 'Verwenden Sie',
  FACTORY_RESET: 'Werksreset', // DeepL
  SYSTEM_FACTORY_TEXT_DIALOG:
    'Sind Sie sicher, dass Sie EMS-ESP auf die Werkseinstellungen zurücksetzen möchten?', // DeepL
  STABLE: 'Stabil',
  DEVELOPMENT: 'Entwicklung',
  UPTIME: 'Systemverfügbarkeit', // DeepL
  LAST_RESTART: 'Letzter Neustart',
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
  POWER_AND_RESET: 'Stromversorgung und Zurücksetzen', // DeepL
  FREE_MEMORY: 'Freier Speicher', // DeepL
  BUFFER_SIZE: 'Maximale Puffergröße', // DeepL
  COMPACT: 'Kompakt', // DeepL
  SUMMARY: 'Zusammenfassung', // DeepL
  SHOW_MORE: '{n} weitere anzeigen',
  SHOW_LESS: 'Weniger anzeigen',
  COREDUMP: 'Absturzbericht', // DeepL
  DOWNLOAD_SYSTEM_BACKUP: 'Systemsicherung',
  ERROR: 'Unerwarteter Fehler, bitte versuchen Sie es erneut', // DeepL
  TIME_SET: 'Eingestellte Zeit', // DeepL
  MANAGE_USERS: 'Benutzer verwalten', // DeepL
  USER_WARNING:
    'Sie müssen mindestens einen Administratorbenutzer eingerichtet haben', // DeepL
  ADD: 'Hinzufügen',
  TELNET_ENABLED:
    'Die Telnet-Konsole ist aktiviert. Da Telnet nicht verschlüsselt ist, deaktivieren Sie es bitte in den Anwendungseinstellungen, falls Sie es nicht nutzen.', // DeepL
  TOO_MANY_LOGINS:
    'Zu viele fehlgeschlagene Anmeldeversuche – versuchen Sie es in einigen Minuten erneut', // DeepL
  PASSWORD_KEEP: 'Lassen Sie das Feld leer, um das aktuelle Passwort beizubehalten', // DeepL
  SETUP_TITLE: 'Legen Sie Ihre Passwörter fest', // DeepL
  SETUP_TEXT:
    'Dieses Gerät verwendet noch die werkseitigen Passwörter. Legen Sie Ihre eigenen fest, bevor Sie fortfahren.', // DeepL
  SETUP_ADMIN_PASSWORD: 'Neues Passwort für {name}',
  SETUP_AP_PASSWORD: 'Neues Passwort für den Zugangspunkt', // DeepL
  SETUP_AP_REQUIRED:
    'Es ist noch kein WLAN-Netzwerk eingerichtet, daher erfolgt der Zugriff über den Access Point. 8–63 Zeichen; diese werden beim nächsten Start des Access Points verwendet.', // DeepL
  SETUP_AP_OPTIONAL:
    'Empfohlen: 8–63 Zeichen; wird beim nächsten Start des Zugangspunkts übernommen. Lassen Sie das Feld leer, um die aktuelle Bezeichnung beizubehalten.', // DeepL
  SETUP_AP_DEFAULT:
    'Der Access Point verwendet noch das werkseitige Passwort. Legen Sie in den Einstellungen des Access Points ein eigenes Passwort fest.', // DeepL
  SETUP_VIEW_USER: 'Optional: Fügen Sie einen Gastbenutzer mit Lesezugriff hinzu.', // DeepL
  NETWORK_CORS_ORIGIN_HELP:
    'Die Webadresse, über die die API von einem Browser aus aufgerufen werden kann, zum Beispiel http://homeassistant.local:8123', // DeepL
  NETWORK_CORS_WILDCARD:
    'Mit * kann jede in einem Browser in Ihrem Netzwerk geöffnete Website die API aufrufen. Geben Sie stattdessen die genaue Adresse an.', // DeepL
  NETWORK_ALLOWED_HOSTS: 'Zulässige Hostnamen', // DeepL
  NETWORK_ALLOWED_HOSTS_HELP:
    'Diese Geräte können unter verschiedenen Namen in einem Browser aufgerufen werden, beispielsweise „ems-esp.fritz.box“ oder einem Reverse-Proxy-Namen. Ihre IP-Adresse, ihr Hostname und „hostname.local“ funktionieren stets.', // DeepL
  NOT_ENABLED: 'Nicht aktiviert',
  MQTT_ERRORS: 'MQTT-Fehler',
  DISCONNECT_REASON: 'Grund für die Unterbrechung', // DeepL
  MQTT_BASE_TOPIC: 'Grundlegendes Thema', // DeepL
  LAST_DISCONNECT: 'Letzte Unterbrechung', // DeepL
  CONNECTED_SINCE: 'Verbunden seit',
  ENABLE_MQTT: 'MQTT aktivieren',
  BROKER: 'Broker',
  BASE_TOPIC: 'Grundlagen', // DeepL
  MQTT_FORMAT: 'Thema/Payload-Format', // DeepL
  MQTT_NEST_1: 'In einem einzigen Thema verschachtelt', // DeepL
  MQTT_NEST_2: 'Als einzelne Themen', // DeepL
  MQTT_RESPONSE:
    'Veröffentlichen Sie die Ausgabe der Befehle in einem `response`-Thema', // DeepL
  MQTT_PUBLISH_TEXT_1: 'Veröffentlichen Sie Einzelwert-Topics bei Änderungen', // DeepL
  MQTT_PUBLISH_TEXT_2: 'Veröffentlichung in Befehlsthemen (ioBroker)', // DeepL
  MQTT_PUBLISH_TEXT_3: 'MQTT-Erkennung aktivieren', // DeepL
  MQTT_PUBLISH_TEXT_4: 'Präfix für die Discovery-Themen', // DeepL
  MQTT_PUBLISH_TEXT_5: 'Art der Erkennung', // DeepL
  MQTT_INPUT_NUMBER_FORMAT: 'Format für Zahleneingaben', // DeepL
  MQTT_PUBLISH_INTERVALS: 'Veröffentlichungsintervalle', // DeepL
  MQTT_INT_BOILER: 'Heizkessel und Wärmepumpen', // DeepL
  MQTT_INT_THERMOSTATS: 'Thermostate',
  MQTT_INT_SOLAR: 'Solarmodule',
  MQTT_INT_MIXER: 'Mischmodule', // DeepL
  MQTT_INT_WATER: 'Wassermodule', // DeepL
  MQTT_QUEUE: 'MQTT-Warteschlange',
  DEFAULT: 'Standard',
  MQTT_ENTITY_FORMAT: 'Format der Entitäts-ID', // DeepL
  MQTT_ENTITY_FORMAT_0: 'Einmalige Verwendung, langer Name (v3.4)', // DeepL
  MQTT_ENTITY_FORMAT_1: 'Einmalige Verwendung, kurzer Name', // DeepL
  MQTT_ENTITY_FORMAT_2: 'Mehrere Instanzen, kurzer Name', // DeepL
  MQTT_CLEAN_SESSION: '„Set clean session“', // DeepL
  MQTT_RETAIN_FLAG: 'Setzen Sie stets das Beibehaltungsflag', // DeepL
  MQTT_COMMANDS: 'Über MQTT empfangene Befehle',
  MQTT_COMMANDS_0: 'Aus, nur Werte lesen',
  MQTT_COMMANDS_1: 'Werte ändern und Befehle ausführen', // DeepL
  MQTT_COMMANDS_2: 'Alles, einschließlich Systembefehle', // DeepL
  INACTIVE: 'Inaktiv',
  ACTIVE: 'Aktiv',
  UNKNOWN: 'Unbekannt',
  SET_TIME: 'Zeit einstellen', // DeepL
  SET_TIME_TEXT:
    'Geben Sie unten das lokale Datum und die Uhrzeit ein, um die Uhrzeit einzustellen', // DeepL
  LOCAL_TIME: 'Ortszeit', // DeepL
  UTC_TIME: 'UTC-Zeit',
  ENABLE_NTP: 'NTP aktivieren', // DeepL
  NTP_SERVER: 'NTP-Server',
  TIME_ZONE: 'Zeitzone',
  ACCESS_POINT: 'Zugangspunkt',
  AP_PROVIDE: 'Zugangspunkt aktivieren', // DeepL
  AP_PROVIDE_TEXT_2: 'Wenn keine Netzwerkverbindung gefunden wird',
  AP_PROVIDE_TEXT_3: 'Niemals',
  AP_PREFERRED_CHANNEL: 'Bevorzugter Kanal',
  AP_HIDE_SSID: 'SSID ausblenden', // DeepL
  AP_CLIENTS: 'AP-Clients',
  AP_MAX_CLIENTS: 'Maximale Anzahl an Clients', // DeepL
  AP_LOCAL_IP: 'Lokale IP-Adresse', // DeepL
  IDLE: 'Leerlauf',
  SCAN_AGAIN: 'Erneut scannen', // DeepL
  NETWORK_NO_WIFI: 'Es wurden keine WLAN-Netzwerke gefunden', // DeepL
  NETWORK_BLANK_BSSID: 'Lassen Sie das Feld leer, um nur die SSID zu verwenden', // DeepL
  TX_POWER: 'Sendeleistung', // DeepL
  HOSTNAME: 'Hostname',
  NETWORK_DISABLE_SLEEP: 'Deaktivieren Sie den WLAN-Ruhemodus', // DeepL
  NETWORK_LOW_BAND: 'Verwenden Sie eine geringere WLAN-Bandbreite', // DeepL
  NETWORK_USE_DNS: 'mDNS-Dienst aktivieren', // DeepL
  NETWORK_ENABLE_CORS: 'CORS aktivieren', // DeepL
  NETWORK_CORS_ORIGIN: 'CORS-Ursprung', // DeepL
  NETWORK_FIXED_IP: 'Verwenden Sie eine feste IP-Adresse', // DeepL
  NETWORK_GATEWAY: 'Gateway',
  NETWORK_SUBNET: 'Subnetzmaske', // DeepL
  NETWORK_DNS: 'DNS-Server',
  ADDRESS_OF: '{0}-Adresse',
  ADMINISTRATOR: 'Administrator',
  GUEST: 'Gast',
  NEW: 'Neu', // DeepL
  NEW_ENTITY_NAME: 'Neuer Entitätsname',
  MIN: 'min',
  MAX: 'max',
  BLOCK_NAVIGATE_1: 'Sie haben ungespeicherte Änderungen', // DeepL
  BLOCK_NAVIGATE_2:
    'Wenn Sie zu einer anderen Seite wechseln, gehen Ihre nicht gespeicherten Änderungen verloren. Möchten Sie diese Seite wirklich verlassen?', // DeepL
  UPLOAD_ABORTED: 'Upload abgebrochen', // DeepL
  BLOCK_BUSY_1: 'Noch in Arbeit', // DeepL
  BLOCK_BUSY_2:
    'Wenn Sie diese Seite nun verlassen, wird der Vorgang abgebrochen. Möchten Sie die Seite wirklich verlassen?', // DeepL
  DISCARD: 'Verwerfen',
  COMMANDS_UPDATED: 'Befehle aktualisiert',
  V_REQUIRED: 'Erforderlich',
  V_BETWEEN: 'Muss zwischen {min} und {max} liegen',
  V_MAX_CHARS: 'Muss maximal {max} Zeichen umfassen', // DeepL
  V_CHARS: 'Muss {min}–{max} Zeichen umfassen', // DeepL
  V_IN_USE: 'Bereits im Einsatz', // DeepL
  V_IP: 'Muss eine IP-Adresse sein',
  V_HOSTNAME: 'Es muss sich um einen gültigen Hostnamen handeln', // DeepL
  V_IP_OR_HOSTNAME: 'Muss eine IP-Adresse oder ein Hostname sein',
  V_NAME: 'Bis zu {max} Zeichen: Buchstaben, Ziffern oder _',
  V_USERNAME: 'Bis zu {max} Zeichen: Buchstaben, Ziffern, _ oder .',
  V_DAY: 'Wählen Sie mindestens einen Tag aus', // DeepL
  V_HEX: 'Muss eine Hexadezimalzahl sein', // DeepL
  V_FINGERPRINT:
    'Es muss sich um einen SHA-1-Fingerabdruck (40 Hexadezimalziffern) handeln.', // DeepL
  V_EXAMPLE: 'Muss wie folgt aussehen: {example}', // DeepL
  V_NOT_DEFAULT: 'Wählen Sie ein anderes Passwort',
  ZERO_DISABLES: '0 schaltet die Funktion aus', // DeepL
  MINUS_ONE_DISABLES: '-1 schaltet die Funktion aus', // DeepL
  LED_TYPE: 'LED-Typ',
  PHY_POWER: 'PHY-Stromversorgung', // DeepL
  PHY_CLOCK: 'PHY-Takt',
  AUTO: 'Auto',
  PORT: 'Port',
  TIMEOUT: 'Zeitüberschreitung', // DeepL
  HOST: 'Host',
  SMTP_SERVER: 'SMTP-Server',
  KEEP_ALIVE: 'Keep-Alive',
  MQTT_REFRESH: 'MQTT aktualisieren',
  MQTT_REFRESHED: 'MQTT aktualisiert',
  MQTT_R_USER: 'Vom Benutzer getrennt',
  MQTT_R_TCP: 'TCP-Verbindung geschlossen',
  MQTT_R_PROTOCOL: 'Protokollversion nicht akzeptiert',
  MQTT_R_ID: 'Client-ID abgelehnt',
  MQTT_R_SERVER: 'Server nicht verfügbar',
  MQTT_R_CREDENTIALS: 'Ungültige Anmeldedaten', // DeepL
  MQTT_R_AUTH: 'Nicht autorisiert',
  MQTT_R_FINGERPRINT: 'Der TLS-Fingerabdruck stimmt nicht überein', // DeepL
  GPIO_INVALID: 'Ungültige GPIO-Einstellungen',
  CONNECTED_VIA: 'Verbunden über {0}',
  NETWORK_NOT_FOUND: 'Netzwerk nicht gefunden',
  CONNECTION_FAILED: 'Verbindung fehlgeschlagen',
  CONNECTION_LOST: 'Verbindung unterbrochen', // DeepL
  AP_LINGERING: 'Warten, bis der Systemzustand „Inaktiv“ ist', // DeepL
  NONE: 'Keine',
  LOG_NO_CONNECTION: 'Keine Konnektivität zum Protokollierungsdienst', // DeepL
  CHECK_SYSTEM_LOG: 'Überprüfen Sie das Systemprotokoll auf mögliche Ursachen', // DeepL
  VALUE_TYPE: 'Werttyp',
  DEFAULT_VALUE: 'Standardwert',
  DEFAULT_NAME: 'Standardname',
  ALWAYS_OFF: 'Immer ausgeschaltet', // DeepL
  ALWAYS_ON: 'Immer eingeschaltet', // DeepL
  NO_DATA:
    'Noch keine Favoriten. Markieren Sie diese unter {customizations} oder sehen Sie sich alle Entitäten unter {devices} an.', // DeepL
  STAY: 'Bleiben Sie', // DeepL
  LEAVE: 'Überspringen', // DeepL
  MENU: 'Menü',
  MORE: 'Mehr',
  SHOW_PASSWORD: 'Passwort anzeigen',
  STATUS_RUNNING: 'EMS-ESP läuft',
  NUM_ERRORS: '{num} Fehler',
  NUM_WARNINGS: '{num} Warnung{{en}}',
  LOG_SINCE_START: 'Seit Neustart:',
  LOG_LATEST: 'Zuletzt {time}: {text}',
  HEAP: 'Heap',
  METER_USED: '{used} / {total} {unit} verbraucht', // DeepL
  MAX_BLOCK: 'Maximal {num}-KB-Block', // DeepL
  MAX_BLOCK_HELP:
    '„Max Block“ ist der größte Heap-Block, der auf einmal zugewiesen werden kann. Unterhalb von 40 KB können die Weboberfläche und MQTT ausfallen.', // DeepL
  FLASH_CHIP: 'Flash-Chip',
  FILE_SYSTEM: 'Dateisystem',
  DETAILS: 'Details',
  RECONNECTS: 'Verbindung wird wiederhergestellt', // DeepL
  CONNECTS: 'Verbindet', // DeepL
  ACTIVITY_HELP:
    'Einige wenige Rx-Fehler sind normal. Viele Tx-Fehler deuten in der Regel darauf hin, dass der falsche Tx-Modus für Ihren Heizkessel eingestellt ist.', // DeepL
  PAUSE: 'Pause',
  RESUME: 'Zusammenfassung', // DeepL
  LOG_PAUSED: 'Angehalten, Zeilenumbrüche zurückgehalten: {num}', // DeepL
  CLEAR: 'Löschen',
  FILTER_LINES: 'Filterzeilen', // DeepL
  SCHEDULER: 'Planer',
  SCHEDULER_HELP_1:
    'Automatisieren Sie Befehle, indem Sie unten geplante Ereignisse hinzufügen', // DeepL
  SCHEDULER_HELP_2: 'Beim Start', // DeepL
  SCHEDULE: 'Zeitplan',
  TIME: 'Zeit',
  TIMER: 'Timer',
  ONCHANGE: 'Bei Änderungen', // DeepL
  CONDITION: 'Bedingung', // DeepL
  SCHEDULE_UPDATED: 'Zeitplan aktualisiert',
  CUSTOM_ENTITIES: 'Benutzerdefinierte Entitäten', // DeepL
  ENTITIES_HELP_1:
    'Definieren Sie benutzerdefinierte EMS-Entitäten oder dynamische Benutzervariablen', // DeepL
  ENTITIES_UPDATED: 'Aktualisierte Entitäten', // DeepL
  WRITEABLE: 'Bearbeitbar', // DeepL
  SHOWING: 'Anzeigen', // DeepL
  SEARCH: 'Suche',
  CERT: 'CA-Zertifikat (PEM)',
  ENABLE_TLS: 'TLS aktivieren', // DeepL
  TLS_CHECK: 'Überprüfen Sie den Broker mit', // DeepL
  TLS_CHECK_CA: 'CA-Zertifikat',
  TLS_CHECK_FINGERPRINT: 'Zertifikats-Fingerabdruck (SHA-1)', // DeepL
  TLS_CHECK_NONE: 'Keine Angabe, nicht angekreuzt', // DeepL
  TLS_NOT_CHECKED:
    'Die Verbindung ist verschlüsselt, der Broker wird jedoch nicht überprüft, sodass sich ein anderes Gerät im Netzwerk als dieser ausgeben könnte', // DeepL
  TLS_CA_NEEDS_TIME:
    'Zertifikatsdatum-Prüfungen benötigen eine korrekte Gerätezeit - NTP aktivieren oder die Zeit manuell einstellen', // DeepL
  ON: 'Auf', // DeepL
  OFF: 'Aus',
  POLARITY: 'Polarität',
  ACTIVEHIGH: 'Aktiv hoch', // DeepL
  ACTIVELOW: 'Aktiv-Low', // DeepL
  UNCHANGED: 'Unverändert',
  SECURITY_1: 'Benutzer hinzufügen oder entfernen',
  DOWNLOAD_UPLOAD_1: 'Einstellungen herunterladen und hochladen', // DeepL
  MODULES: 'Module',
  MODULES_1: 'Externe Module aktivieren oder deaktivieren',
  NETWORK_DESC: 'WLAN, Ethernet und Hostname',
  AP_DESC: 'Eigener Hotspot für Einrichtung und Notfallzugriff',
  MQTT_DESC: 'Broker, Topics und Discovery',
  APPLICATION_DESC: 'EMS-Bus, Board, Sensoren und Formatierung',
  NTP_DESC: 'Zeitserver und Zeitzone',
  FIRMWARE_DESC: 'Version, Updates und Wiederherstellung',
  MODULES_UPDATED: 'Module aktualisiert',
  MODULES_NONE: 'Es wurden keine externen Module erkannt', // DeepL
  RENAME: 'Umbenennen',
  ENABLE_MODBUS: 'Modbus aktivieren',
  VIEW_LOG: 'Protokoll anzeigen, um Probleme zu diagnostizieren', // DeepL
  SERVICES: 'Dienste',
  ALLVALUES: 'Alle Werte',
  WAIT_FIRMWARE: 'Die Firmware wird hochgeladen und installiert', // DeepL
  INSTALL_VERSION: 'Dies installiert Version {0}',
  UPDATE_AVAILABLE: 'Update verfügbar', // DeepL
  LATEST_VERSION: 'Sie verwenden die aktuellste Firmware-Version ({0})',
  PLEASE_WAIT: 'Bitte warten Sie', // DeepL
  RESTARTING_PRE: 'Systemstart', // DeepL
  RESTARTING_POST: 'Vorbereitung',
  AUTO_SCROLL: 'Automatischer Bildlauf', // DeepL
  DASHBOARD: 'Dashboard',
  DEVELOPER_MODE: 'Entwicklermodus',
  DISABLE_RESET: 'Werkseinstellungen zurücksetzen deaktivieren', // DeepL
  AUTO_FW_CHECK: 'Automatisch nach Firmware-Updates suchen',
  BYTES: 'Bytes',
  BITMASK: 'Bitmaske', // DeepL
  DUPLICATE: 'Duplikat', // DeepL
  DASHBOARD_1:
    'Alle aktiven EMS-Entitäten, die als Favoriten markiert sind, werden im Folgenden angezeigt, ebenso wie alle benutzerdefinierten Entitäten, Zeitpläne und externen Sensoren.', // DeepL
  NO_GPIO: 'Es wurde kein verfügbarer GPIO gefunden', // DeepL
  PLATFORM: 'Plattform',
  RELEASE_TYPE: 'Release-Typ', // DeepL
  FIRMWARE_VERSION_INFO: 'Firmware-Version', // DeepL
  USER_PROFILE: 'Benutzerprofil',
  ONLINE_HELP: 'Online-Hilfe',
  UPGRADE_IMPORTANT_MESSAGES: 'Wichtige Update-Meldungen', // DeepL
  UPGRADE_IMPORTANT_MESSAGES_2:
    'Sie führen ein Upgrade auf eine neue Hauptversion durch. Es wird empfohlen, zunächst eine Systemsicherung durchzuführen. Überprüfen Sie außerdem die Online-Hilfe auf etwaige grundlegende Änderungen.', // DeepL
  UPGRADE_IMPORTANT_MESSAGES_3:
    'Version 3.10 enthält grundlegende Sicherheitsänderungen. Erstellen Sie zunächst eine Systemsicherung: Nach dem Upgrade werden die Passwörter gehashte gespeichert, und ältere Versionen können diese nicht mehr lesen; für eine Rückkehr zu einer früheren Version ist daher diese Sicherung erforderlich. Jeder API-Aufruf erfordert fortan einen API-Schlüssel, sodass Integrationen wie Home Assistant aktualisiert werden müssen. Lesen Sie die grundlegenden Änderungen in der Online-Hilfe, bevor Sie fortfahren.', // DeepL
  WARNING_SYSTEM_BACKUP:
    'Hiermit erstellen Sie eine Sicherungskopie Ihrer vollständigen Systemkonfiguration und Einstellungen. Passwörter und Schlüssel werden nicht berücksichtigt, es sei denn, Sie geben sie unten an; bei der Wiederherstellung der Sicherungskopie bleiben die bereits auf den Geräten gespeicherten Passwörter erhalten. Befehle sind stets enthalten und können Anmeldedaten enthalten; seien Sie daher vorsichtig beim Weitergeben. Möchten Sie fortfahren?', // DeepL
  BACKUP_INCLUDE_SECRETS:
    'Fügen Sie Passwörter und Schlüssel hinzu (die für die Wiederherstellung auf einem neuen Gerät benötigt werden)', // DeepL
  TEST_EMAIL_SUCCESSFUL: 'Test-E-Mail gesendet', // DeepL
  SYSTEM_NAME: 'Systemname',
  COMMANDS: 'Befehle',
  COMMANDS_HELP_1:
    'Definieren Sie im Folgenden wiederverwendbare, benannte Befehle. Diese können über die Konsole, die API/MQTT ausgeführt oder vom Planer aufgerufen werden.', // DeepL
  COMMAND_EXECUTED: 'Befehl ausgeführt', // DeepL
  PROFILES: 'Profile',
  PROFILE: 'Profil',
  PROFILES_HELP_1:
    'Definieren Sie unten benannte Einstellungsbündel. Der Zeitplaner kann ein Profil auf einmal anwenden; jeder Schritt ist ein Befehl mit einem Wert', // DeepL
  PROFILES_UPDATED: 'Profile aktualisiert', // DeepL
  PROFILE_EXECUTED: 'Profil ausgeführt', // DeepL
  PROFILE_GUEST: 'Gäste dürfen dieses Profil ausführen', // DeepL
  PROFILE_NONE: 'Keine Profile gefunden', // DeepL
  PROFILE_STEPS: 'Schritte', // DeepL
  PROFILE_STEP_N: 'Schritt {num}', // DeepL
  ADD_PROFILE: 'Profil hinzufügen', // DeepL
  EDIT_PROFILE: 'Profil bearbeiten', // DeepL
  ADD_STEP: 'Schritt hinzufügen', // DeepL
  MOVE_UP: 'Nach oben', // DeepL
  MOVE_DOWN: 'Nach unten', // DeepL
  TARGET: 'Ziel', // DeepL
  SCHEDULER_NO_PROFILES: 'Fügen Sie zuerst ein Profil auf der Seite „Profile“ hinzu', // DeepL
  ALERTS: 'Alarme', // DeepL
  ALERTS_HELP_1:
    'Benachrichtigen, wenn ein Wert einen Schwellenwert überschreitet. Per E-Mail, MQTT-Nachricht oder Webhook', // DeepL
  ALERTS_UPDATED: 'Alarme aktualisiert', // DeepL
  ALERT_NONE: 'Keine Alarme gefunden', // DeepL
  ADD_ALERT: 'Alarm hinzufügen', // DeepL
  EDIT_ALERT: 'Alarm bearbeiten', // DeepL
  ALERT_STATE: 'Status', // DeepL
  ALERT_CHANNELS: 'Kanäle', // DeepL
  ALERT_OK: 'OK',
  ALERT_TRIGGERED: 'Ausgelöst', // DeepL
  ALERT_RESTORED: 'Wiederhergestellt', // DeepL
  ALERT_BOTH: 'Beides', // DeepL
  ALERT_ENTITY: 'Entität', // DeepL
  ALERT_TEST_SENT: 'Testbenachrichtigung gesendet', // DeepL
  THRESHOLD: 'Schwellenwert', // DeepL
  HYSTERESIS: 'Hysterese', // DeepL
  COOLDOWN_MIN: 'Abklingzeit (Minuten)', // DeepL
  NOTIFY_ON: 'Benachrichtigen bei', // DeepL
  ALERT_EMAIL_DISABLED: 'Zuerst E-Mail in den Anwendungseinstellungen aktivieren', // DeepL
  ALERT_MQTT_DISABLED: 'Zuerst MQTT in den MQTT-Einstellungen aktivieren', // DeepL
  ALERT_WEBHOOK_DISABLED: 'Zuerst den Webhook oben aktivieren', // DeepL
  CHANNEL_EMAIL: 'E-Mail',
  CHANNEL_MQTT: 'MQTT-Nachricht', // DeepL
  CHANNEL_WEBHOOK: 'Webhook',
  MESSAGE_TRIG: 'Nachricht bei Auslösung (optional)', // DeepL
  MESSAGE_REST: 'Nachricht bei Wiederherstellung (optional)', // DeepL
  WEBHOOK: 'Webhook',
  WEBHOOK_HELP: 'Gemeinsame URL für Alarme mit aktiviertem Webhook-Kanal', // DeepL
  WEBHOOK_URL: 'Webhook-URL',
  ENABLE_WEBHOOK: 'Webhook aktivieren', // DeepL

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
  RUN: 'Ausführen', // DeepL
  INTERNET_CONNECTION_CHECK: 'Online nach verfügbaren Versionen suchen', // DeepL
  UPLOAD_BACKUP_TEXT:
    'Klicken Sie hier, um eine Sicherungsdatei (.json) auszuwählen, oder ziehen Sie sie hierher', // DeepL
  UPLOAD_FIRMWARE_TEXT:
    'Klicken Sie hier, um eine Firmware-Datei im Format .bin/.md5 auszuwählen oder hier abzulegen', // DeepL
  UPLOAD_MD5_RECEIVED:
    'Digest empfangen, laden Sie nun die Firmware-Datei im .bin-Format hoch', // DeepL
  UPLOAD_MD5_MATCHED: 'MD5-Übereinstimmung, Firmware-Installation…', // DeepL
  UPLOAD_NOT_OFFICIAL:
    'Dies ist keine offizielle EMS-ESP-Version. Installieren Sie nur Firmware, der Sie vertrauen.', // DeepL
  UPLOAD_NOT_OFFICIAL_HELP:
    'Informationen zu offiziellen und benutzerdefinierten Builds', // DeepL
  UPLOAD_INSTALL_ANYWAY: 'Trotzdem installieren',
  OFFICIAL_BUILD: 'Offizielle Version', // DeepL
  CUSTOM_BUILD: 'Benutzerdefinierte Version', // DeepL
  USING_CUSTOM_FIRMWARE: 'Sie verwenden eine benutzerdefinierte Firmware', // DeepL
  PASSWORD_CONFIRM_TITLE: 'Geben Sie Ihr Passwort erneut ein', // DeepL
  PASSWORD_CONFIRM_TEXT:
    'Zu Ihrer Sicherheit geben Sie bitte vor dieser Änderung Ihr Passwort ein. Sie werden 5 Minuten lang nicht erneut dazu aufgefordert.', // DeepL
  PASSWORD_CONFIRM_BUTTON: 'Bestätigen',
  PASSWORD_WRONG: 'Falsches Passwort',
  PASSWORD_NOT_CONFIRMED: 'Abgebrochen, das Passwort wurde nicht eingegeben',
  RECOVERY_APP: 'Recovery-App', // DeepL
  RECOVERY_NOT_INSTALLED: 'Nicht installiert',
  RECOVERY_INSTALLED: 'Wiederherstellungs-Firmware installiert',
  RESTART_INTO_RECOVERY: 'Neustart in die Recovery-App', // DeepL
  RECOVERY_NOT_FOUND: 'Die Recovery-App wurde online nicht gefunden', // DeepL
  RECOVERY_START_FAILED:
    'Die Recovery-App lässt sich nicht starten; möglicherweise ist sie veraltet oder beschädigt. Installieren Sie zunächst die neueste Version.', // DeepL
  PARTITION_START_FAILED:
    'Diese Firmware lässt sich nicht starten; sie ist möglicherweise beschädigt', // DeepL
  INSTALLED_VERSIONS: 'Installierte Versionen',
  EMSESP_APP: 'EMS-ESP-App', // DeepL
  EMSESP_FIRMWARE: 'EMS-ESP Firmware',
  NO_UPDATES_AVAILABLE: 'Es sind keine Aktualisierungen verfügbar', // DeepL
  SWITCH_TO_DEV: 'Wechseln Sie zu dev {0}', // DeepL
  SWITCH_TO_STABLE: 'Wechseln Sie zur stabilen Version {0}', // DeepL
  SAVE: 'Speichern',
  NEEDS_RESTART: 'Muss neu gestartet werden', // DeepL
  CHANGED_SETTINGS: '{num} geänderte Einstellung{{en}}',
  SAVED_RESTART:
    'Gespeichert. Starten Sie EMS-ESP neu, um die neuen Einstellungen zu übernehmen.', // DeepL
  RESTART_NOW: 'Jetzt neu starten',
  COPY_FAILED:
    'Das Kopieren ist nicht möglich; wählen Sie den Text aus und kopieren Sie ihn bitte selbst.', // DeepL
  DOCUMENTATION: 'Dokumentation',
  COMMUNITY_CHAT: 'Community-Chat',
  REPORT_ISSUE: 'Einen Fehler melden oder eine Funktion anfordern', // DeepL
  SUPPORT_PROJECT: 'Projekt unterstützen',
  GET_HELP: 'Hilfe erhalten', // DeepL
  REPORT_PROBLEM: 'Ein Problem melden',
  REPORT_STEP_1: 'Systeminformationen herunterladen',
  REPORT_STEP_1_TEXT:
    'Version, Platine, EMS-Bus-Status, angeschlossene Geräte und Einstellungen, ohne Passwörter', // DeepL
  REPORT_STEP_2: 'Das aktuelle Protokoll speichern',
  REPORT_STEP_2_TEXT:
    'Stellen Sie zunächst die Protokollierungsstufe auf „TRACE“ ein, wenn das Problem bei einem Gerät liegt.', // DeepL
  REPORT_STEP_3: 'Eröffnen Sie ein Ticket oder stellen Sie Ihre Frage auf Discord', // DeepL
  REPORT_STEP_3_TEXT:
    'Fügen Sie beide Dateien bei oder fügen Sie die kurze Zusammenfassung unten in einen Chat ein', // DeepL
  NEW_ISSUE: 'Neues Problem', // DeepL
  SHORT_SUMMARY: 'Kurze Zusammenfassung', // DeepL
  LICENSE_TEXT: 'Open Source unter der LGPL-3.0-Lizenz',
  ADMIN_ACCESS_TEXT: 'Voller Zugriff auf Einstellungen, Geräte und die API', // DeepL
  GUEST_ACCESS_TEXT:
    'können Werte einsehen und die Befehle ausführen, die Gäste ausführen dürfen', // DeepL
  LANGUAGE_BROWSER_ONLY: 'Dies betrifft nur diesen Browser', // DeepL
  LANGUAGE_ENTITIES_HINT:
    'Die Sprache für die Entitätsnamen der Geräte in MQTT und der API wird festgelegt in', // DeepL
  ADMINISTRATION: 'Verwaltung',
  API_KEYS_SHORT: 'Schlüssel für Home Assistant und Skripte',
  ADDRESSES: 'Adressen',
  SEARCH_SETTINGS: 'Sucheinstellungen', // DeepL
  NO_SETTINGS_MATCH:
    'Es wurden keine Einstellungen gefunden, die Ihrer Suche entsprechen', // DeepL
  GENERAL: 'Allgemeines', // DeepL
  BOARD: 'Board',
  ADVANCED: 'Fortgeschritten', // DeepL
  EMS_BUS_DESC: 'So kommuniziert EMS-ESP mit Ihrer Heizungsanlage.', // DeepL
  BOARD_DESC:
    'Die Pins stammen aus dem Board-Profil. Um sie selbst festzulegen, aktivieren Sie den Entwicklermodus und wählen Sie „Benutzerdefiniert“.', // DeepL
  FORMAT_DESC:
    'So werden Werte in der Web-Benutzeroberfläche und in MQTT-/API-Nutzdaten dargestellt.', // DeepL
  BOARD_PINS: 'Pins aus dem Profil',
  ENABLE_EMAIL: 'E-Mail-Benachrichtigungen aktivieren',
  SEND_TEST_EMAIL: 'Test-E-Mail senden',
  EMAIL_FROM: 'Aus', // DeepL
  EMAIL_TO: 'Zu', // DeepL
  EMAIL_SUBJECT: 'Betreff',
  WIFI_SCAN: 'WLAN-Scan', // DeepL
  SCAN: 'Scannen', // DeepL
  NETWORKS_NEARBY: 'Netzwerke in der Nähe',
  SIGNAL: 'Signal',
  CHANNEL: 'Kanal',
  WIFI_OPEN: 'öffnen', // DeepL
  WIFI_SAVED: 'gespeichert',
  NETWORK_ETHERNET_INFO:
    'Derzeit über Ethernet verbunden ({ip}). WLAN wird nur ohne Kabel verwendet.', // DeepL
  HOSTNAME_ACCESS: 'Hostname und Zugriff',
  IP_ADDRESS: 'IP-Adresse',
  NETWORK_ETH_10MBIT: '10 Mbit Halbduplex erzwingen',
  NETWORK_ETH_10MBIT_HELP: 'Nur bei defekten Schaltern oder langen Kabeln', // DeepL
  NETWORK_DISABLE_SLEEP_HELP: 'zuverlässiger, verbraucht etwas mehr Strom', // DeepL
  NETWORK_MDNS_HELP: 'Erreichbar unter {host}.local über mDNS', // DeepL
  NETWORK_FIXED_IP_HELP: 'Andernfalls wird DHCP verwendet', // DeepL
  NETWORK_CORS_HELP: 'Nur erforderlich, wenn eine andere Webseite die API aufruft', // DeepL
  NTP_TIME_ON_DEVICE: 'Zeit auf EMS-ESP',
  NTP_TIME_SERVER: 'Zeitserver',
  NTP_THERMOSTAT_CLOCK: 'Thermostat-Uhr', // DeepL
  NTP_THERMOSTAT_SYNC: 'Stellen Sie die Uhr des Thermostats ein', // DeepL
  NTP_THERMOSTAT_SYNC_HELP: 'Stellt Datum und Uhrzeit am EMS-Thermostat ein', // DeepL
  NTP_THERMOSTAT_SYNC_1: 'Ein, EMS-ESP-Zeitzone', // DeepL
  NTP_THERMOSTAT_SYNC_2: 'Ein, eigene Zeitzone', // DeepL
  NTP_THERMOSTAT_TZ: 'Zeitzone des Thermostats',
  MQTT_PREVIEW: 'Was veröffentlicht wird',
  MQTT_PREVIEW_CMD: 'wird als Befehl akzeptiert', // DeepL
  MQTT_PREVIEW_RESPONSE: 'Ausgabe von Befehlen',
  MQTT_BEHAVIOUR: 'Verhalten',
  MQTT_TOPICS: 'Themen und Nutzdaten', // DeepL
  MQTT_DISCOVERY: 'Erkundung', // DeepL
  MQTT_INTERVALS_HELP:
    'Sekunden zwischen den Veröffentlichungen, 0 = bei jeder Änderung veröffentlichen.', // DeepL
  MQTT_SINGLE_NO_DISCOVERY: 'nicht verfügbar bei der Erkennung von', // DeepL
  MQTT_DISCOVERY_NO_SINGLE: 'Nicht verfügbar bei Themen mit Einzelwerten unter', // DeepL
  MQTT_DISCOVERY_HELP:
    'Erstellt die Entitäten in Home Assistant oder Domoticz automatisch', // DeepL
  MQTT_ENTITY_FORMAT_WARN:
    'Eine Änderung hier führt dazu, dass alle Entitäten in Home Assistant umbenannt werden', // DeepL
  USERS: 'Benutzer',
  USERS_TEXT:
    'Administratoren können alle Einstellungen ändern. Gäste können sich die Inhalte ansehen und für Gäste gekennzeichnete Befehle ausführen.', // DeepL
  ADD_USER: 'Benutzer hinzufügen',
  EDIT_USER: 'Benutzer bearbeiten',
  ROLE: 'Rolle',
  ROLE_ADMIN: 'admin', // DeepL
  ROLE_GUEST: 'Gast',
  ADMIN: 'Admin',
  YOU: 'Sie', // DeepL
  NEW_PASSWORD: 'Neues Passwort',
  UNSAVED_CHANGES: '{num} ungespeicherte Änderung{{en}}',
  CREATE_KEY: 'Schlüssel erstellen',
  NEW_API_KEY: 'Neuer API-Schlüssel',
  NO_API_KEYS: 'Noch keine API-Schlüssel',
  API_KEYS_LIMIT: 'Sie können maximal {num} Tasten verwenden.', // DeepL
  REVOKE: 'Widerrufen',
  REVOKE_KEY: 'API-Schlüssel widerrufen',
  REVOKE_KEY_TEXT: 'Alles, was „{name}“ enthält, funktioniert sofort nicht mehr.', // DeepL
  MODULES_TEXT:
    'In diese Firmware integrierte optionale Funktionen. Hier können Sie diese aktivieren oder deaktivieren.', // DeepL
  BY_AUTHOR: 'von {name}',
  LICENSE_KEY: 'Lizenzschlüssel',
  MODULE_ACTIVATED: 'aktiviert',
  MODULE_PENDING: 'Aktivierung ausstehend',
  ENABLED: 'Aktiviert',
  UNDO: 'Rückgängig',
  FW_UPDATES: 'Aktualisierungen', // DeepL
  FW_VERSION_AVAILABLE: '{version} ist verfügbar',
  FW_RELEASE_NOTES: 'Versionshinweise',
  FW_UPDATES_OFFLINE:
    'Es konnte nicht online nach neuen Versionen gesucht werden. EMS-ESP benötigt hierfür eine Internetverbindung.', // DeepL
  FW_RESTART_RESET: 'Neustart und Zurücksetzen',
  FW_RECOVERY_TEXT:
    'In die Recovery-App neu starten? Diese verbindet sich mit Ihrem Netzwerk und richtet zudem einen eigenen Zugangspunkt ein, über den Sie Firmware hochladen können.', // DeepL
  FW_SIZE: 'Größe',
  FW_INSTALL_DATE: 'Installiert auf', // DeepL
  FW_UPLOAD_FAILED:
    'Upload fehlgeschlagen: falscher Dateityp oder Firmware für eine andere Platine', // DeepL
  FILE_TYPE_INVALID:
    'Dieser Dateityp wird nicht unterstützt. Wählen Sie bitte eine {types}-Datei aus.', // DeepL
  WHO_CAN_RUN: 'Wer kann das Programm ausführen?', // DeepL
  CMD_NONE: 'Es wurden keine Befehle gefunden', // DeepL
  CMD_NONE_MATCH: 'Es wurden keine Befehle gefunden, die Ihrer Suche entsprechen', // DeepL
  SCHEDULE_NONE: 'Es wurden keine Zeitpläne gefunden', // DeepL
  SCHEDULE_NONE_MATCH:
    'Es wurden keine Zeitpläne gefunden, die Ihrer Suche entsprechen', // DeepL
  CE_NONE: 'Es wurden keine Entitäten gefunden', // DeepL
  CE_ALL: 'Alle',
  CE_STORAGE: 'Speicherung', // DeepL
  CE_SOURCE: 'Quelle',
  CE_EMS_SOURCE: 'Gerät {device} · Telegramm {type} · Offset {offset}',
  CE_RAM_TEXT: 'wird bis zum Neustart beibehalten', // DeepL
  CE_NVS_TEXT: 'bleibt auch nach einem Neustart erhalten', // DeepL
  CE_EXCLUDED: 'nicht in API/MQTT',
  SEARCH_SENSORS: 'Suche nach Name, ID oder GPIO', // DeepL
  NO_SENSORS: 'Es wurden keine Sensoren gefunden', // DeepL
  NO_SENSORS_MATCH: 'Es wurden keine Sensoren gefunden, die Ihrer Suche entsprechen', // DeepL
  SENSORS_HELP_1:
    'Verwalten Sie Temperaturfühler und Analogsensoren, die an dieses Gerät angeschlossen sind', // DeepL
  TEMP_SENSORS_HELP:
    'Automatisch erkannt. Klicken Sie auf einen Sensor, um ihn umzubenennen oder einen Offset festzulegen', // DeepL
  FREE_GPIOS: 'Freie GPIOs',
  SYSTEM_SENSOR: 'Systemsensor',
  MASK_FAVORITE: 'Zu den Favoriten hinzufügen', // DeepL
  MASK_READONLY: 'Schreiben deaktiviert', // DeepL
  MASK_NO_API: 'Kein MQTT/API',
  MASK_HIDDEN: 'Verborgen', // DeepL
  MASK_REMOVED: 'Entfernt',
  FILTER_ALL: 'Alle',
  NUM_SELECTED: 'Ausgewählt: {num}',
  ALL_SHOWN: 'Alle anzeigen: {num}', // DeepL
  BULK_HINT:
    'Die Schaltflächen ändern die markierten Zeilen oder zeigen alle Zeilen an, wenn keine markiert ist.', // DeepL
  CLEAR_SELECTION: 'Eindeutige Auswahl', // DeepL
  NO_ENTITIES_MATCH: 'Es wurden keine Entitäten gefunden', // DeepL
  LIMIT_HELP:
    'Lassen Sie das Feld leer, um den integrierten Grenzwert zu verwenden.', // DeepL
  MIN_ABOVE_MAX: 'Der Mindestwert darf den Höchstwert nicht überschreiten', // DeepL
  RENAME_DEVICE: 'Gerät umbenennen',
  WEEKLY: 'Wöchentlich',
  EVERY_DAY: 'Jeden Tag',
  EVERY_MONTH: 'Jeden Monat',
  SCHEDULE_MONTHS: 'Monate',
  SCHEDULE_MDAY: 'Tag im Monat',
  SCHEDULER_NO_COMMANDS:
    'Fügen Sie zunächst einen Befehl auf der Seite „Befehle“ hinzu', // DeepL
  DU_SETTINGS: 'EMS-ESP-Einstellungen',
  DU_SETTINGS_TEXT:
    'Sicherung der EMS-ESP-Einstellungen: Netzwerk, MQTT, Anpassungen, Planer, benutzerdefinierte Entitäten und Module. Das Hochladen einer Einstellungs- oder Sicherungsdatei führt zu einem Neustart von EMS-ESP.', // DeepL
  HB_TITLE: 'Heizungseinstellungen',
  HB_TEXT:
    'Speichert die aktuellen Werte Ihres Heizkessels, Thermostats und anderer EMS-Geräte, sodass Sie diese später wiederherstellen können, beispielsweise nach dem Austausch eines Geräts. Schreibgeschützte Entitäten und Befehle werden bei einer Wiederherstellung niemals verändert.', // DeepL
  HB_BACKUP: 'Heizungseinstellungen sichern',
  HB_RESTORE: 'Heizungseinstellungen wiederherstellen',
  DATA_EXPORT: 'Datenexport',
  DATA_EXPORT_TEXT:
    'Für Support- und Analysezwecke. Diese Dateien können nicht wieder hochgeladen werden.', // DeepL
  NUM_VALUES: '{num} Wert{{e}}',
  HB_NOTHING: 'keine weiteren Angaben erforderlich', // DeepL
  FILE_NAME: 'Dateiname',
  HB_NOTE: 'Hinweis (optional, wird beim Wiederherstellen erneut angezeigt)', // DeepL
  HB_INCOMPLETE:
    'Werte, die noch nicht vom Bus ausgelesen wurden, werden nicht angezeigt. Warten Sie nach einem Neustart einige Minuten, bis eine vollständige Datensicherung vorliegt.', // DeepL
  HB_RESTORE_TEXT:
    'Wählen Sie eine Sicherungskopie der Heizungseinstellungen aus. Es wird nichts gespeichert, bis Sie die Änderungen überprüft und bestätigt haben.', // DeepL
  HB_DROP:
    'Klicken Sie hier, um eine Heizungs-Backup-Datei (.json) auszuwählen, oder ziehen Sie diese hier hinein', // DeepL
  HB_INVALID: 'Dies ist keine Sicherung der Heizungseinstellungen', // DeepL
  HB_OTHER_FILE: 'Bitte wählen Sie eine andere Datei aus', // DeepL
  HB_SAME_DEVICE: 'dasselbe Gerät', // DeepL
  HB_NOT_CONNECTED: 'Nicht verbunden', // DeepL
  HB_OTHER_DEVICE:
    'anderes Gerät (Produkt-ID {backup}im Backup, {now}verbunden), übersprungen', // DeepL
  HB_UNIT_MISMATCH:
    'Diese Sicherung enthält Temperaturangaben in {unit}. Ändern Sie die Temperatureinheit in den Anwendungseinstellungen, bevor Sie die Sicherung wiederherstellen.', // DeepL
  HB_CHANGED: 'Geändert',
  ALL: 'Alle',
  HB_NOW: 'Nun', // DeepL
  HB_BACKUP_VALUE: 'Sicherung',
  HB_NOT_AVAILABLE: 'nicht verfügbar',
  HB_SENDING: 'Senden', // DeepL
  HB_WRITTEN: 'geschrieben',
  HB_RESTORE_NUM: '{num} Wert{{e}} wiederherstellen',
  RESTORE: 'Wiederherstellen',
  HB_CONFIRM: '{num} Wert{{e}} aus {file} in die EMS-Geräte schreiben?',
  HB_CONFIRM_TEXT:
    'Werte werden einzeln gesendet. Wenn ein Gerät einen Wert ablehnt, werden die übrigen dennoch gesendet.', // DeepL
  HB_DONE: '{num} Wert{{e}} geschrieben',
  HB_DONE_FAILED:
    '{num} ist fehlgeschlagen. Geräte lehnen Werte auf Installateur-Ebene häufig ab; Einzelheiten finden Sie im Systemprotokoll.', // DeepL
  HB_NO_CHANGES: 'Es gibt keine Abweichungen vom Backup', // DeepL
  HB_DIFFERENT_DEVICE: 'anderes Gerät',
  SELECT_ALL: 'Alles auswählen', // DeepL
  DASHBOARD_EMPTY: 'Es gibt noch nichts anzuzeigen', // DeepL
  NO_DEVICES: 'Es wurden noch keine EMS-Geräte gefunden', // DeepL
  ADD_COMMAND: 'Befehl hinzufügen',
  EDIT_COMMAND: 'Befehl „Bearbeiten“', // DeepL
  RUN_COMMAND: 'Befehl ausführen',
  ADD_SCHEDULE: 'Zeitplan hinzufügen',
  EDIT_SCHEDULE: 'Zeitplan bearbeiten',
  ADD_ENTITY: 'Entität hinzufügen',
  EDIT_ENTITY: 'Entität bearbeiten', // DeepL
  ADD_ANALOG_SENSOR: 'Analogen Sensor hinzufügen', // DeepL
  EDIT_ANALOG_SENSOR: 'Analogsensoren bearbeiten', // DeepL
  REMOVE_ANALOG_SENSOR: 'Analogsensor entfernen', // DeepL
  REMOVE_SENSOR_TEXT: 'Der Sensor „{name}“ wird sofort entfernt.', // DeepL
  EDIT_TEMP_SENSOR: 'Temperatursensor bearbeiten',
  INSTALL_FIRMWARE: 'Firmware installieren ({channel})',
  PARTITION: 'Abschnitt', // DeepL
  PULSE: 'Pulse', // DeepL
  SYS_HOME: 'Zuhause', // draft, please review
  SYS_HOME_HELP:
    'Kurzer Überblick - Karten über den Titel verschieben. Alles andere findest du im Menü.', // draft, please review
  SYS_DASHBOARD_DRAG: 'Zum Sortieren ziehen', // draft, please review
  SYS_TILE_COLLAPSE: 'Einklappen', // draft, please review
  SYS_TILE_EXPAND: 'Ausklappen', // draft, please review
  SYS_CONFIRM_TITLE: 'Heizungseinstellung ändern?', // draft, please review
  SYS_CONFIRM_TITLE_RESET: 'Reset senden?', // draft, please review
  SYS_CONFIRM_TEXT: 'Dies wird sofort an Ihre Heizung gesendet.', // draft, please review
  SYS_CONFIRM_IRREVERSIBLE: 'Das lässt sich nicht rückgängig machen.', // draft, please review
  SYS_CONFIRM_SETTING: 'Einstellung', // draft, please review
  SYS_CONFIRM_CHANGE: 'Änderung', // draft, please review
  SYS_CONFIRM_NO_ASK: 'In diesem Browser nicht mehr fragen', // draft, please review
  SYS_CONFIRM_SEND: 'Senden', // draft, please review
  SYS_CONFIRM_HELP:
    'Schaltflächen auf der Startseite fragen nach, bevor sie Ihre Heizung ändern. Wenn Sie das abgeschaltet haben, können Sie es hier wieder einschalten.', // draft, please review
  SYS_CONFIRM_RESET: 'Wieder vor Änderungen fragen', // draft, please review
  SYS_DASHBOARD_EDIT_LAYOUT: 'Layout bearbeiten', // draft, please review
  SYS_DASHBOARD_DONE_LAYOUT: 'Fertig', // draft, please review
  SYS_DASHBOARD_ORDER_HELP:
    'Auf der Dashboard-Startseite auf Layout bearbeiten tippen und mit den Pfeilen sortieren (oder Titel auf dem Desktop ziehen). Markierte Favoriten erscheinen auch in ihrer Karte. Nur in diesem Browser gespeichert.', // draft, please review
  SYS_DASHBOARD_ORDER_RESET: 'Kartenreihenfolge zurücksetzen', // draft, please review
  SYS_DASHBOARD_HIDE_CARD: 'Karte ausblenden', // draft, please review
  SYS_DASHBOARD_SHOW_CARD: 'Karte einblenden', // draft, please review
  SYS_SENSORS_HELP:
    'Die am Gateway angeschlossenen Sensoren. Zum Ändern öffne Sensoren im Hauptmenü.', // draft, please review
  SYS_MENU: 'Systemmenü', // draft, please review
  SYS_MENU_HELP: 'Alle Werte von {name} in deiner Anlage.', // draft, please review
  SYS_SEARCH_HELP: 'Passende Werte aller Geräte.', // draft, please review
  SYS_FAV_HELP:
    'Deine wichtigsten Geräte-Entitäten. Mit dem Stern bei einem Wert änderst du die Liste.', // draft, please review
  SYS_FAV_NONE: 'Noch keine Favoriten. Markiere Werte mit dem Stern.', // draft, please review
  SYS_FAV_REMOVED: 'Aus den Favoriten entfernt', // draft, please review
  SYS_GROUP_HEATING: 'Heizung', // draft, please review
  SYS_GROUP_PLANT: 'Anlage', // draft, please review
  SYS_GROUP_OVERVIEW: 'Überblick', // draft, please review
  SYS_LEVEL_MOVE_ALL: 'Nur unter Alle Werte anzeigen', // draft, please review
  SYS_LEVEL_MOVE_NORMAL: 'In der Ansicht Wesentlich anzeigen',
  SYS_LEVEL_NOW_ALL: 'Wird jetzt nur unter Alle Werte angezeigt', // draft, please review
  SYS_LEVEL_NOW_NORMAL: 'Wird jetzt auch unter Wesentlich angezeigt',
  SYS_HC: 'Heizkreis {0}', // draft, please review
  SYS_DHW: 'Warmwasser', // draft, please review
  SYS_AHS: 'Zusatzheizung', // draft, please review
  SYS_HS: 'Wärmequelle', // draft, please review
  SYS_SRC: 'Quelle', // draft, please review
  SYS_OTHER_DEVICES: 'Weitere Geräte', // draft, please review
  SYS_SERVICE: 'Wartung & Fehler', // draft, please review
  SYS_ENERGY: 'Energie & Betriebszeiten', // draft, please review
  SYS_ENERGY_USE: 'Energieverbrauch', // draft, please review
  SYS_ENERGY_TAB_TOTAL: 'Gesamt', // draft, please review
  SYS_ENERGY_TAB_HEATING: 'Heizen', // draft, please review
  SYS_ENERGY_TAB_GAS: 'Gas', // draft, please review
  SYS_ENERGY_TAB_COOLING: 'Kühlen', // draft, please review
  SYS_ENERGY_DOWNLOAD: 'Verlauf herunterladen (CSV)', // draft, please review
  SYS_ENERGY_DOWNLOAD_EMPTY: 'Noch nichts zum Herunterladen. Der erste Tag wird um Mitternacht gespeichert.', // draft, please review
  SYS_ENERGY_HIDE_DAY: 'Tag ausblenden', // draft, please review
  SYS_ENERGY_HIDE_DAY_TEXT:
    '{0} im Verlauf ausblenden? Für einen Ausreißer durch einen zurückgesetzten oder geänderten Zähler. Tippe den Tag erneut an, um ihn wieder anzuzeigen.', // draft, please review
  SYS_ENERGY_SHOW_DAY: 'Tag einblenden', // draft, please review
  SYS_ENERGY_SHOW_DAY_TEXT: '{0} wieder im Verlauf anzeigen?', // draft, please review
  SYS_ENERGY_DAY_HIDDEN: 'Ausgeblendet', // draft, please review
  SYS_ENERGY_DELETE: 'Energieverlauf löschen', // draft, please review
  SYS_ENERGY_DELETE_TEXT:
    'Damit werden {0} Tage und {1} Monate Energieverlauf vom Gateway gelöscht. Das kann nicht rückgängig gemacht werden. Um die Werte für deine Unterlagen zu behalten, lade sie vorher als CSV-Datei herunter. Sie kann nicht wieder hochgeladen werden.', // draft, please review
  SYS_ENERGY_DELETED: 'Energieverlauf gelöscht', // draft, please review
  SYS_ENERGY_COMPRESSOR: 'Kompressor', // draft, please review
  SYS_ENERGY_BOOSTER: 'Zuheizer', // draft, please review
  SYS_ENERGY_ENV: 'Umwelt', // draft, please review
  SYS_ENERGY_SOLAR: 'Solar', // draft, please review
  SYS_ENERGY_COP: 'COP', // draft, please review
  SYS_ENERGY_EER: 'EER', // draft, please review
  SYS_ENERGY_SUPPLIED: 'Abgegebene Energie', // draft, please review
  SYS_ENERGY_SUPPLIED_HEAT: 'Abgegebene Wärme', // draft, please review
  SYS_ENERGY_SUPPLIED_COOL: 'Abgegebene Kälte', // draft, please review
  SYS_ENERGY_DEFROST: 'Abtauenergie', // draft, please review
  SYS_ENERGY_DEFROST_NOTE: 'Die abgegebene Wärme ist netto: Die beim Abtauen aus dem Heizkreis entnommene Wärme ist darin schon abgezogen.', // draft, please review
  SYS_ENERGY_CUMULATIVE:
    'Werte sind kumulativ seit Inbetriebnahme oder einem Reset des Reglers.', // draft, please review
  SYS_ENERGY_HISTORY: 'Verlauf', // draft, please review
  SYS_ENERGY_HISTORY_DAY: 'Tag', // draft, please review
  SYS_ENERGY_HISTORY_MONTH: 'Monat', // draft, please review
  SYS_ENERGY_HISTORY_YEAR: 'Jahr', // draft, please review
  SYS_ENERGY_HISTORY_TODAY: 'Heute', // draft, please review
  SYS_ENERGY_HISTORY_EMPTY:
    'Der Verlauf beginnt, sobald die Uhr gestellt ist und die ersten Energiezähler gemeldet werden.', // draft, please review
  SYS_ENERGY_COP_WEEK: '7-Tage-COP {0}', // draft, please review
  SYS_ENERGY_COP_RANGE: 'Zeitraum-COP {0}', // draft, please review
  SYS_ENERGY_EER_WEEK: '7-Tage-EER {0}', // draft, please review
  SYS_ENERGY_EER_RANGE: 'Zeitraum-EER {0}', // draft, please review
  SYS_HP_OVERVIEW: 'Wärmepumpe', // draft, please review
  SYS_HP_MODE_HEAT: 'Heizt bei Bedarf', // draft, please review
  SYS_HP_MODE_IDLE: 'Bereitschaft', // draft, please review
  SYS_HP_ACTIVE: 'Aktiv', // draft, please review
  SYS_HP_OFF: 'Aus', // draft, please review
  SYS_HP_DEFROST: 'Abtauen', // draft, please review
  SYS_HP_UTILITY_BLOCK: 'EVU-Sperre', // draft, please review
  SYS_HP_BLOCKED: 'Gesperrt', // draft, please review
  SYS_SCHED_MODE_ECO: 'Eco', // draft, please review
  SYS_SCHED_MODE_ECOPLUS: 'Eco+', // draft, please review
  SYS_SCHED_MODE_COMFORT: 'Komfort', // draft, please review
  SYS_SCHEDULE: 'Zeitprogramm', // draft, please review
  SYS_SCHEDULE_UNUSED: 'im manuellen Betrieb nicht aktiv', // draft, please review
  SYS_SCHEDULE_LOAD: 'Tippen zum Laden', // draft, please review
  SYS_SCHEDULE_HINT:
    'Tippe auf einen Tag, um die Schaltzeiten anzusehen oder zu ändern.', // draft, please review
  SYS_SCHEDULE_INVALID: 'Zeiten prüfen: eindeutige 15-Minuten-Schritte.', // draft, please review
  SYS_DAY_MO: 'Mo', // draft, please review
  SYS_DAY_TU: 'Di', // draft, please review
  SYS_DAY_WE: 'Mi', // draft, please review
  SYS_DAY_TH: 'Do', // draft, please review
  SYS_DAY_FR: 'Fr', // draft, please review
  SYS_DAY_SA: 'Sa', // draft, please review
  SYS_DAY_SU: 'So', // draft, please review
  SYS_OVERRIDE_UNTIL: 'Gesetzt auf {temp}° bis {time}', // draft, please review
  SYS_OVERRIDE_NEXT: 'Gesetzt auf {temp}° bis zum nächsten Schaltpunkt', // draft, please review
  SYS_OVERRIDE_STOP: 'Stopp', // draft, please review
  SYS_SEC_MODE: 'Betrieb', // draft, please review
  SYS_SEC_TEMPS: 'Temperaturen', // draft, please review
  SYS_SEC_STATUS: 'Status', // draft, please review
  SYS_SEC_ADVANCED: 'Heizkurve & Anlage', // draft, please review
  SYS_SEC_MEASURE: 'Messwerte', // draft, please review
  SYS_SEC_OTHER: 'Weitere Werte', // draft, please review
  SYS_LEVEL_NORMAL: 'Wesentlich',
  SYS_NO_RESULTS: 'Nichts gefunden. Probiere alle Werte oder einen anderen Begriff.', // draft, please review
  SYS_SEARCH_PLACES: 'Seiten und Module', // draft, please review
  SYS_NOTHING_HERE: 'Hier gibt es in der Stufe Wesentlich nichts anzuzeigen.',
  SYS_HIDDEN: '{num} verborgen',
  SYS_SEARCH_RESULTS: 'Suchergebnisse', // draft, please review
  SYS_CHANGED_WAS: 'geändert (vorher: {0})', // draft, please review
  SYS_NO_DEVICES: 'Noch keine Geräte gefunden.', // draft, please review
  SYS_ROOM_TEMP: 'Raumtemperatur', // draft, please review
  SYS_WISH: 'Wunsch', // draft, please review
  SYS_CURRENT: 'Aktuelle Temperatur', // draft, please review
  SYS_OUTDOOR: 'Außentemperatur', // draft, please review
  SYS_OUTDOOR_TODAY: 'Heute {min}° – {max}°', // draft, please review
  SYS_HUMIDITY: 'Luftfeuchtigkeit', // draft, please review
  SYS_NO_ACTIVE_FAULTS: 'Keine aktiven Störungen', // draft, please review
  SYS_FAULT_RESET: 'Störung zurücksetzen',
  SYS_FAULT_RESET_SENT:
    'Zurücksetzen gesendet. Besteht die Ursache noch, kommt die Störung wieder.',
  SYS_ACTIVE_FAULT: 'Aktive Störung: {code}', // draft, please review
  SYS_AWAY: 'Abwesend & Feiertage', // draft, please review
  SYS_AWAY_SET: 'Ich bin weg', // draft, please review
  SYS_AWAY_BACK: 'Ich bin zurück', // draft, please review
  SYS_AWAY_ACTIVE: 'Abwesend-Modus ist an', // draft, please review
  SYS_AWAY_PLANNED: 'Urlaubsdaten sind gesetzt', // draft, please review
  SYS_AWAY_NONE: 'Keine Abwesend- oder Feiertagsdaten', // draft, please review
  SYS_AWAY_EMPTY: 'Nicht gesetzt', // draft, please review
  SYS_AWAY_FROM: 'Von', // draft, please review
  SYS_AWAY_TO: 'Bis', // draft, please review
  SYS_AWAY_CLEAR: 'Löschen', // draft, please review
  SYS_AWAY_HINT:
    'Start- und Enddatum wählen. Der Thermostat speichert sie als Ferienzeitraum.', // draft, please review
  SYS_AWAY_DATE_ORDER: 'Das Enddatum muss am oder nach dem Startdatum liegen.', // draft, please review
  SYS_VACATION: 'Urlaub', // draft, please review
  SYS_VACATION_N: 'Urlaub {0}', // draft, please review
  SYS_HOLIDAY: 'Feiertag', // draft, please review
  SYS_FLOW: 'Vorlauf', // draft, please review
  SYS_RETURN: 'Rücklauf', // draft, please review
  SYS_PRESSURE: 'Anlagendruck', // draft, please review
  SYS_POWER: 'Leistung', // draft, please review
  SYS_BURNER_ON: 'Brenner läuft', // draft, please review
  SYS_BURNER_OFF: 'Brenner aus', // draft, please review
  SYS_DHW_HEATING: 'Wird gerade erwärmt', // draft, please review
  SYS_READY: 'Bereit', // draft, please review
  SYS_ONE_TIME: 'Einmalladung', // draft, please review
  SYS_DHW_CHARGING: 'Lädt…', // draft, please review
  SYS_NOTES: 'Hinweise', // draft, please review
  SYS_NOTES_SUB: 'Fehler und Wartung', // draft, please review
  SYS_LAST_FAULT: 'Letzter Fehler', // draft, please review
  SYS_MAINT_MSG: 'Wartungsmeldung', // draft, please review
  SYS_NEXT_MAINT: 'Nächste Wartung', // draft, please review
  SYS_FAULT_LAST: 'Letzte Störung / Meldung', // draft, please review
  SYS_FAULT_CTRL: 'Letzter Reglerfehler', // draft, please review
  SYS_FAULT_SERVICE: 'Servicecode', // draft, please review
  SYS_FAULT_CAUSE: 'Mögliche Ursache', // draft, please review
  SYS_FAULT_FIX: 'Maßnahme', // draft, please review
  SYS_FAULT_CLASS: 'Fehlerklasse', // draft, please review
  SYS_FAULT_ADD: 'Zusatzcode {0}', // draft, please review
  SYS_FAULT_UNKNOWN: 'Nicht in der Datenbank', // draft, please review
  SYS_FAULT_SCOPE: 'Nur für: {0}', // draft, please review
  SYS_FAULT_MACHINE: 'Maschinell übersetzt, nicht geprüft.', // draft, please review
  SYS_FAULT_FALLBACK: 'Noch nicht übersetzt: das ist der Text der Originalsprache.', // draft, please review
  SYS_FAULT_RAW_ONLY: 'Für dieses Gerät ist keine Erklärung verfügbar.', // draft, please review
  SYS_FAULT_SEARCH: 'Fehlercode nachschlagen', // draft, please review
  SYS_FAULT_SEARCH_HINT:
    'Code und Zusatzcode vom Display eingeben, z. B. H08, 6A 227 oder 1018.', // draft, please review
  SYS_FAULT_SOURCE: '{0} · {1} · Version {2} · {3} Einträge', // draft, please review
  SYS_FAULT_PACK_MISSING:
    'Keine Erklärungen für {0}-Fehlercodes installiert. Das Paket auf der Seite Herunterladen/Hochladen installieren; es wird im Gateway gespeichert und steht in jedem Browser zur Verfügung.', // draft, please review
  SYS_FAULT_PACK_SHORT: 'Erklärung nicht installiert', // draft, please review
  SYS_FAULT_PACK_REMOVE: 'Entfernen', // draft, please review
  SYS_FAULT_PACK_ERROR: 'Download fehlgeschlagen: {0}', // draft, please review
  SYS_FAULT_PACK_DISCLAIMER:
    'Die Erklärungen stammen aus dem Paket und werden ohne Gewähr auf Richtigkeit und Vollständigkeit bereitgestellt. Die Nutzung erfolgt auf eigene Verantwortung; beachte die Dokumentation deines Produkts.', // draft, please review
  SYS_FAULT_PACK_HELP:
    'Das Paket für deinen Hersteller und deine Sprache herunterladen und dann auf der Seite Herunterladen/Hochladen installieren.', // draft, please review
  SYS_FAULT_PACK_DOWNLOAD: 'Liste der Pakete', // draft, please review
  SYS_FAULT_PACK_FILE: 'Zu Herunterladen/Hochladen', // draft, please review
  SYS_FAULT_PACK_INSTALLED: 'Fehlercode-Paket installiert.', // draft, please review
  SYS_FAULT_PACK_UPLOAD_HINT:
    'Erklärungen zu den Fehlercodes eines Herstellers: was ein Code bedeutet, die mögliche Ursache und was zu tun ist. Ein Paket (.json) wird ohne Neustart im Gateway gespeichert.', // draft, please review
  SYS_FAULT_PACK_UPLOAD_TEXT:
    'Zum Auswählen klicken oder ein Fehlercode-Paket (.json) hierher ziehen', // draft, please review
  SYS_FAULT_PACK_NO_DEVICE:
    'In diesem System gibt es kein {0}-Gerät, deshalb wurde das Paket nicht installiert. Ein Paket wird nur für Geräte seiner Marke verwendet.', // draft, please review
  SYS_FAULT_PACK_NO_BRAND:
    'Das Paket wurde nicht installiert: Geräte ohne Marke (zum Beispiel {0}) können es nicht verwenden. Die Marke unter Anpassungen setzen (Gerät wählen, dann Umbenennen) und das Paket erneut installieren.', // draft, please review
  SYS_FAULT_NO_BRAND:
    'Dieses Gerät meldet keine Marke, deshalb können seine Fehlercodes nicht erklärt werden. Die Marke unter Anpassungen setzen: Gerät wählen, dann Umbenennen.', // draft, please review
  SYS_FAULT_SET_BRAND: 'Anpassungen öffnen', // draft, please review
  CZ_NO_BRAND: 'keine Marke', // draft, please review
  SYS_FAULT_PACK_TITLE: 'Fehlercode-Pakete', // draft, please review
  SYS_FAULT_PACK_UNSUPPORTED:
    'Dieses Gateway kann keine Fehlercode-Pakete speichern. Es braucht eine neuere Firmware und mindestens 16 MB Flash.', // draft, please review
  SYS_FAULT_NONE: 'Keine gespeicherte Störung.', // draft, please review
  SYS_FAULT_UNTIL_NOW: 'bis jetzt', // draft, please review
  SYS_SEV_INFO: 'Betriebsmeldung', // draft, please review
  SYS_SEV_SERVICE: 'Service / Wartung', // draft, please review
  SYS_SEV_WARN: 'Störung (eingeschränkt)', // draft, please review
  SYS_SEV_ERROR: 'Schwere Störung', // draft, please review
  SYS_SEV_UNKNOWN: 'Unbekannt', // draft, please review
  SYS_MAINTENANCE: 'Wartung', // draft, please review
  REQUIRES_HARDWARE: '{0} ist erforderlich',
  UPLOAD_FIRMWARE: 'Hochladen',
  GPIO_RX: 'Rx',
  GPIO_TX: 'Tx',
  GPIO_LED: 'LED',
  NTP_STATUS: 'NTP {0}',
  FLASH_MEMORY: 'Flash',
  NUM_DEVICES: '{num} Geräte',
  MAC_ADDRESS: 'MAC-Adresse',
  MQTT_STATUS: 'MQTT {0}',
  ACTIVE_STATUS: 'Aktiv',
  INACTIVE_STATUS: 'Inaktiv',
  CONNECTED_STATUS: 'Verbunden',
  DISCONNECTED_STATUS: 'Keine Verbindung',
  MQTT_HEARTBEAT: 'Heartbeat'
};

export default de;
