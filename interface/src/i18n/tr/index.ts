import type { Translation } from '../i18n-types';

const tr: Translation = {
  LANGUAGE: 'Dil',
  RETRY: 'Tekrar dene', // DeepL
  IS_REQUIRED: '{0} zorunludur', // DeepL
  SIGN_IN: 'Giriş Yap',
  SIGN_IN_SUBTITLE: 'EMS ısıtma sistemleri için ağ geçidi',
  SIGN_OUT: 'Çıkış', // DeepL
  USERNAME: 'Kullanıcı adı', // DeepL
  PASSWORD: 'Şifre',
  APPLICATION_SETTINGS: 'Uygulama Ayarları',
  AP_SETTINGS: 'Erişim Noktası Ayarları',
  NETWORK_SETTINGS: 'Ağ Ayarları',
  NTP_SETTINGS: 'NTP Ayarları',
  MQTT_SETTINGS: 'MQTT Ayarları',
  EMS_BUS_SETTINGS: 'EMS Hattı Ayarları',
  HELP: 'Yardım',
  LOGGED_IN: '{name} olarak oturum açıldı', // DeepL
  IDLE_LOGOUT: 'Hareketsizlik nedeniyle oturum kapatıldı', // DeepL
  IDLE_TIMEOUT: 'Hareketsizlikte oturumu kapat', // DeepL
  PLEASE_SIGNIN: 'Devam etmek için lütfen oturum açın', // DeepL
  UPLOAD_SUCCESSFUL: 'Yükleme başarıyla tamamlandı', // DeepL
  DOWNLOAD_SUCCESSFUL: 'İndirme işlemi başarılı', // DeepL
  INVALID_LOGIN: 'Yanlış kullanıcı adı veya şifre', // DeepL
  NETWORK: 'Ağ',
  SECURITY: 'Güvenlik',
  ONOFF_CAP: 'AÇIK/KAPALI',
  ONOFF: 'açık/kapalı',
  TYPE: 'Tür',
  ENTITIES: 'varlıklar',
  EXPORT: 'Dışa aktar', // DeepL
  FAVORITES: 'Favoriler',
  CLIENT_ID: 'İstemci Kimliği',
  DEVICE_ID: 'Cihaz Kimliği',
  PRODUCT_ID: 'Ürün Kimliği',
  ENTITY_ID: 'Varlık Kimliği',
  SENSOR_ID: 'Sensör Kimliği',
  TYPE_ID: 'Tür Kimliği',
  DEVICE: 'Cihaz',
  BRAND: 'Marka',
  VERSION: 'Sürüm',
  ENTITY_NAME: 'Valık Adı',
  VALUE: 'Değer',
  DEVICES: 'Cihazlar',
  SENSORS: 'Sensörler',
  AUTOMATION: 'Otomasyon',
  CONNECTIVITY: 'Bağlantı',
  MAINTENANCE: 'Bakım',
  CHANGE_VALUE: 'Değeri değiştir',
  CANCEL: 'İptal',
  REMOVE_ALL: 'Tümünü Kaldır', // DeepL
  APPLY_CHANGES: 'Değişiklikleri Uygula ({0})',
  UPDATE: 'Güncelleme', // DeepL
  REMOVE: 'Kaldır',
  RESET: 'Sıfırla',
  PROBLEM_UPDATING: 'Güncelleme sorunu', // DeepL
  PROBLEM_LOADING: 'Yükleme sorunu', // DeepL
  ANALOG_SENSORS: 'Analog Sensörler',
  SETTINGS: 'Ayarlar',
  SETTINGS_UPDATED: 'Ayarlar güncellendi',
  NAME_UPDATED: 'Ad güncellendi',
  SENSOR_UPDATED: 'Sensör güncellendi',
  ANALOG_SENSOR_UPDATED: 'Analog sensör güncellendi',
  OFFSET: 'Ofset', // DeepL
  FACTOR: 'Faktör', // DeepL
  FREQ: 'Sıklık', // DeepL
  DUTY_CYCLE: 'Çalışma döngüsü', // DeepL
  UNIT: 'UoM', // DeepL
  STARTVALUE: 'Başlangıç değeri',
  EDIT: 'Düzenle', // DeepL
  TEMP_SENSORS: 'Sıcaklık Sensörleri',
  WRITE_CMD_SENT: 'Komut gönderildi', // DeepL
  EMS_BUS_WARNING:
    'EMS veriyolu bağlantısı kesildi. Bu uyarı birkaç saniye sonra hala devam ediyorsa lütfen ayarları ve kart profilini kontrol edin', // DeepL
  CONNECTED: 'Bağlı', // DeepL
  TX_ISSUES: 'Tx sorunları - Tx modunu kontrol edin', // DeepL
  DISCONNECTED: 'Bağlantı kesildi',
  EMS_BUS_STATUS: 'EMS {0}',
  DATA_TRAFFIC: 'Veri Trafiği', // DeepL
  EMS_DEVICE: 'EMS cihazı', // DeepL
  SUCCESS: 'BAŞARILI',
  FAIL: 'YANLIŞ', // DeepL
  QUALITY: 'KALİTE',
  STATUS_NAMES: [
    'EMS Telegramlar Alındı (Rx)',
    'EMS Okuması (Tx)',
    'EMS Yazması (Tx)',
    'Sıcaklık Sensörü Okuması',
    'Analog Sensör Okuması',
    'MQTT Yayınları',
    'API Aramaları',
    'Sistem Kayıt Mesajları'
  ],
  NUM_DAYS: '{num} gün{{ler}}',
  NUM_SECONDS: '{num} saniye{{ler}}',
  NUM_HOURS: '{num} saat{{ler}}',
  NUM_MINUTES: '{num} dakika{{lar}}',
  APPLICATION: 'Uygulama',
  CUSTOMIZATIONS: 'Özelleştirme',
  APPLICATION_RESTARTING: 'EMS-ESP yeniden başlatılıyor',
  BOARD_PROFILE: 'Kart profili', // DeepL
  CUSTOM: 'Özel',
  GPIO_OF: '{0} GPIO',
  BUTTON: 'Düğme',
  TEMPERATURE: 'Sıcaklık',
  PHY_TYPE: 'Eth PHY türü', // DeepL
  DISABLED: 'devre dışı',
  TX_MODE: 'EMS Tx modu', // DeepL
  EMS_BUS: 'EMS Hattı',
  EMS_BUS_ID: 'EMS Hattı Kimliği',
  HARDWARE: 'Donanım',
  LANGUAGE_ENTITIES: 'Dil (cihaz varlıkları için)',
  HIDE_LED: "LED'i gizle", // DeepL
  ENABLE_TELNET: 'Telnet konsolunu etkinleştirin', // DeepL
  ENABLE_ANALOG: 'Analog sensörleri etkinleştirin', // DeepL
  CONVERT_FAHRENHEIT: "Sıcaklık değerlerini Fahrenheit'e dönüştürün", // DeepL
  READONLY:
    'Salt okunur modunu etkinleştirin (tüm giden EMS Tx yazma komutlarını engeller)', // DeepL
  WRITE_PROTECTION: 'EMS cihazlarını tekrarlanan ve sık yazma işlemlerinden koruyun', // DeepL
  WRITE_LIMIT: 'Dakikada maksimum yazma sayısı (0 = sınır yok)', // DeepL
  WRITE_LIMIT_REFUSE:
    'Sınırı aşan yazılar reddedilir (aksi takdirde sadece bir uyarı kaydedilir)', // DeepL
  UNDERCLOCK_CPU: 'CPU hızını düşürün', // DeepL
  REMOTE_TIMEOUT: 'Uzaktan erişim zaman aşımı', // DeepL
  REMOTE_TIMEOUT_EN:
    'Oda sıcaklığı eksik olduğunda uzaktan kumandayı devre dışı bırakın', // DeepL
  HEATINGOFF: 'Zorunlu ısıtma kapalıyken kazanı çalıştır', // DeepL
  MIN_DURATION: 'Bekleme süresi', // DeepL
  ENABLE_SHOWER_TIMER: 'Duş zamanlayıcısını etkinleştir', // DeepL
  ENABLE_SHOWER_ALERT: 'Duş uyarısını etkinleştir', // DeepL
  TRIGGER_TIME: 'Tetikleme zamanı', // DeepL
  COLD_SHOT_DURATION: 'Soğuk atış süresi', // DeepL
  FORMATTING_OPTIONS: 'Biçimlendirme Seçenekleri', // DeepL
  BOOLEAN_FORMAT_DASHBOARD: 'Boole biçimli web', // DeepL
  BOOLEAN_FORMAT_API: 'Boole biçimi API/MQTT', // DeepL
  ENUM_FORMAT: 'Enum formatı API/MQTT', // DeepL
  INDEX: 'Dizin', // DeepL
  ENABLE_PARASITE: '1-Wire parazit gücünü etkinleştirin', // DeepL
  LOG_HEX: 'EMS telgraflarını onaltılık olarak kaydedin', // DeepL
  ENABLE_SYSLOG: "Syslog'u etkinleştirin", // DeepL
  LOG_LEVEL: 'Günlük seviyesi', // DeepL
  LOG_RECORD_LEVEL: 'Kayıt seviyesi', 
  LOG_SHOW_LEVEL: 'Gösterim seviyesi', 
  MARK_INTERVAL: 'Aralık işareti', // DeepL
  SECONDS: 'saniye', // DeepL
  MINUTES: 'dakika', // DeepL
  HOURS: 'saat', // DeepL
  RESTART: 'Yeniden başlat', // DeepL
  RESTART_TEXT:
    "Değiştirilen sistem ayarlarının uygulanması için EMS-ESP'nin yeniden başlatılması gerekir", // DeepL
  RESTART_CONFIRM: "EMS-ESP'yi yeniden başlatmak istediğinizden emin misiniz?", // DeepL
  COMMAND: 'Komutlar', // DeepL
  CUSTOMIZATIONS_RESTART: 'Tüm özelleştirmeler kaldırıldı. Yeniden başlatılıyor…', // DeepL
  CUSTOMIZATIONS_FULL:
    'Seçilen varlıkların sayısı sınırı aştı. Lütfen gruplar halinde kaydedin', // DeepL
  CUSTOMIZATIONS_SAVED: 'Özelleştirmeler güncellendi', // DeepL
  CUSTOMIZATIONS_HELP_1:
    'Bir cihaz seçin ve varlıklar için seçenekleri özelleştirin', // DeepL
  CUSTOMIZATIONS_HELP_2: 'Favorilere ekle', // DeepL
  CUSTOMIZATIONS_HELP_3: 'yazma işlemini devre dışı bırak',
  CUSTOMIZATIONS_HELP_4: "MQTT ve API'dan hariç tutun", // DeepL
  CUSTOMIZATIONS_HELP_5: 'Cihazlardan gizle',
  CUSTOMIZATIONS_HELP_6: 'bellekten sil', // DeepL
  SELECT_DEVICE: 'Bir cihaz seçin', // DeepL
  MODIFIED: 'Değiştirildi', // DeepL
  RESET_SELECTED: 'Seçileni sıfırla', // DeepL
  OPTIONS: 'Seçenekler',
  NAME: 'Ad', // DeepL
  CUSTOMIZATIONS_RESET: 'Tüm özelleştirmeleri silmek istediğinizden emin misiniz?', // DeepL
  SYSTEM_INFORMATION: 'Sistem Bilgileri',
  HELP_INFORMATION_1:
    "EMS-ESP'yi nasıl yapılandıracağınızla ilgili talimatlar için çevrimiçi wiki sayfasını ziyaret edin", // DeepL
  HELP_INFORMATION_2:
    'Canlı topluluk sohbetine katılmak için Discord sunucumuza katılın', // DeepL
  HELP_INFORMATION_3: 'Bir özellik talebinde bulunmak veya bir hata bildirmek için', // DeepL
  HELP_INFORMATION_4:
    'Daha hızlı yanıt alabilmek için bir sorun bildirirken sistem bilgilerinizi ekleyin', // DeepL
  HELP_INFORMATION_5:
    'EMS-ESP gönüllüler tarafından geliştiriliyor. Ko-fi üzerinden bir bahşiş proje devamına yardımcı olur',
  UPLOAD: 'Yükle', // DeepL
  DOWNLOAD: 'İndirme',
  INSTALL: 'Yükle', // DeepL
  REINSTALL: 'Yeniden yükle', // DeepL
  REINSTALL_CONFIRM: '{0} sürümünü yeniden yüklemek istediğinizden emin misiniz?', // DeepL
  FAILED: 'başarısız',
  SYSTEM: 'Sistem',
  SYSTEM_LOG: 'Sistem Günlüğü',
  STATUS: 'Durum',
  DOWNLOAD_UPLOAD: 'İndir/Yükle', // DeepL
  CLOSE: 'Kapat',
  COMMAND_GUEST: 'Konuklar bu komutu çalıştırabilir', // DeepL
  TOKENS_RESET:
    "Bu güncelleme, erişim jetonlarını yeni bir cihaz anahtarıyla imzalar; bu nedenle mevcut API erişim jetonları artık çalışmaz. Home Assistant gibi API'yi kullanan her entegrasyon için bir API anahtarı oluşturun ve eski jeton yerine bunu kullanın.", // DeepL
  API_KEYS: 'API Anahtarları',
  API_KEYS_TEXT:
    'API anahtarları, Home Assistant gibi entegrasyonların ve komut dosyalarının API\'yi kullanmasını sağlar. Anahtarı "Authorization: Bearer <ANAHTAR>" başlığında gönderin. Okuma anahtarları, değerleri okuyabilir ve misafirlerin çalıştırabileceği komutları çalıştırabilir; Okuma ve Yazma anahtarları ise bir yöneticinin API aracılığıyla yapabileceği her şeyi yapabilir.', // DeepL
  API_KEY_ACCESS: 'Erişim',
  API_KEY_READ: 'Oku', // DeepL
  API_KEY_READ_WRITE: 'Okuma ve Yazma', // DeepL
  API_KEY_SHOW_ONCE:
    'Bu anahtarı şimdi kopyalayın ve güvenli bir yerde saklayın. Bir daha gösterilmeyecektir.', // DeepL
  CREATED: 'Oluşturuldu',
  COPY: 'Metin', // DeepL
  COPIED: 'Kopyalandı',
  USE: 'Kullanım', // DeepL
  FACTORY_RESET: 'Fabrika Ayarlarına Sıfırla', // DeepL
  SYSTEM_FACTORY_TEXT_DIALOG:
    "EMS-ESP'yi fabrika ayarlarına sıfırlamak istediğinizden emin misiniz?", // DeepL
  STABLE: 'Kararlı',
  DEVELOPMENT: 'Geliştirme',
  UPTIME: 'Sistem çalışma süresi',
  LAST_RESTART: 'Son yeniden başlatma',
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
  POWER_AND_RESET: 'Güç ve Sıfırlama', // DeepL
  FREE_MEMORY: 'Boş Bellek', // DeepL
  BUFFER_SIZE: 'Maksimum tampon boyutu', // DeepL
  COMPACT: 'Özet', // DeepL
  SUMMARY: 'Özet',
  SHOW_MORE: '{n} tane daha göster',
  SHOW_LESS: 'Daha az göster',
  COREDUMP: 'Hata Dökümü', // DeepL
  DOWNLOAD_SYSTEM_BACKUP: 'Sistem Yedeklemesi', // DeepL
  ERROR: 'Beklenmedik bir hata oluştu, lütfen tekrar deneyin', // DeepL
  TIME_SET: 'Zaman ayarı',
  MANAGE_USERS: 'Kullanıcıları Yönet', // DeepL
  USER_WARNING: 'En az bir yönetici kullanıcısı yapılandırılmış olmalıdır', // DeepL
  ADD: 'Ekle',
  TELNET_ENABLED:
    "Telnet konsolu etkindir. Telnet şifrelenmez; bu nedenle kullanmıyorsanız Uygulama Ayarları'ndan devre dışı bırakın.", // DeepL
  TOO_MANY_LOGINS:
    'Çok fazla başarısız oturum açma denemesi yapıldı, birkaç dakika sonra tekrar deneyin', // DeepL
  PASSWORD_KEEP: 'Mevcut şifreyi korumak için boş bırakın',
  SETUP_TITLE: 'Şifrelerinizi belirleyin',
  SETUP_TEXT:
    'Bu cihaz hâlâ fabrika şifrelerini kullanmaktadır. Devam etmeden önce kendi şifrenizi belirleyin.', // DeepL
  SETUP_ADMIN_PASSWORD: '{name} için yeni şifre',
  SETUP_AP_PASSWORD: 'Yeni erişim noktası şifresi',
  SETUP_AP_REQUIRED:
    'Henüz bir Wi-Fi ağı kurulmadığından, erişim noktası giriş yoludur. 8-63 karakterden oluşur ve erişim noktası bir sonraki başlatıldığında kullanılır.', // DeepL
  SETUP_AP_OPTIONAL:
    'Önerilen: 8-63 karakter; erişim noktası bir sonraki başlatıldığında kullanılır. Mevcut değeri korumak için boş bırakın.', // DeepL
  SETUP_AP_DEFAULT:
    'Erişim noktası hâlâ fabrika şifresini kullanıyor. Erişim Noktası ayarlarından kendi şifrenizi belirleyin.',
  SETUP_VIEW_USER:
    'İsteğe bağlı: Yalnızca görüntüleme yetkisine sahip bir misafir kullanıcısı ekleyin.', // DeepL
  NETWORK_CORS_ORIGIN_HELP:
    "Tarayıcıdan API'yi çağırmak için izin verilen web adresi, örneğin http://homeassistant.local:8123", // DeepL
  NETWORK_CORS_WILDCARD:
    "* ile ağınızdaki bir tarayıcıda açık olan herhangi bir web sitesi API'yi çağırabilir. Bunun yerine tam adresi girin.", // DeepL
  NETWORK_ALLOWED_HOSTS: 'İzin verilen ana bilgisayar adları',
  NETWORK_ALLOWED_HOSTS_HELP:
    'Bu cihaz, tarayıcıda EMS-ESP.fritz.box veya bir ters proxy adı gibi farklı adlarla da açılabilir. IP adresi, ana bilgisayar adı ve hostname.local her zaman çalışır.', // DeepL
  NOT_ENABLED: 'Etkin değil', // DeepL
  MQTT_ERRORS: 'MQTT hataları',
  DISCONNECT_REASON: 'Bağlantı kesilme nedeni', // DeepL
  MQTT_BASE_TOPIC: 'Temel konu',
  LAST_DISCONNECT: 'Son bağlantı kesme', // DeepL
  CONNECTED_SINCE: 'Bağlantı tarihi:', // DeepL
  ENABLE_MQTT: "MQTT'yi etkinleştirin", // DeepL
  BROKER: 'Broker', // DeepL
  BASE_TOPIC: 'Temel', // DeepL
  MQTT_FORMAT: 'Konu/içerik biçimi', // DeepL
  MQTT_NEST_1: 'Tek bir konu altında yer alan', // DeepL
  MQTT_NEST_2: 'Tek tek konular olarak', // DeepL
  MQTT_RESPONSE: 'Komut çıktısını bir `response` konusuna yayınlayın', // DeepL
  MQTT_PUBLISH_TEXT_1: 'Değişiklik olduğunda tek değerli konuları yayınlayın', // DeepL
  MQTT_PUBLISH_TEXT_2: 'Komut konularına (ioBroker) yayınlayın', // DeepL
  MQTT_PUBLISH_TEXT_3: 'MQTT keşfini etkinleştirin', // DeepL
  MQTT_PUBLISH_TEXT_4: 'Keşif konularının öneki', // DeepL
  MQTT_PUBLISH_TEXT_5: 'Keşif türü', // DeepL
  MQTT_INPUT_NUMBER_FORMAT: 'Sayı girişi biçimi', // DeepL
  MQTT_PUBLISH_INTERVALS: 'Yayın Aralıkları', // DeepL
  MQTT_INT_BOILER: 'Kazanlar ve Isı Pompaları',
  MQTT_INT_THERMOSTATS: 'Termostatlar',
  MQTT_INT_SOLAR: 'Güneş Modülleri', // DeepL
  MQTT_INT_MIXER: 'Karıştırıcı Modüller', // DeepL
  MQTT_INT_WATER: 'Su Modülleri',
  MQTT_QUEUE: 'MQTT kuyruğu', // DeepL
  DEFAULT: 'Varsayılan',
  MQTT_ENTITY_FORMAT: 'Varlık Kimliği biçimi', // DeepL
  MQTT_ENTITY_FORMAT_0: 'Tek örnek, uzun ad (v3.4)', // DeepL
  MQTT_ENTITY_FORMAT_1: 'Tek örnek, kısa ad', // DeepL
  MQTT_ENTITY_FORMAT_2: 'Birden fazla örnek, kısa ad', // DeepL
  MQTT_CLEAN_SESSION: 'Temiz oturum oluştur', // DeepL
  MQTT_RETAIN_FLAG: 'Her zaman saklama bayrağını ayarlayın', // DeepL
  MQTT_COMMANDS: 'MQTT üzerinden alınan komutlar',
  MQTT_COMMANDS_0: 'Kapalı, sadece değerleri okur', // DeepL
  MQTT_COMMANDS_1: 'Değerleri değiştirin ve komutları çalıştırın', // DeepL
  MQTT_COMMANDS_2: 'Her şey, sistem komutları da dahil', // DeepL
  INACTIVE: 'Etkin değil', // DeepL
  ACTIVE: 'Etkin', // DeepL
  UNKNOWN: 'Bilinmiyor', // DeepL
  SET_TIME: 'Zamanı Ayarla',
  SET_TIME_TEXT: 'Zamanı ayarlamak için aşağıya yerel tarih ve saati girin', // DeepL
  LOCAL_TIME: 'Yerel saat', // DeepL
  UTC_TIME: 'UTC saati',
  ENABLE_NTP: "NTP'yi etkinleştirin", // DeepL
  NTP_SERVER: 'NTP sunucusu', // DeepL
  TIME_ZONE: 'Saat dilimi',
  ACCESS_POINT: 'Erişim Noktası',
  AP_PROVIDE: 'Erişim Noktasını Etkinleştir', // DeepL
  AP_PROVIDE_TEXT_2: 'Ağ bağlantısı bulunamadığında',
  AP_PROVIDE_TEXT_3: 'Asla', // DeepL
  AP_PREFERRED_CHANNEL: 'Tercih edilen kanal',
  AP_HIDE_SSID: "SSID'yi gizle", // DeepL
  AP_CLIENTS: 'AP istemcileri', // DeepL
  AP_MAX_CLIENTS: 'Maksimum istemci sayısı', // DeepL
  AP_LOCAL_IP: 'Yerel IP',
  IDLE: 'Bekleme', // DeepL
  SCAN_AGAIN: 'Tekrar tarayın', // DeepL
  NETWORK_NO_WIFI: 'Wi-Fi ağı bulunamadı', // DeepL
  NETWORK_BLANK_BSSID: "Yalnızca SSID'yi kullanmak için boş bırakın", // DeepL
  TX_POWER: 'Gönderim gücü', // DeepL
  HOSTNAME: 'Ana bilgisayar adı', // DeepL
  NETWORK_DISABLE_SLEEP: 'Wi-Fi uyku modunu devre dışı bırakın', // DeepL
  NETWORK_LOW_BAND: 'Daha düşük Wi-Fi bant genişliği kullanın', // DeepL
  NETWORK_USE_DNS: 'mDNS hizmetini etkinleştirin', // DeepL
  NETWORK_ENABLE_CORS: "CORS'u etkinleştirin", // DeepL
  NETWORK_CORS_ORIGIN: 'CORS kaynağı',
  NETWORK_FIXED_IP: 'Sabit IP adresi kullanın', // DeepL
  NETWORK_GATEWAY: 'Ağ Geçidi', // DeepL
  NETWORK_SUBNET: 'Alt ağ maskesi', // DeepL
  NETWORK_DNS: 'DNS Sunucuları',
  ADDRESS_OF: '{0} adresi', // DeepL
  ADMINISTRATOR: 'Yönetici',
  GUEST: 'Misafir',
  NEW: 'Yeni',
  NEW_ENTITY_NAME: 'Yeni varlık adı',
  MIN: 'min',
  MAX: 'max', // DeepL
  BLOCK_NAVIGATE_1: 'Kaydedilmemiş değişiklikleriniz var', // DeepL
  BLOCK_NAVIGATE_2:
    'Başka bir sayfaya geçerseniz, kaydedilmemiş değişiklikleriniz kaybolacaktır. Bu sayfadan ayrılmak istediğinizden emin misiniz?', // DeepL
  UPLOAD_ABORTED: 'Yükleme iptal edildi',
  BLOCK_BUSY_1: 'Halen devam ediyor', // DeepL
  BLOCK_BUSY_2:
    'Bu sayfadan şimdi çıkarsanız işlem durdurulur. Çıkmak istediğinizden emin misiniz?', // DeepL
  DISCARD: 'Sil', // DeepL
  COMMANDS_UPDATED: 'Komutlar güncellendi',
  V_REQUIRED: 'Zorunlu', // DeepL
  V_BETWEEN: '{min} ile {max} arasında olmalıdır', // DeepL
  V_MAX_CHARS: '{max} karakter veya daha az olmalıdır', // DeepL
  V_CHARS: '{min}–{max} karakter arasında olmalıdır', // DeepL
  V_IN_USE: 'Halihazırda kullanımda', // DeepL
  V_IP: 'Bir IP adresi olmalıdır', // DeepL
  V_HOSTNAME: 'Geçerli bir ana bilgisayar adı olmalıdır', // DeepL
  V_IP_OR_HOSTNAME: 'Bir IP adresi veya ana bilgisayar adı olmalıdır', // DeepL
  V_NAME: '{max} karakterden fazla olmamalıdır: harfler, rakamlar veya _', // DeepL
  V_USERNAME: '{max} karakterden fazla olmamalıdır: harfler, rakamlar, _ veya .', // DeepL
  V_DAY: 'En az bir gün seçin',
  V_HEX: 'Onaltılık sayı olmalıdır', // DeepL
  V_FINGERPRINT: 'SHA-1 parmak izi (40 onaltılık basamak) olmalıdır', // DeepL
  V_EXAMPLE: '{example} gibi görünmelidir', // DeepL
  V_NOT_DEFAULT: 'Farklı bir şifre seçin',
  V_NO_JSON: 'Web istekleri burada kullanılamaz', 
  ZERO_DISABLES: '0, cihazı kapatır', // DeepL
  MINUS_ONE_DISABLES: '-1, cihazı kapatır', // DeepL
  LED_TYPE: 'LED türü',
  PHY_POWER: 'PHY gücü', // DeepL
  PHY_CLOCK: 'PHY saati',
  AUTO: 'Otomatik',
  PORT: 'Port',
  TIMEOUT: 'Zaman aşımı',
  HOST: 'Ana Bilgisayar', // DeepL
  SMTP_SERVER: 'SMTP sunucusu',
  KEEP_ALIVE: 'Bağlantıyı canlı tutun', // DeepL
  MQTT_REFRESH: "MQTT'yi yenile",
  MQTT_REFRESHED: 'MQTT güncellendi', // DeepL
  MQTT_R_USER: 'Kullanıcı tarafından bağlantısı kesildi', // DeepL
  MQTT_R_TCP: 'TCP bağlantısı kapatıldı', // DeepL
  MQTT_R_PROTOCOL: 'Protokol sürümü kabul edilmedi',
  MQTT_R_ID: 'Müşteri Kimliği reddedildi', // DeepL
  MQTT_R_SERVER: 'Sunucu kullanılamıyor',
  MQTT_R_CREDENTIALS: 'Yanlış biçimlendirilmiş kimlik bilgileri', // DeepL
  MQTT_R_AUTH: 'Yetki yok', // DeepL
  MQTT_R_FINGERPRINT: 'TLS parmak izi eşleşmiyor',
  GPIO_INVALID: 'Geçersiz GPIO ayarları',
  CONNECTED_VIA: '{0} üzerinden bağlanıyor', // DeepL
  NETWORK_NOT_FOUND: 'Ağ bulunamadı',
  CONNECTION_FAILED: 'Bağlantı başarısız',
  CONNECTION_LOST: 'Bağlantı kesildi', // DeepL
  AP_LINGERING: 'Boşta kalana kadar bekleme', // DeepL
  NONE: 'Yok',
  LOG_NO_CONNECTION: 'Günlük hizmetiyle bağlantı yok', // DeepL
  CHECK_SYSTEM_LOG: 'Olası nedenleri belirlemek için sistem günlüğünü kontrol edin', // DeepL
  VALUE_TYPE: 'Değer türü',
  DEFAULT_VALUE: 'Varsayılan değer',
  DEFAULT_NAME: 'Varsayılan ad',
  ALWAYS_OFF: 'Her zaman kapalı',
  ALWAYS_ON: 'Her zaman açık',
  NO_DATA:
    'Henüz Favorilere eklenmiş varlık yok. Bunları {customizations} içinde işaretleyin veya {devices} içindeki tüm varlıkları görüntüleyin.', // DeepL
  STAY: 'Devam', // DeepL
  LEAVE: 'Bırakın', // DeepL
  MENU: 'Menü',
  MORE: 'Daha fazla',
  SHOW_PASSWORD: 'Şifreyi göster',
  STATUS_RUNNING: 'EMS-ESP çalışıyor',
  NUM_ERRORS: '{num} hata',
  NUM_WARNINGS: '{num} uyarı',
  HEAP: 'Yığın', // DeepL
  METER_USED: '{used} / {total} {unit} kullanıldı', // DeepL
  MAX_BLOCK: "{num} KB'lik maksimum blok", // DeepL
  MAX_BLOCK_HELP:
    "Maksimum blok, tek seferde ayrılabilen en büyük yığın parçasıdır. 40 KB'nin altında kalınmazsa web arayüzü ve MQTT çalışmayabilir.", // DeepL
  FLASH_CHIP: 'Flash yongası', // DeepL
  FILE_SYSTEM: 'Dosya sistemi',
  DETAILS: 'Ayrıntılar',
  RECONNECTS: 'Yeniden bağlanır', // DeepL
  CONNECTS: 'Bağlantılar',
  ACTIVITY_HELP:
    'Birkaç Rx hatası normaldir. Çok sayıda Tx hatası genellikle kazanınız için yanlış Tx modunun kullanıldığı anlamına gelir.', // DeepL
  PAUSE: 'Duraklat',
  RESUME: 'Özet', // DeepL
  LOG_PAUSED: 'Duraklatıldı, yeni satırlar ertelendi: {num}', // DeepL
  CLEAR: 'Temizle',
  FILTER_LINES: 'Satırları filtrele',
  SCHEDULER: 'Zamanlayıcı',
  SCHEDULER_HELP_1:
    'Aşağıya zamanlanmış olaylar ekleyerek komutları otomatikleştirin', // DeepL
  SCHEDULER_HELP_2: 'başlangıçta',
  SCHEDULE: 'Zamanlama',
  TIME: 'Zaman',
  TIMER: 'Zamanlayıcı',
  ONCHANGE: 'Değişiklik durumunda', // DeepL
  CONDITION: 'Koşul', // DeepL
  SCHEDULE_UPDATED: 'Zaman çizelgesi güncellendi', // DeepL
  CUSTOM_ENTITIES: 'Özel Varlıklar',
  ENTITIES_HELP_1:
    'Özel EMS varlıklarını veya dinamik kullanıcı değişkenlerini tanımlayın', // DeepL
  ENTITIES_UPDATED: 'Güncellenen varlıklar', // DeepL
  WRITEABLE: 'Yazılabilir',
  SHOWING: 'Gösteriliyor', // DeepL
  SEARCH: 'Arama', // DeepL
  CERT: 'CA sertifikası (PEM)',
  ENABLE_TLS: "TLS'yi etkinleştirin", // DeepL
  TLS_CHECK: 'Aracıyı şu adresle kontrol edin:', // DeepL
  TLS_CHECK_CA: 'CA sertifikası',
  TLS_CHECK_FINGERPRINT: 'Sertifika parmak izi (SHA-1)',
  TLS_CHECK_NONE: 'Yok, işaretlenmemiş', // DeepL
  TLS_NOT_CHECKED:
    'Bağlantı şifrelenmiştir, ancak aracı kontrol edilmez; bu nedenle ağdaki başka bir cihaz, aracı gibi davranabilir.', // DeepL
  TLS_CA_NEEDS_TIME:
    'Sertifika tarih denetimleri için doğru cihaz saati gerekir - NTP’yi etkinleştirin veya saati elle ayarlayın', // DeepL
  ON: 'On',
  OFF: 'Kapalı', // DeepL
  POLARITY: 'Polarite', // DeepL
  ACTIVEHIGH: 'Aktif yüksek', // DeepL
  ACTIVELOW: 'Aktif düşük', // DeepL
  UNCHANGED: 'Değiştirilmedi',
  SECURITY_1: 'Kullanıcı ekleyin veya kaldırın', // DeepL
  DOWNLOAD_UPLOAD_1: 'Ayarları indirme ve yükleme', // DeepL
  MODULES: 'Modül',
  MODULES_1: 'Harici modülleri etkinleştirin veya devre dışı bırakın',
  NETWORK_DESC: 'Wi-Fi, Ethernet ve ana bilgisayar adı',
  AP_DESC: 'Kurulum ve yedek erişim için dahili erişim noktası',
  MQTT_DESC: 'Broker, konular ve keşif',
  APPLICATION_DESC: 'EMS hattı, kart, sensörler ve biçimlendirme',
  NTP_DESC: 'Zaman sunucusu ve saat dilimi',
  FIRMWARE_DESC: 'Sürüm, güncellemeler ve kurtarma',
  MODULES_UPDATED: 'Modüller güncellendi', // DeepL
  MODULES_NONE: 'Harici modül algılanmadı', // DeepL
  RENAME: 'Yeniden adlandırın', // DeepL
  ENABLE_MODBUS: "Modbus'u etkinleştirin", // DeepL
  VIEW_LOG: 'Sorunları teşhis etmek için günlüğü görüntüleyin', // DeepL
  SERVICES: 'Hizmetler',
  ALLVALUES: 'Tüm değerler', // DeepL
  WAIT_FIRMWARE: 'Yazılım yükleniyor ve kuruluyor', // DeepL
  INSTALL_VERSION: 'Bu işlem {0} sürümünü yükleyecek',
  UPDATE_AVAILABLE: 'güncelleme mevcut', // DeepL
  LATEST_VERSION: 'En son aygıt yazılımı sürümünü kullanıyorsunuz ({0})',
  PLEASE_WAIT: 'Lütfen bekleyin',
  RESTARTING_PRE: 'Başlatma', // DeepL
  RESTARTING_POST: 'Hazırlık', // DeepL
  AUTO_SCROLL: 'Otomatik Kaydırma', // DeepL
  DASHBOARD: 'Kontrol Paneli',
  DEVELOPER_MODE: 'Geliştirici modu', // DeepL
  DISABLE_RESET: 'Fabrika ayarlarına sıfırlama özelliğini devre dışı bırakın', // DeepL
  AUTO_FW_CHECK: 'Firmware güncellemelerini otomatik olarak kontrol edin', // DeepL
  BYTES: 'Bayt',
  BITMASK: 'Bit maskesi', // DeepL
  DUPLICATE: 'Yinelenen', // DeepL
  DASHBOARD_1:
    'Favoriler olarak işaretlenmiş tüm aktif EMS varlıkları aşağıda gösterilir; buna ek olarak tüm özel varlıklar, zamanlamalar ve harici Sensörler de listelenir.', // DeepL
  NO_GPIO: 'Kullanılabilir GPIO bulunamadı',
  PLATFORM: 'Platform', // DeepL
  RELEASE_TYPE: 'Sürüm Türü', // DeepL
  FIRMWARE_VERSION_INFO: 'Firmware Sürümü Bilgileri', // DeepL
  USER_PROFILE: 'Kullanıcı Profili',
  ONLINE_HELP: 'çevrimiçi yardım', // DeepL
  UPGRADE_IMPORTANT_MESSAGES: 'Önemli Güncelleme Mesajları', // DeepL
  UPGRADE_IMPORTANT_MESSAGES_2:
    'Yeni bir ana sürüme yükseltme yapıyorsunuz. Öncelikle sistem yedeği almanız tavsiye edilir. Ayrıca, önemli değişiklikler olup olmadığını öğrenmek için çevrimiçi yardıma bakın.', // DeepL
  UPGRADE_IMPORTANT_MESSAGES_3:
    '3.10 sürümünde önemli güvenlik değişiklikleri bulunmaktadır. Öncelikle sistem yedeği alın: yükseltme işleminden sonra şifreler karma olarak saklanır ve eski sürümler bunları okuyamaz; bu nedenle geri dönmek için bu yedeğe ihtiyaç duyulur. Artık her API çağrısı için bir API anahtarı gereklidir; dolayısıyla Home Assistant gibi entegrasyonların güncellenmesi gerekir. Devam etmeden önce çevrimiçi yardım bölümündeki önemli değişiklikleri okuyun.', // DeepL
  WARNING_SYSTEM_BACKUP:
    'Bu işlem, sistem yapılandırmanızın ve ayarlarınızın tam bir yedeğini oluşturur. Aşağıda belirtmediğiniz sürece şifreler ve anahtarlar yedeğe dahil edilmez; yedeği geri yüklediğinizde cihazda zaten bulunan şifreler korunur. Komutlar her zaman yedeğe dahil edilir ve kimlik bilgilerini içerebilir, bu nedenle paylaşırken dikkatli olun. Devam etmek istiyor musunuz?', // DeepL
  BACKUP_INCLUDE_SECRETS:
    'Şifreleri ve anahtarları (yeni bir cihaza geri yüklemek için gerekli olan) ekleyin.', // DeepL
  TEST_EMAIL_SUCCESSFUL: 'Test e-postası gönderildi', // DeepL
  SYSTEM_NAME: 'Sistem adı', // DeepL
  COMMANDS: 'Komutlar',
  COMMANDS_HELP_1:
    'Aşağıda yeniden kullanılabilir, adlandırılmış komutları tanımlayın. Bunlar konsoldan, API/MQTT üzerinden çalıştırılabilir veya Zamanlayıcı tarafından referans alınabilir.', // DeepL
  COMMAND_EXECUTED: 'Komut yürütüldü', // DeepL
  PROFILES: 'Profiller', // DeepL
  PROFILE: 'Profil', // DeepL
  PROFILES_HELP_1:
    'Aşağıda adlı ayar paketleri tanımlayın. Zamanlayıcı bir profili bir seferde uygulayabilir; her adım bir değer içeren komuttur', // DeepL
  PROFILES_UPDATED: 'Profiller güncellendi', // DeepL
  PROFILE_EXECUTED: 'Profil yürütüldü', // DeepL
  PROFILE_GUEST: 'Misafirler bu profili çalıştırabilir', // DeepL
  PROFILE_NONE: 'Profil bulunamadı', // DeepL
  PROFILE_STEPS: 'Adımlar', // DeepL
  PROFILE_STEP_N: 'Adım {num}', // DeepL
  ADD_PROFILE: 'Profil ekle', // DeepL
  EDIT_PROFILE: 'Profili düzenle', // DeepL
  ADD_STEP: 'Adım ekle', // DeepL
  MOVE_UP: 'Yukarı taşı', // DeepL
  MOVE_DOWN: 'Aşağı taşı', // DeepL
  TARGET: 'Hedef', // DeepL
  SCHEDULER_NO_PROFILES: 'Önce Profiller sayfasına bir profil ekleyin', // DeepL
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
  ALERT_EMAIL_DISABLED: "Önce Uygulama Ayarları'nda e-postayı etkinleştirin", // DeepL
  ALERT_MQTT_DISABLED: "Önce MQTT Ayarları'nda MQTT'yi etkinleştirin", // DeepL
  ALERT_WEBHOOK_DISABLED: "Önce yukarıdaki webhook'u etkinleştirin", // DeepL
  ALERT_ENTITY_HELP: 'Bir varlık veya boiler/flowtemp - boiler/rettemp gibi bir hesaplama', // DeepL
  ALERT_THRESHOLD_HELP: 'Bir sayı, metin veya boiler/rettemp + 20 gibi bir hesaplama', // DeepL
  CHANNEL_EMAIL: 'Email', // DeepL
  CHANNEL_MQTT: 'MQTT message', // DeepL
  CHANNEL_WEBHOOK: 'Webhook', // DeepL
  MESSAGE_TRIG: 'Triggered message (optional)', // DeepL
  MESSAGE_REST: 'Restored message (optional)', // DeepL
  WEBHOOK: 'Webhook', // DeepL
  WEBHOOK_HELP: 'Shared URL used by alerts that enable the webhook channel', // DeepL
  WEBHOOK_URL: 'Webhook URL', // DeepL
  ENABLE_WEBHOOK: 'Enable Webhook', // DeepL
  WEBHOOK_SERVICE: 'Servis', // DeepL
  WEBHOOK_GENERIC: 'Genel', // DeepL
  WEBHOOK_GENERIC_HELP: 'Uyarıyı JSON olarak kendi URL\'nize gönderir, ör. Home Assistant veya Node-RED', // DeepL
  WEBHOOK_NTFY_HELP: 'ntfy.sh veya kendi ntfy sunucunuz üzerinden anlık bildirimler. ntfy uygulamasında aynı konuya abone olun', // DeepL
  WEBHOOK_PUSHOVER_HELP: 'pushover.net üzerinde bir uygulama oluşturun ve API anahtarını ile kullanıcı anahtarınızı girin', // DeepL
  WEBHOOK_TELEGRAM_HELP: '@BotFather ile bir bot oluşturun, ona bir mesaj gönderin ve bot tokenini ile sohbet kimliğinizi girin', // DeepL
  WEBHOOK_TOPIC_URL: 'Konu URL\'si', // DeepL
  WEBHOOK_ACCESS_TOKEN: 'Erişim anahtarı (isteğe bağlı)', // DeepL
  WEBHOOK_APP_TOKEN: 'API anahtarı', // DeepL
  WEBHOOK_USER_KEY: 'Kullanıcı anahtarı', // DeepL
  WEBHOOK_BOT_TOKEN: 'Bot tokeni', // DeepL
  WEBHOOK_CHAT_ID: 'Sohbet kimliği', // DeepL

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
  RUN: 'Çalıştır', // DeepL
  INTERNET_CONNECTION_CHECK: 'Çevrimiçi olarak mevcut sürümleri kontrol etme', // DeepL
  UPLOAD_BACKUP_TEXT:
    'Seçmek için tıklayın veya bir yedekleme dosyasını (.json) buraya bırakın', // DeepL
  UPLOAD_FIRMWARE_TEXT:
    'Seçmek için tıklayın veya bir firmware .bin/.md5 dosyasını buraya bırakın', // DeepL
  UPLOAD_MD5_RECEIVED:
    'Özet alındı, şimdi .bin formatındaki donanım yazılımı dosyasını yükleyin', // DeepL
  UPLOAD_MD5_MATCHED: 'MD5 eşleşmeleri, donanım yazılımı yükleniyor…', // DeepL
  UPLOAD_NOT_OFFICIAL:
    'Bu, resmi bir EMS-ESP sürümü değildir. Yalnızca güvendiğiniz donanım yazılımını yükleyin', // DeepL
  UPLOAD_NOT_OFFICIAL_HELP: 'Resmi ve özel sürümler hakkında',
  UPLOAD_INSTALL_ANYWAY: 'Yine de yükleyin', // DeepL
  OFFICIAL_BUILD: 'Resmi Sürüm',
  CUSTOM_BUILD: 'Özel Yapılandırma', // DeepL
  USING_CUSTOM_FIRMWARE: 'Özel yapım bir firmware kullanıyorsunuz', // DeepL
  PASSWORD_CONFIRM_TITLE: 'Şifrenizi tekrar girin',
  PASSWORD_CONFIRM_TEXT:
    'Güvenliğiniz için, bu değişikliği yapmadan önce şifrenizi girin. 5 dakika boyunca tekrar şifre sorulmayacaktır.', // DeepL
  PASSWORD_CONFIRM_BUTTON: 'Onayla',
  PASSWORD_WRONG: 'Yanlış şifre',
  PASSWORD_NOT_CONFIRMED: 'İşlem iptal edildi, şifre girilmedi', // DeepL
  RECOVERY_APP: 'Kurtarma Uygulaması',
  RECOVERY_NOT_INSTALLED: 'Yüklenmemiş', // DeepL
  RECOVERY_INSTALLED: 'Kurtarma yazılımı yüklendi', // DeepL
  RESTART_INTO_RECOVERY: 'Kurtarma Modunda Yeniden Başlat Uygulaması', // DeepL
  RECOVERY_NOT_FOUND: 'Recovery App çevrimiçi olarak bulunamadı', // DeepL
  RECOVERY_START_FAILED:
    'Recovery Uygulaması başlatılamıyor; uygulama güncel olmayabilir veya bozulmuş olabilir. Önce en son sürümü yükleyin', // DeepL
  PARTITION_START_FAILED:
    'Bu donanım yazılımı başlatılamıyor, hasar görmüş olabilir', // DeepL
  INSTALLED_VERSIONS: 'Yüklü Sürümler', // DeepL
  EMSESP_APP: 'EMS-ESP Uygulaması',
  EMSESP_FIRMWARE: 'EMS-ESP Firmware',
  NO_UPDATES_AVAILABLE: 'güncelleme yok',
  SWITCH_TO_DEV: "dev {0}'e geçin", // DeepL
  SWITCH_TO_STABLE: '{0} numaralı kararlı sürüme geçin', // DeepL
  SAVE: 'Kaydet',
  NEEDS_RESTART: 'yeniden başlatılması gerekiyor', // DeepL
  CHANGED_SETTINGS: '{num} değiştirilmiş ayar',
  SAVED_RESTART:
    "Kaydedildi. Yeni ayarları kullanmak için EMS-ESP'yi yeniden başlatın.",
  RESTART_NOW: 'Şimdi yeniden başlat',
  COPY_FAILED: 'Kopyalanamadı, metni seçip kendiniz kopyalayın',
  DOCUMENTATION: 'Belgeler',
  COMMUNITY_CHAT: 'Topluluk sohbeti',
  REPORT_ISSUE: 'Bir hata bildirin veya bir özellik talebinde bulunun', // DeepL
  SUPPORT_PROJECT: 'Projeyi destekleyin',
  GET_HELP: 'Yardım Alın', // DeepL
  REPORT_PROBLEM: 'Bir Sorun Bildirin', // DeepL
  REPORT_STEP_1: 'Sistem bilgilerini indirin',
  REPORT_STEP_1_TEXT:
    'sürüm, anakart, EMS veriyolu durumu, bağlı cihazlar ve ayarlar (şifreler hariç)', // DeepL
  REPORT_STEP_2: 'Son günlüğü kaydet', // DeepL
  REPORT_STEP_2_TEXT:
    'Sorun bir cihazla ilgiliyse, önce günlük düzeyini TRACE olarak ayarlayın', // DeepL
  REPORT_STEP_3: "Bir sorun bildir veya Discord'da soru sor", // DeepL
  REPORT_STEP_3_TEXT:
    'Her iki dosyayı da ekleyin veya aşağıdaki kısa özeti bir sohbet penceresine yapıştırın', // DeepL
  NEW_ISSUE: 'Yeni sorun', // DeepL
  SHORT_SUMMARY: 'Kısa özet',
  LICENSE_TEXT: 'LGPL-3.0 lisansı altında açık kaynak kodlu', // DeepL
  ADMIN_ACCESS_TEXT: "ayarlar, cihazlar ve API'ye tam erişim", // DeepL
  GUEST_ACCESS_TEXT:
    'değerleri görüntüleyebilir ve misafirlerin çalıştırabileceği komutları çalıştırabilir', // DeepL
  LANGUAGE_BROWSER_ONLY: 'Bu değişiklik yalnızca bu tarayıcıyı etkiler', // DeepL
  LANGUAGE_ENTITIES_HINT:
    "MQTT ve API'daki cihaz varlık adları için dil, şu dosyada ayarlanır:", // DeepL
  ADMINISTRATION: 'Yönetim',
  API_KEYS_SHORT: 'Home Assistant için tuşlar ve komut dosyaları', // DeepL
  ADDRESSES: 'Adresler',
  SEARCH_SETTINGS: 'Arama ayarları', // DeepL
  NO_SETTINGS_MATCH: 'Aramanızla eşleşen ayar bulunamadı', // DeepL
  GENERAL: 'Genel',
  BOARD: 'Kart',
  ADVANCED: 'Gelişmiş',
  EMS_BUS_DESC: 'EMS-ESP, ısıtma sisteminizle nasıl iletişim kurar?', // DeepL
  BOARD_DESC:
    'Pimler, kart profilinden alınır. Bunları kendiniz ayarlamak için Geliştirici modunu etkinleştirin ve "Özel" seçeneğini seçin.', // DeepL
  FORMAT_DESC:
    'Değerlerin web kullanıcı arayüzünde ve MQTT/API yüklerinde nasıl göründüğü.', // DeepL
  BOARD_PINS: 'Profilden alınan pimler', // DeepL
  ENABLE_EMAIL: 'E-posta bildirimlerini etkinleştirin', // DeepL
  SEND_TEST_EMAIL: 'Test e-postası gönder',
  EMAIL_FROM: 'Kaynak:', // DeepL
  EMAIL_TO: '-', // DeepL
  EMAIL_SUBJECT: 'Konu',
  WIFI_SCAN: 'Wi-Fi Taraması', // DeepL
  SCAN: 'Tara',
  NETWORKS_NEARBY: 'Yakındaki Ağlar', // DeepL
  SIGNAL: 'Sinyal',
  CHANNEL: 'Kanal',
  WIFI_OPEN: 'açık',
  WIFI_SAVED: 'kaydedildi', // DeepL
  NETWORK_ETHERNET_INFO:
    'Şu anda Ethernet üzerinden bağlanıyor ({ip}). Wi-Fi yalnızca kablosuz bağlantı için kullanılır.', // DeepL
  HOSTNAME_ACCESS: 'Ana Bilgisayar Adı ve Erişim', // DeepL
  IP_ADDRESS: 'IP Adresi',
  NETWORK_ETH_10MBIT: '10 Mbit yarı çift yönlü zorla', // DeepL
  NETWORK_ETH_10MBIT_HELP: 'sadece sorunlu anahtarlar veya uzun kablolar için', // DeepL
  NETWORK_DISABLE_SLEEP_HELP: 'daha güvenilirdir, biraz daha fazla enerji tüketir', // DeepL
  NETWORK_MDNS_HELP: 'mDNS ile {host}.local şeklinde erişin', // DeepL
  NETWORK_FIXED_IP_HELP: 'aksi takdirde DHCP kullanılır', // DeepL
  NETWORK_CORS_HELP: "yalnızca başka bir web sayfası API'yi çağırdığında gereklidir", // DeepL
  NTP_TIME_ON_DEVICE: "EMS-ESP'de geçirilen süre", // DeepL
  NTP_TIME_SERVER: 'Zaman Sunucusu', // DeepL
  NTP_THERMOSTAT_CLOCK: 'Termostat Saati', // DeepL
  NTP_THERMOSTAT_SYNC: 'Termostat saatini ayarlayın', // DeepL
  NTP_THERMOSTAT_SYNC_HELP: 'EMS termostatında tarih ve saati ayarlar', // DeepL
  NTP_THERMOSTAT_SYNC_1: 'Açık, EMS-ESP saat dilimi',
  NTP_THERMOSTAT_SYNC_2: 'Açık, kendi saat dilimi',
  NTP_THERMOSTAT_TZ: 'Termostat saat dilimi',
  MQTT_PREVIEW: 'Neler yayınlanır?', // DeepL
  MQTT_PREVIEW_CMD: 'komut olarak kabul edilir',
  MQTT_PREVIEW_RESPONSE: 'komutların çıktısı',
  MQTT_BEHAVIOUR: 'Davranış',
  MQTT_TOPICS: 'Konular ve Yükler', // DeepL
  MQTT_DISCOVERY: 'Keşif',
  MQTT_INTERVALS_HELP:
    'Yayınlar arasındaki saniye aralığı, 0 = her değişiklikte yayınla.', // DeepL
  MQTT_SINGLE_NO_DISCOVERY: 'keşif özelliği ile kullanılamaz', // DeepL
  MQTT_DISCOVERY_NO_SINGLE: 'tek değerli konularla kullanılamaz', // DeepL
  MQTT_DISCOVERY_HELP:
    "Home Assistant veya Domoticz'de varlıklar otomatik olarak oluşturulur", // DeepL
  MQTT_ENTITY_FORMAT_WARN:
    "Bunu değiştirmek, Home Assistant'taki tüm varlıkların adını değiştirir", // DeepL
  USERS: 'Kullanıcılar',
  USERS_TEXT:
    'Yöneticiler her şeyi değiştirebilir. Misafirler ise sadece görüntüleyebilir ve misafirler için işaretlenmiş komutları çalıştırabilir.', // DeepL
  ADD_USER: 'Kullanıcı ekle',
  EDIT_USER: 'Kullanıcıyı düzenle',
  ROLE: 'Görev', // DeepL
  ROLE_ADMIN: 'admin', // DeepL
  ROLE_GUEST: 'misafir',
  ADMIN: 'Yönetici',
  YOU: 'siz',
  NEW_PASSWORD: 'Yeni şifre', // DeepL
  UNSAVED_CHANGES: '{num} kaydedilmemiş değişiklik',
  CREATE_KEY: 'Anahtar Oluştur', // DeepL
  NEW_API_KEY: 'Yeni API Anahtarı',
  NO_API_KEYS: 'Henüz API anahtarı yok',
  API_KEYS_LIMIT: 'En fazla {num} tuşunuz olabilir.', // DeepL
  REVOKE: 'İptal et',
  REVOKE_KEY: 'API Anahtarını İptal Et',
  REVOKE_KEY_TEXT: '"{name}" ifadesini içeren her şey anında çalışmaz hale gelir.', // DeepL
  MODULES_TEXT:
    'Bu donanım yazılımına entegre edilmiş isteğe bağlı özellikler. Bunları buradan etkinleştirebilir veya devre dışı bırakabilirsiniz.', // DeepL
  BY_AUTHOR: '{name} tarafından', // DeepL
  LICENSE_KEY: 'Lisans anahtarı',
  MODULE_ACTIVATED: 'etkinleştirildi',
  MODULE_PENDING: 'etkinleştirilmeyi bekliyor', // DeepL
  ENABLED: 'Etkin',
  UNDO: 'Geri al',
  FW_UPDATES: 'Güncellemeler',
  FW_VERSION_AVAILABLE: '{version} sürümü mevcuttur', // DeepL
  FW_RELEASE_NOTES: 'Sürüm notları',
  FW_UPDATES_OFFLINE:
    "Yeni sürümler için çevrimiçi kontrol yapılamadı. EMS-ESP'nin bunun için internet bağlantısına ihtiyacı vardır.", // DeepL
  FW_RESTART_RESET: 'Yeniden Başlatma ve Sıfırlama',
  FW_RECOVERY_TEXT:
    'Kurtarma Uygulamasına yeniden başlatmak ister misiniz? Uygulama, ağınıza bağlanır ve ayrıca kendi Erişim Noktasını başlatır; buradan yazılım güncellemesini yükleyebilirsiniz.', // DeepL
  FW_SIZE: 'Boyut',
  FW_INSTALL_DATE: 'Yüklendiği yer', // DeepL
  UPLOAD_FAILED: 'Yükleme başarısız',
  FW_UPLOAD_FAILED:
    'Yükleme başarısız: yanlış dosya türü veya başka bir kart için yazılmış donanım yazılımı', // DeepL
  FILE_TYPE_INVALID: 'Bu dosya türü desteklenmiyor, bir {types} dosyası seçin',
  WHO_CAN_RUN: 'Kimler çalıştırabilir', // DeepL
  CMD_NONE: 'Komutlar bulunamadı', // DeepL
  CMD_NONE_MATCH: 'Aramanızla eşleşen komut bulunamadı', // DeepL
  SCHEDULE_NONE: 'Zaman çizelgesi bulunamadı', // DeepL
  SCHEDULE_NONE_MATCH: 'Aramanızla eşleşen hiçbir zamanlayıcı bulunamadı', // DeepL
  CE_NONE: 'Hiçbir varlık bulunamadı', // DeepL
  CE_ALL: 'Tümü',
  CE_STORAGE: 'Depolama',
  CE_SOURCE: 'Kaynak',
  CE_EMS_SOURCE: 'cihaz {device} · telgraf {type} · ofset {offset}', // DeepL
  CE_RAM_TEXT: 'yeniden başlatılana kadar korunur', // DeepL
  CE_NVS_TEXT: 'yeniden başlatmalarda korunur', // DeepL
  CE_EXCLUDED: "API/MQTT'de yer almaz", // DeepL
  SEARCH_SENSORS: "Ad, kimlik numarası veya GPIO'ya göre arama yapın", // DeepL
  NO_SENSORS: 'Sensör bulunamadı',
  NO_SENSORS_MATCH: 'Aramanızla eşleşen sensör bulunamadı', // DeepL
  SENSORS_HELP_1: 'Bu cihaza bağlı sıcaklık problarını ve analog sensörleri yönetin', // DeepL
  TEMP_SENSORS_HELP:
    'Otomatik olarak bulunur. Bir sensöre tıklayarak adını değiştirebilir veya ofset ayarlayabilirsiniz', // DeepL
  FREE_GPIOS: "Boş GPIO'lar",
  SYSTEM_SENSOR: 'Sistem sensörü',
  MASK_FAVORITE: 'Favoriler', // DeepL
  MASK_READONLY: 'Engelli için yazın', // DeepL
  MASK_NO_API: 'MQTT/API yok',
  MASK_HIDDEN: 'Gizli',
  MASK_REMOVED: 'Kaldırıldı',
  FILTER_ALL: 'Tümü',
  NUM_SELECTED: 'Seçili: {num}',
  ALL_SHOWN: 'Tümünü göster: {num}', // DeepL
  BULK_HINT:
    'Düğmeler, işaretli satırları değiştirir; hiçbir satır işaretli değilse ise görüntülenen tüm satırları değiştirir.', // DeepL
  CLEAR_SELECTION: 'Seçimi netleştirin', // DeepL
  NO_ENTITIES_MATCH: 'Eşleşen varlık yok',
  LIMIT_HELP: 'yerleşik sınır için boş bırakın',
  MIN_ABOVE_MAX: 'Minimum değer, maksimum değerden fazla olmamalıdır', // DeepL
  RENAME_DEVICE: 'Cihazın Adını Değiştir', // DeepL
  WEEKLY: 'Haftalık',
  EVERY_DAY: 'Her gün',
  EVERY_MONTH: 'Her ay',
  SCHEDULE_MONTHS: 'Aylar',
  SCHEDULE_MDAY: 'Ayın günü',
  SCHEDULER_NO_COMMANDS: 'Önce Komutlar sayfasına bir komut ekleyin', // DeepL
  DU_SETTINGS: 'EMS-ESP Ayarları', // DeepL
  DU_SETTINGS_TEXT:
    "EMS-ESP ayarlarının yedeklenmesi: ağ, MQTT, Özelleştirme, Zamanlayıcı, Özel Varlıklar ve Modüller. Bir ayar veya yedekleme dosyasının yüklenmesi, EMS-ESP'yi yeniden başlatır.", // DeepL
  HB_TITLE: 'Isıtma Ayarları', // DeepL
  HB_TEXT:
    'Kazanın, termostatın ve diğer EMS cihazlarının mevcut değerlerini kaydeder; böylece, örneğin bir cihazı değiştirdikten sonra bu değerleri daha sonra geri yükleyebilirsiniz. Salt okunur varlıklar ve komutlar, geri yükleme işlemiyle asla değiştirilmez.', // DeepL
  HB_BACKUP: 'Isıtma Ayarlarını Yedekle', // DeepL
  HB_RESTORE: 'Isıtma Ayarlarını Geri Yükle', // DeepL
  DATA_EXPORT: 'Veri Dışa Aktarma', // DeepL
  DATA_EXPORT_TEXT: 'Destek ve analiz amaçlıdır. Bu dosyalar geri yüklenemez.', // DeepL
  NUM_VALUES: '{num} değer',
  HB_NOTHING: 'destekleyecek bir şey yok', // DeepL
  FILE_NAME: 'Dosya adı',
  HB_NOTE: 'Not (isteğe bağlı, geri yüklediğinizde tekrar gösterilir)', // DeepL
  HB_INCOMPLETE:
    'Henüz veriyolundan okunmamış değerler gösterilmez. Tam bir yedekleme için yeniden başlatmanın ardından birkaç dakika bekleyin.', // DeepL
  HB_RESTORE_TEXT:
    'Bir ısıtma ayarları yedeği seçin. Değişiklikleri kontrol edip onaylayana kadar hiçbir şey kaydedilmez.', // DeepL
  HB_DROP:
    'Seçmek için tıklayın veya bir ısıtma yedekleme dosyasını (.json) buraya bırakın', // DeepL
  HB_INVALID: 'Bu, ısıtma ayarlarının yedeklenmesi değildir', // DeepL
  HB_OTHER_FILE: 'Başka bir dosya seçin', // DeepL
  HB_SAME_DEVICE: 'aynı cihaz',
  HB_NOT_CONNECTED: 'bağlı değil',
  HB_OTHER_DEVICE:
    'farklı cihaz (yedeklemede ürün kimliği {backup}, {now} bağlı), atlandı', // DeepL
  HB_UNIT_MISMATCH:
    'Bu yedeklemede sıcaklıklar {unit} biriminde belirtilmiştir. Geri yüklemeden önce Uygulama ayarlarından sıcaklık birimini değiştirin.', // DeepL
  HB_CHANGED: 'Değiştirildi', // DeepL
  ALL: 'Tümü',
  HB_NOW: 'Şimdi',
  HB_BACKUP_VALUE: 'Yedekleme', // DeepL
  HB_NOT_AVAILABLE: 'mevcut değil', // DeepL
  HB_AMBIGUOUS: 'birden fazla cihaz',
  HB_SENDING: 'gönderme', // DeepL
  HB_WRITTEN: 'yazılmış', // DeepL
  HB_RESTORE_NUM: '{num} değeri geri yükle',
  RESTORE: 'Geri yükle',
  HB_CONFIRM: '{file} dosyasındaki {num} değer EMS cihazlarına yazılsın mı?',
  HB_CONFIRM_TEXT:
    'Değerler teker teker gönderilir. Bir cihaz bir değeri reddederse, geri kalanlar yine de gönderilir.', // DeepL
  HB_DONE: '{num} değer yazıldı',
  HB_DONE_FAILED:
    "{num} başarısız oldu. Cihazlar genellikle kurulumcu düzeyindeki değerleri kabul etmez; ayrıntılar Sistem Günlüğü'nde yer almaktadır.", // DeepL
  HB_NO_CHANGES: 'Yedeklemeden hiçbir farkı yoktur', // DeepL
  HB_DIFFERENT_DEVICE: 'farklı cihaz',
  SELECT_ALL: 'Tümünü seç',
  DASHBOARD_EMPTY: 'Henüz gösterilecek bir şey yok',
  NO_DEVICES: 'Henüz hiçbir EMS cihazı bulunamadı', // DeepL
  ADD_COMMAND: 'Komut ekle',
  EDIT_COMMAND: 'Düzenle komutu', // DeepL
  RUN_COMMAND: 'Komutu çalıştır',
  ADD_SCHEDULE: 'Zamanlama ekle',
  EDIT_SCHEDULE: 'Programı düzenle', // DeepL
  ADD_ENTITY: 'Varlık ekle',
  EDIT_ENTITY: 'Varlığı Düzenle',
  ADD_ANALOG_SENSOR: 'Analog sensör ekleyin', // DeepL
  EDIT_ANALOG_SENSOR: 'Analog sensörü düzenle',
  REMOVE_ANALOG_SENSOR: 'Analog Sensörü Kaldır', // DeepL
  REMOVE_SENSOR_TEXT: '"{name}" sensörü hemen kaldırılır.',
  EDIT_TEMP_SENSOR: 'Sıcaklık Sensörünü Düzenle',
  INSTALL_FIRMWARE: "Firmware'i Yükle ({channel})", // DeepL
  PARTITION: 'Bölüm',
  PULSE: 'Pulse', // DeepL
  SYS_HOME: 'Ev', 
  SYS_HOME_HELP:
    'Hızlı bir bakış - kartları yeniden sıralamak veya gizlemek için kaleme dokunun, masaüstünde başlığı sürükleyebilirsiniz. Geri kalan her şey menüde.', 
  SYS_DASHBOARD_DRAG: 'Sıralamak için sürükleyin', 
  SYS_TILE_COLLAPSE: 'Daralt', 
  SYS_TILE_EXPAND: 'Genişlet', 
  SYS_CONFIRM_TITLE: 'Isıtma ayarı değiştirilsin mi?', 
  SYS_CONFIRM_TITLE_RESET: 'Sıfırlama gönderilsin mi?', 
  SYS_CONFIRM_TEXT: 'Bu, ısıtma sisteminize hemen gönderilir.', 
  SYS_CONFIRM_IRREVERSIBLE: 'Bu işlem geri alınamaz.', 
  SYS_CONFIRM_SETTING: 'Ayar', 
  SYS_CONFIRM_CHANGE: 'Değişiklik', 
  SYS_CONFIRM_NO_ASK: 'Bu tarayıcıda bir daha sorma', 
  SYS_CONFIRM_SEND: 'Gönder', 
  SYS_CONFIRM_HELP:
    'Ana sayfadaki düğmeler ısıtma sisteminizi değiştirmeden önce sorar. Bunu kapattıysanız buradan tekrar açabilirsiniz.', 
  SYS_CONFIRM_RESET: 'Değişikliklerden önce tekrar sor', 
  SYS_DASHBOARD_EDIT_LAYOUT: 'Düzeni düzenle', 
  SYS_DASHBOARD_DONE_LAYOUT: 'Bitti', 
  SYS_DASHBOARD_ORDER_HELP:
    'Dashboard ana sayfasında kaleme (Düzeni düzenle) dokunun; sıralamak için okları, gizlemek için gözü kullanın (masaüstünde başlığı sürükleyebilirsiniz). Favoriler kendi kartlarında da görünür. Yalnızca bu tarayıcıda saklanır.', 
  SYS_DASHBOARD_ORDER_RESET: 'Kart sırasını sıfırla', 
  SYS_DASHBOARD_HIDE_CARD: 'Kartı gizle', 
  SYS_DASHBOARD_SHOW_CARD: 'Kartı göster', 
  SYS_OPEN_PAGE: '{0} sayfasını aç', 
  SYS_OPEN_PAGE_FROM: '{card} kartından {page} sayfasını aç', 
  SYS_STEP_DOWN: '{0} azalt', 
  SYS_STEP_UP: '{0} artır', 
  SYS_SCHEDULE_EDIT_DAY: '{day} düzenle, {circuit}', 
  SYS_SENSORS_HELP:
    'Ağ geçidine bağlı sensörler. Değiştirmek için ana menüdeki Sensörler sayfasını açın.', 
  SYS_MENU: 'Sistem menüsü', 
  SYS_MENU_HELP: 'Sisteminizdeki {name} için tüm değerler.', 
  SYS_SEARCH_HELP: 'Tüm cihazlardaki eşleşen değerler.', 
  SYS_FAV_HELP:
    'En önemli cihaz varlıklarınız. Bu listeyi değiştirmek için değerin yanındaki yıldızı kullanın.', 
  SYS_FAV_NONE: 'Henüz favori yok. Değerleri yıldızla işaretleyin.', 
  SYS_FAV_REMOVED: 'Favorilerden kaldırıldı', 
  SYS_GROUP_HEATING: 'Isıtma', 
  SYS_GROUP_PLANT: 'Ekipman', 
  SYS_GROUP_OVERVIEW: 'Genel bakış', 
  SYS_LEVEL_MOVE_ALL: 'Yalnızca tüm değerlerde göster', 
  SYS_LEVEL_MOVE_NORMAL: 'Temel görünümde göster',
  SYS_LEVEL_NOW_ALL: 'Artık yalnızca tüm değerlerde gösteriliyor', 
  SYS_LEVEL_NOW_NORMAL: 'Artık temel görünümde de gösteriliyor',
  SYS_HC: 'Isıtma devresi {0}', 
  SYS_DHW: 'Sıcak su', 
  SYS_AHS: 'Yardımcı ısıtıcı', 
  SYS_HS: 'Isı kaynağı', 
  SYS_SRC: 'Kaynak', 
  SYS_OTHER_DEVICES: 'Diğer cihazlar', 
  SYS_SERVICE: 'Bakım ve arızalar', 
  SYS_ENERGY: 'Enerji ve çalışma süreleri', 
  SYS_ENERGY_USE: 'Enerji kullanımı', 
  SYS_ENERGY_TAB_TOTAL: 'Toplam', 
  SYS_ENERGY_TAB_HEATING: 'Isıtma', 
  SYS_ENERGY_TAB_GAS: 'Gaz', 
  SYS_ENERGY_TAB_COOLING: 'Soğutma', 
  SYS_ENERGY_DOWNLOAD: 'Geçmişi indir (CSV)', 
  SYS_ENERGY_DOWNLOAD_EMPTY: 'Henüz indirilecek bir şey yok. İlk gün gece yarısı kaydedilir.', 
  SYS_ENERGY_HIDE_DAY: 'Günü gizle', 
  SYS_ENERGY_HIDE_DAY_TEXT:
    '{0} geçmişte gizlensin mi? Sıfırlanan veya değiştirilen bir sayaçtan kaynaklanan sıçrama için. Göstermek için güne tekrar dokunun.', 
  SYS_ENERGY_SHOW_DAY: 'Günü göster', 
  SYS_ENERGY_SHOW_DAY_TEXT: '{0} geçmişte tekrar gösterilsin mi?', 
  SYS_ENERGY_DAY_HIDDEN: 'Gizli', 
  SYS_ENERGY_DELETE: 'Enerji geçmişini sil', 
  SYS_ENERGY_DELETE_TEXT:
    'Bu işlem ağ geçidinden {0} gün ve {1} aylık enerji geçmişini siler ve geri alınamaz. Değerleri kayıtlarınız için saklamak istiyorsanız önce CSV dosyası olarak indirin. Dosya geri yüklenemez.', 
  SYS_ENERGY_DELETED: 'Enerji geçmişi silindi', 
  SYS_ENERGY_COMPRESSOR: 'Kompresör', 
  SYS_ENERGY_BOOSTER: 'Destek ısıtıcı', 
  SYS_ENERGY_ENV: 'Çevre', 
  SYS_ENERGY_SOLAR: 'Güneş', 
  SYS_ENERGY_COP: 'COP', 
  SYS_ENERGY_EER: 'EER', 
  SYS_ENERGY_SUPPLIED: 'Sağlanan enerji', 
  SYS_ENERGY_SUPPLIED_HEAT: 'Sağlanan ısı', 
  SYS_ENERGY_SUPPLIED_COOL: 'Sağlanan soğutma', 
  SYS_ENERGY_DEFROST: 'Buz çözme enerjisi', 
  SYS_ENERGY_DEFROST_NOTE: 'Sağlanan ısı nettir: buz çözme için ısıtma devresinden alınan ısı zaten düşülmüştür.', 
  SYS_ENERGY_CUMULATIVE:
    'Değerler, devreye alma veya regülatör sıfırlamasından bu yana kümülatiftir.', 
  SYS_ENERGY_HISTORY: 'Geçmiş', 
  SYS_ENERGY_HISTORY_DAY: 'Gün', 
  SYS_ENERGY_HISTORY_MONTH: 'Ay', 
  SYS_ENERGY_HISTORY_YEAR: 'Yıl', 
  SYS_ENERGY_HISTORY_TODAY: 'Bugün', 
  SYS_ENERGY_HISTORY_EMPTY:
    'Geçmiş, saat ayarlandığında ve ilk enerji sayaçları bildirildiğinde başlar.', 
  SYS_ENERGY_COP_WEEK: '7 günlük COP {0}', 
  SYS_ENERGY_COP_RANGE: 'Dönem COP {0}', 
  SYS_ENERGY_PER_HDD: 'Derece gün başına {0} kWh', 
  SYS_ENERGY_HDD_HINT: 'Isıtma enerjisinin ısıtma derece günlerine bölümü (15,5 °C eksi günlük dış ortalama). Düşük olması iyidir; haftaları veya kışları karşılaştırın.', 
  SYS_STARTS: 'Başlatmalar ve çalışma süresi', 
  SYS_STARTS_BURNER: 'Brülör', 
  SYS_STARTS_TODAY: 'Bugün {0} başlatma', 
  SYS_STARTS_WEEK: '7 gün: {0} başlatma, ortalama çalışma {1} dk', 
  SYS_STARTS_RANGE: '{0} başlatma, ortalama çalışma {1} dk', 
  SYS_STARTS_WEEK_COUNT: '7 gün: {0} başlatma', 
  SYS_STARTS_RANGE_COUNT: '{0} başlatma', 
  SYS_STARTS_EMPTY: 'Geçmiş, saat ayarlandığında ve ilk başlatma sayaçları geldiğinde başlar.', 
  SYS_STARTS_BAR: '{0}: {1} başlatma', 
  SYS_STARTS_AVG: 'Ortalama çalışma {0} dk', 
  SYS_STARTS_SHORT: 'Alt satır: dakika olarak ortalama çalışma. Turuncu, {0} dk altı demektir (kısa çevrim).', 
  SYS_STARTS_LIMIT_HELP: 'Başlatmalar ve çalışma süresi kartı: ortalama çalışma bundan kısaysa çubuk turuncu olur (kısa çevrim)', 
  SYS_CURVE: 'Isıtma Eğrisi', 
  SYS_CURVE_NOW: '{outdoor} dış sıcaklıkta {flow} gidiş', 
  SYS_CURVE_ESTIMATE: 'Devre ayarlarından tahmin edilmiştir; termostatın kendi eğrisi biraz farklı olabilir. Nokta, şu anda istenen gidiş sıcaklığıdır.', 
  SYS_CURVE_LINE: 'Devre ayarlarından: taban noktasından tasarım noktasına düz bir çizgi. Nokta, termostatın şu anda istediği gidiş sıcaklığıdır.', 
  SYS_CURVE_DIFF: 'Termostat bu eğriye göre {0} istiyor, örneğin oda etkisi veya geçici bir değişiklik nedeniyle.', 
  SYS_ENERGY_EER_WEEK: '7 günlük EER {0}', 
  SYS_ENERGY_EER_RANGE: 'Dönem EER {0}', 
  SYS_HP_OVERVIEW: 'Isı pompası', 
  SYS_HP_MODE_HEAT: 'İstek üzerine ısıtır', 
  SYS_HP_MODE_IDLE: 'Bekleme', 
  SYS_HP_ACTIVE: 'Aktif', 
  SYS_HP_OFF: 'Kapalı', 
  SYS_HP_DEFROST: 'Buz çözme', 
  SYS_HP_UTILITY_BLOCK: 'Şebeke bloğu', 
  SYS_HP_BLOCKED: 'Engellendi', 
  SYS_SCHED_MODE_ECO: 'Eco', 
  SYS_SCHED_MODE_ECOPLUS: 'Eco+', 
  SYS_SCHED_MODE_COMFORT: 'Konfor', 
  SYS_SCHEDULE: 'Zaman programı', 
  SYS_SCHEDULE_UNUSED: 'manuel modda kullanılmaz', 
  SYS_SCHEDULE_LOAD: 'Yüklemek için dokunun', 
  SYS_SCHEDULE_HINT:
    'Anahtarlama saatlerini görmek veya düzenlemek için bir güne dokunun.', 
  SYS_SCHEDULE_INVALID: 'Saatleri kontrol edin: benzersiz 15 dakikalık adımlar.', 
  SYS_DAY_MO: 'Pzt', 
  SYS_DAY_TU: 'Sal', 
  SYS_DAY_WE: 'Çar', 
  SYS_DAY_TH: 'Per', 
  SYS_DAY_FR: 'Cum', 
  SYS_DAY_SA: 'Cmt', 
  SYS_DAY_SU: 'Paz', 
  SYS_OVERRIDE_UNTIL: '{temp}° olarak {time}’e kadar ayarlandı', 
  SYS_OVERRIDE_NEXT: '{temp}° olarak bir sonraki geçiş noktasına kadar ayarlandı', 
  SYS_OVERRIDE_STOP: 'Durdur', 
  SYS_SEC_MODE: 'Çalışma', 
  SYS_SEC_TEMPS: 'Sıcaklıklar', 
  SYS_SEC_STATUS: 'Durum', 
  SYS_SEC_ADVANCED: 'Isıtma eğrisi ve kurulum', 
  SYS_SEC_MEASURE: 'Ölçülen değerler', 
  SYS_SEC_OTHER: 'Diğer değerler', 
  SYS_LEVEL_NORMAL: 'Temel',
  SYS_NO_RESULTS: 'Sonuç bulunamadı. Tüm değerleri veya başka bir terimi deneyin.', 
  SYS_SEARCH_PLACES: 'Sayfalar ve modüller', 
  SYS_NOTHING_HERE: 'Temel düzeyinde burada gösterilecek bir şey yok.',
  SYS_HIDDEN: '{num} gizli',
  SYS_SEARCH_RESULTS: 'Arama sonuçları', 
  SYS_CHANGED_WAS: 'değiştirildi (önceki: {0})', 
  SYS_NO_DEVICES: 'Henüz cihaz bulunamadı.', 
  SYS_ROOM_TEMP: 'Oda sıcaklığı', 
  SYS_WISH: 'Hedef', 
  SYS_CURRENT: 'Mevcut sıcaklık', 
  SYS_OUTDOOR: 'Dış sıcaklık', 
  SYS_OUTDOOR_TODAY: 'Bugün {min}° – {max}°', 
  SYS_HUMIDITY: 'Nem', 
  SYS_NO_ACTIVE_FAULTS: 'Aktif arıza yok', 
  SYS_FAULT_RESET: 'Arızayı sıfırla', 
  SYS_FAULT_RESET_SENT: 'Sıfırlama gönderildi. Neden hâlâ varsa arıza geri gelir.', 
  SYS_ACTIVE_FAULT: 'Aktif arıza: {code}', 
  SYS_AWAY: 'Uzakta ve tatiller', 
  SYS_AWAY_SET: 'Ben uzaktayım', 
  SYS_AWAY_BACK: 'Döndüm', 
  SYS_AWAY_ACTIVE: 'Uzakta modu açık', 
  SYS_AWAY_PLANNED: 'Tatil tarihleri ayarlı', 
  SYS_AWAY_NONE: 'Uzakta veya tatil tarihi yok', 
  SYS_AWAY_EMPTY: 'Ayarlanmadı', 
  SYS_AWAY_FROM: 'Başlangıç', 
  SYS_AWAY_TO: 'Bitiş', 
  SYS_AWAY_CLEAR: 'Temizle', 
  SYS_AWAY_HINT:
    'Başlangıç ve bitiş tarihi seçin. Termostat bunları tatil dönemi olarak saklar.', 
  SYS_AWAY_DATE_ORDER: 'Bitiş tarihi başlangıçla aynı veya sonra olmalıdır.', 
  SYS_VACATION: 'Tatil', 
  SYS_VACATION_N: 'Tatil {0}', 
  SYS_HOLIDAY: 'Resmi tatil', 
  SYS_FLOW: 'Gidiş', 
  SYS_RETURN: 'Dönüş', 
  SYS_PRESSURE: 'Sistem basıncı', 
  SYS_POWER: 'Güç', 
  SYS_BURNER_ON: 'Brülör çalışıyor', 
  SYS_BURNER_OFF: 'Brülör kapalı', 
  SYS_DHW_HEATING: 'Isıtılıyor', 
  SYS_READY: 'Hazır', 
  SYS_ONE_TIME: 'Tek seferlik ısıtma', 
  SYS_DHW_CHARGING: 'Isıtılıyor…', 
  SYS_NOTES: 'Notlar', 
  SYS_NOTES_SUB: 'Arızalar ve bakım', 
  SYS_LAST_FAULT: 'Son arıza', 
  SYS_MAINT_MSG: 'Bakım mesajı', 
  SYS_NEXT_MAINT: 'Sonraki bakım', 
  SYS_FAULT_LAST: 'Son arıza / mesaj', 
  SYS_FAULT_CTRL: 'Denetleyicinin son arızası', 
  SYS_FAULT_SERVICE: 'Servis kodu', 
  SYS_FAULT_CAUSE: 'Olası neden', 
  SYS_FAULT_FIX: 'Çözüm', 
  SYS_FAULT_CLASS: 'Arıza sınıfı', 
  SYS_FAULT_ADD: 'Ek kod {0}', 
  SYS_FAULT_UNKNOWN: 'Veritabanında yok', 
  SYS_FAULT_SCOPE: 'Yalnızca şunun için: {0}', 
  SYS_FAULT_MACHINE: 'Makine çevirisi, denetlenmedi.', 
  SYS_FAULT_FALLBACK: 'Henüz çevrilmedi: bu, özgün dildeki metindir.', 
  SYS_FAULT_RAW_ONLY: 'Bu cihaz için açıklama yok.', 
  SYS_FAULT_SEARCH: 'Arıza kodu ara', 
  SYS_FAULT_SEARCH_HINT:
    'Ekrandaki kodu ve ek kodu girin, örn. H08, 6A 227 veya 1018.', 
  SYS_FAULT_SOURCE: '{0} · {1} · sürüm {2} · {3} kayıt', 
  SYS_FAULT_PACK_MISSING:
    '{0} hata kodları için yüklü açıklama yok. Paketi İndir/Yükle sayfasında yükleyin; ağ geçidinde saklanır ve her tarayıcıda kullanılabilir.', 
  SYS_FAULT_PACK_SHORT: 'Açıklama yüklü değil', 
  SYS_FAULT_PACK_REMOVE: 'Kaldır', 
  SYS_FAULT_PACK_ERROR: 'İndirme başarısız: {0}', 
  SYS_FAULT_PACK_DISCLAIMER:
    'Açıklamalar paketten gelir ve doğruluk veya eksiksizlik konusunda hiçbir garanti verilmeden sunulur. Kullanım kendi sorumluluğunuzdadır; ürününüzün belgelerine uyun.', 
  SYS_FAULT_PACK_HELP:
    'Üreticiniz ve diliniz için paketi indirin, ardından İndir/Yükle sayfasında yükleyin.', 
  SYS_FAULT_PACK_DOWNLOAD: 'Paket listesi', 
  SYS_FAULT_PACK_FILE: 'İndir/Yükle sayfasına git', 
  SYS_FAULT_PACK_INSTALLED: 'Hata kodu paketi yüklendi.', 
  SYS_FAULT_PACK_UPLOAD_HINT:
    'Bir üreticinin hata kodlarının açıklamaları: kodun ne anlama geldiği, olası neden ve yapılması gerekenler. Bir paket (.json) yeniden başlatmadan ağ geçidinde saklanır.', 
  SYS_FAULT_PACK_UPLOAD_TEXT:
    'Seçmek için tıklayın veya bir hata kodu paketini (.json) buraya bırakın', 
  SYS_FAULT_PACK_NO_DEVICE:
    'Bu sistemde {0} cihazı yok, bu yüzden paket yüklenmedi. Bir paket yalnızca kendi markasının cihazları için kullanılır.', 
  SYS_FAULT_PACK_NO_BRAND:
    'Paket yüklenmedi: markası olmayan cihazlar (örneğin {0}) onu kullanamaz. Markayı Özelleştirme bölümünde ayarlayın (cihazı seçin, sonra Yeniden adlandırın) ve paketi tekrar yükleyin.', 
  SYS_FAULT_NO_BRAND:
    'Bu cihaz marka bildirmiyor, bu yüzden hata kodları açıklanamıyor. Markayı Özelleştirme bölümünde ayarlayın: cihazı seçin, sonra Yeniden adlandırın.', 
  SYS_FAULT_SET_BRAND: 'Özelleştirmeyi aç', 
  CZ_NO_BRAND: 'marka yok', 
  SYS_FAULT_PACK_TITLE: 'Arıza kodu paketleri', 
  SYS_FAULT_PACK_UNSUPPORTED:
    'Bu ağ geçidi arıza kodu paketlerini saklayamaz. Daha yeni bir yazılım ve en az 16 MB flash gerekir.', 
  SYS_FAULT_NONE: 'Kayıtlı arıza yok.', 
  SYS_FAULT_UNTIL_NOW: 'şimdiye kadar', 
  SYS_SEV_INFO: 'Çalışma mesajı', 
  SYS_SEV_SERVICE: 'Servis / bakım', 
  SYS_SEV_WARN: 'Arıza (sınırlı çalışma)', 
  SYS_SEV_ERROR: 'Ciddi arıza', 
  SYS_SEV_UNKNOWN: 'Bilinmiyor', 
  SYS_MAINTENANCE: 'Bakım', 
  REQUIRES_HARDWARE: '{0} zorunludur',
  UPLOAD_FIRMWARE: 'Yükle',
  GPIO_RX: 'Rx',
  GPIO_TX: 'Tx',
  GPIO_LED: 'LED',
  NTP_STATUS: 'NTP {0}',
  FLASH_MEMORY: 'Flash',
  NUM_DEVICES: '{num} Cihazlar',
  MAC_ADDRESS: 'MAC adresi',
  MQTT_STATUS: 'MQTT {0}',
  ACTIVE_STATUS: 'Etkin',
  INACTIVE_STATUS: 'Etkin değil',
  CONNECTED_STATUS: 'Bağlı',
  DISCONNECTED_STATUS: 'Bağlantı kesildi',
  MQTT_HEARTBEAT: 'Heartbeat'
};

export default tr;
