// split_own_echo(): when the bus master misses the <BRK> after something EMS-ESP sent, our echo arrives glued to
// the next poll, reply or broadcast. Frames follow the logs in https://github.com/emsesp/EMS-ESP32/issues/3549

// appends a telegram and its CRC to a frame
static void es_append(std::vector<uint8_t> & frame, std::initializer_list<uint8_t> bytes) {
    const size_t start = frame.size();
    frame.insert(frame.end(), bytes);
    frame.push_back(EMSbus::calculate_crc(frame.data() + start, bytes.size()));
}

// number of queued Rx telegrams from src with this type
static uint8_t es_queued(const uint8_t src, const uint16_t type_id) {
    uint8_t n = 0;
    for (const auto & item : EMSESP::rxservice_.queue()) {
        if (item.telegram_->src == src && item.telegram_->type_id == type_id) {
            n++;
        }
    }
    return n;
}

// sends a read or write the way TxService does, so the UART remembers it as our last transmit
static std::vector<uint8_t> es_transmit(std::initializer_list<uint8_t> bytes) {
    std::vector<uint8_t> tx;
    es_append(tx, bytes);
    EMSuart::transmit(tx.data(), tx.size());
    return tx;
}

// our 1-byte poll reply, sets the last Tx like the UART does
static void es_poll(uint8_t poll) {
    EMSuart::transmit(&poll, 1);
}

static const uint8_t ES_TYPE = 0xEE; // a type no device handles, so processing the queue changes nothing

// a boiler broadcast after our poll reply, as in "Dropped Rx: 49 08 00 19 ..."
// the UART drops it for its length, the merged 0x19 frames in #3549 were 33 bytes
void echo_split_poll_reply_test() {
    EMSESP::rxservice_.loop();
    const uint8_t id = EMSbus::ems_bus_id();
    es_poll(id ^ EMSbus::ems_mask());

    std::vector<uint8_t> frame{static_cast<uint8_t>(id ^ EMSbus::ems_mask())};
    es_append(frame, {0x08, 0x00, ES_TYPE, 0x00, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27});
    TEST_ASSERT_EQUAL_UINT8(EMS_MAX_TELEGRAM_LENGTH + 1, frame.size());

    const uint32_t errors = EMSESP::rxservice_.telegram_error_count();
    EMSESP::dropped_telegram(frame.data(), frame.size());
    TEST_ASSERT_EQUAL_UINT8(1, es_queued(0x08, ES_TYPE));
    TEST_ASSERT_EQUAL_UINT32(errors, EMSESP::rxservice_.telegram_error_count());
    EMSESP::rxservice_.loop();
}

// the boiler's ACK after our write, which is lost with the echo unless it's split off
void echo_split_write_ack_test() {
    EMSESP::rxservice_.loop();
    const uint8_t id     = EMSbus::ems_bus_id();
    auto          frame  = es_transmit({id, 0x08, ES_TYPE, 0x00, 0x07});
    const auto    writes = EMSESP::txservice_.telegram_write_count();
    EMSbus::tx_state(Telegram::Operation::TX_WRITE);

    frame.push_back(TxService::TX_WRITE_SUCCESS);
    EMSESP::incoming_telegram(frame.data(), frame.size());
    TEST_ASSERT_EQUAL_UINT32(writes + 1, EMSESP::txservice_.telegram_write_count());
    TEST_ASSERT_EQUAL_UINT8(Telegram::Operation::NONE, EMSbus::tx_state());
    TEST_ASSERT_EQUAL_UINT8(1, es_queued(id, ES_TYPE)); // the echo, for the log
    EMSESP::rxservice_.loop();
}

// a write the device rejects is sent again twice, each time after 2 seconds, and then given up
void write_reject_retry_test() {
    EMSESP::rxservice_.loop();
    const uint8_t tx_mode = EMSbus::tx_mode();
    EMSbus::tx_mode(EMS_TXMODE_OFF); // drops what earlier tests queued
    delay(2001000);                  // the native uptime clock counts in microseconds
    uuid::set_uptime();
    while (!EMSESP::txservice_.tx_queue_empty()) {
        EMSESP::txservice_.send();
    }
    EMSbus::tx_mode(1);
    EMSESP::txservice_.reset_retry_count();

    uint8_t       value  = 0x07;
    uint8_t       reject = TxService::TX_WRITE_FAIL;
    const uint8_t other  = 0x01; // a second write, which must stay behind the retries
    EMSESP::txservice_.add(Telegram::Operation::TX_WRITE, 0x08, ES_TYPE, 0, &value, 1, ES_TYPE, true);
    EMSESP::txservice_.add(Telegram::Operation::TX_WRITE, 0x08, ES_TYPE, other, &value, 1, 0, true);
    EMSESP::txservice_.send();
    for (uint8_t i = 0; i < TxService::MAXIMUM_REJECT_RETRIES; i++) {
        EMSESP::incoming_telegram(&reject, 1);
        TEST_ASSERT_EQUAL(2, EMSESP::txservice_.queue().size());
        TEST_ASSERT_EQUAL_UINT8(0, EMSESP::txservice_.queue().front().telegram_->offset);
        TEST_ASSERT_EQUAL_UINT16(ES_TYPE, EMSESP::txservice_.queue().front().validateid_);
        TEST_ASSERT_TRUE(EMSESP::wait_validate());

        EMSESP::txservice_.send(); // too early, only answers the poll
        TEST_ASSERT_EQUAL(2, EMSESP::txservice_.queue().size());
        delay(2001000);
        uuid::set_uptime();
        EMSESP::txservice_.send();
        TEST_ASSERT_EQUAL(1, EMSESP::txservice_.queue().size());
    }

    EMSESP::incoming_telegram(&reject, 1); // the last reject: no more retries, the next write is up
    TEST_ASSERT_EQUAL(1, EMSESP::txservice_.queue().size());
    TEST_ASSERT_EQUAL_UINT8(other, EMSESP::txservice_.queue().front().telegram_->offset);
    TEST_ASSERT_EQUAL_UINT8(0, EMSESP::txservice_.retry_count());
    TEST_ASSERT_FALSE(EMSESP::wait_validate());

    EMSbus::tx_mode(EMS_TXMODE_OFF);
    EMSESP::txservice_.send();
    EMSbus::tx_state(Telegram::Operation::NONE);
    EMSbus::tx_mode(tx_mode);
}

// a broadcast straight after our read, as in "Incomplete Tx echo: 49 90 FF 00 19 01 BD FE 92"
void echo_split_broadcast_test() {
    EMSESP::rxservice_.loop();
    const uint8_t id    = EMSbus::ems_bus_id();
    auto          frame = es_transmit({id, 0x88, ES_TYPE, 0x00, 0x1B});
    es_append(frame, {0x08, 0x00, ES_TYPE, 0x00, 0x11, 0x22, 0x33});

    const uint32_t errors = EMSESP::rxservice_.telegram_error_count();
    EMSESP::incoming_telegram(frame.data(), frame.size());
    TEST_ASSERT_EQUAL_UINT8(1, es_queued(id, ES_TYPE));
    TEST_ASSERT_EQUAL_UINT8(1, es_queued(0x08, ES_TYPE));
    TEST_ASSERT_EQUAL_UINT32(errors, EMSESP::rxservice_.telegram_error_count());
    EMSESP::rxservice_.loop();
}

// our read echo with a damaged CRC, then a valid 0x19 broadcast, as in message #1386 of the dev.32 EMS log
void echo_split_damaged_echo_test() {
    EMSESP::rxservice_.loop();
    const uint8_t id    = EMSbus::ems_bus_id();
    auto          frame = es_transmit({id, 0x88, ES_TYPE, 0x00, 0x1B});
    frame.back() ^= 0x06;
    es_append(frame, {0x08, 0x00, ES_TYPE, 0x00, 0x11, 0x22, 0x33});

    EMSESP::incoming_telegram(frame.data(), frame.size());
    TEST_ASSERT_EQUAL_UINT8(1, es_queued(0x08, ES_TYPE));
    EMSESP::rxservice_.loop();
}

// "Split own echo from Rx: 49 88 02 00 1B C3 FF": the FF is the idle time before our <BRK>, not the boiler's reply
void echo_split_trailing_ff_test() {
    EMSESP::rxservice_.loop();
    const uint8_t id    = EMSbus::ems_bus_id();
    auto          frame = es_transmit({id, 0x88, ES_TYPE, 0x00, 0x1B});
    EMSbus::tx_state(Telegram::Operation::TX_READ);

    frame.push_back(0xFF);
    EMSESP::incoming_telegram(frame.data(), frame.size());
    TEST_ASSERT_EQUAL_UINT8(Telegram::Operation::TX_READ, EMSbus::tx_state()); // still waiting for the reply
    TEST_ASSERT_EQUAL_UINT8(1, es_queued(id, ES_TYPE));
    EMSbus::tx_state(Telegram::Operation::NONE);
    EMSESP::rxservice_.loop();
}

// frames that look glued but must stay whole: a damaged tail, an echo that isn't ours, and a byte that isn't our poll reply
void echo_split_bad_crc_test() {
    EMSESP::rxservice_.loop();
    const uint8_t id = EMSbus::ems_bus_id();

    auto frame = es_transmit({id, 0x88, ES_TYPE, 0x00, 0x1B});
    es_append(frame, {0x08, 0x00, ES_TYPE, 0x00, 0x11, 0x22, 0x33});
    frame.back() ^= 0xFF; // tail CRC broken
    EMSESP::incoming_telegram(frame.data(), frame.size());
    TEST_ASSERT_EQUAL_UINT8(0, es_queued(id, ES_TYPE)); // our echo is only queued on its own after a split
    TEST_ASSERT_EQUAL_UINT8(0, es_queued(0x08, ES_TYPE));

    frame = es_transmit({id, 0x88, ES_TYPE, 0x00, 0x1B});
    frame[0] ^= 0x01; // starts with another source than ours
    es_append(frame, {0x08, 0x00, ES_TYPE, 0x00, 0x11, 0x22, 0x33});
    EMSESP::incoming_telegram(frame.data(), frame.size());
    TEST_ASSERT_EQUAL_UINT8(0, es_queued(id ^ 0x01, ES_TYPE)); // not split as an echo
    TEST_ASSERT_EQUAL_UINT8(1, es_queued(0x08, ES_TYPE));      // the broadcast is found by resync_tail
    EMSESP::rxservice_.loop();

    es_poll(id ^ EMSbus::ems_mask());
    frame = {static_cast<uint8_t>((id + 1) ^ EMSbus::ems_mask())};
    es_append(frame, {0x08, 0x00, ES_TYPE, 0x00, 0x11, 0x22, 0x33});
    EMSESP::incoming_telegram(frame.data(), frame.size());
    TEST_ASSERT_EQUAL_UINT8(1, es_queued(0x08, ES_TYPE)); // resync_tail, not the poll-reply split
    EMSESP::rxservice_.loop();
}

// resync_tail(): junk before a broadcast, from dev.32-1 logs in #3549
// "Incomplete Rx: 08 08 00 2A ...", "FF 08 00 34 ..." and a dropped RC300 fragment followed by a whole 0x2A
void resync_tail_test() {
    EMSESP::rxservice_.loop();
    const uint32_t errors = EMSESP::rxservice_.telegram_error_count();

    for (uint8_t junk : {0x08, 0xFF, 0x00}) { // 00: "Invalid source: 00 08 00 07 ..." from dev.33, CRC valid with and without it
        std::vector<uint8_t> frame{junk};
        es_append(frame, {0x08, 0x00, ES_TYPE, 0x00, 0x11, 0x22, 0x33});
        EMSESP::incoming_telegram(frame.data(), frame.size());
        TEST_ASSERT_EQUAL_UINT8(1, es_queued(0x08, ES_TYPE));
        EMSESP::rxservice_.loop();
    }

    std::vector<uint8_t> frame{0x10, 0x48, 0xFF, 0x00, 0x01, 0xA5, 0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77}; // cut-off RC300 telegram
    es_append(frame, {0x08, 0x00, ES_TYPE, 0x00, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20});
    EMSESP::dropped_telegram(frame.data(), frame.size());
    TEST_ASSERT_EQUAL_UINT8(1, es_queued(0x08, ES_TYPE));
    EMSESP::rxservice_.loop();
    TEST_ASSERT_EQUAL_UINT32(errors, EMSESP::rxservice_.telegram_error_count());

    // a valid CRC alone is not enough: an unknown source, or a telegram for another device, stays dropped
    frame = {0x08};
    es_append(frame, {0x55, 0x00, ES_TYPE, 0x00, 0x11, 0x22, 0x33});
    EMSESP::incoming_telegram(frame.data(), frame.size());
    TEST_ASSERT_EQUAL_UINT8(0, es_queued(0x55, ES_TYPE));
    frame = {0x08};
    es_append(frame, {0x08, 0x10, ES_TYPE, 0x00, 0x11, 0x22, 0x33});
    EMSESP::incoming_telegram(frame.data(), frame.size());
    TEST_ASSERT_EQUAL_UINT8(0, es_queued(0x08, ES_TYPE));
    EMSESP::rxservice_.loop();
}

// a raw read longer than one telegram asks for the next part, the response ends with the last part
void raw_read_multipart_test() {
    EMSESP::rxservice_.loop();
    const uint8_t id      = EMSbus::ems_bus_id();
    const uint8_t tx_mode = EMSbus::tx_mode();
    EMSbus::tx_mode(EMS_TXMODE_OFF); // drops what earlier tests queued
    while (!EMSESP::txservice_.tx_queue_empty()) {
        EMSESP::txservice_.send();
    }
    EMSESP::set_response_id(0);
    EMSESP::set_read_id(0);
    EMSbus::tx_mode(1);

    char raw[20];
    snprintf(raw, sizeof(raw), "%02X 88 EE 00 30", id); // 48 bytes from the boiler
    TEST_ASSERT_TRUE(EMSESP::txservice_.send_raw(raw));
    EMSESP::txservice_.send();
    TEST_ASSERT_EQUAL_UINT16(ES_TYPE, EMSESP::response_id());
    TEST_ASSERT_EQUAL_UINT16(ES_TYPE, EMSESP::read_id());

    std::vector<uint8_t> frame;
    es_append(frame, {0x08, id, ES_TYPE, 0x00, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27});
    EMSESP::incoming_telegram(frame.data(), frame.size());
    EMSESP::rxservice_.loop();
    TEST_ASSERT_EQUAL_UINT16(ES_TYPE, EMSESP::response_id()); // the second part is still expected

    EMSESP::txservice_.send(); // the next part, offset 27
    frame.clear();
    es_append(frame, {0x08, id, ES_TYPE, 27, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21});
    EMSESP::incoming_telegram(frame.data(), frame.size());
    EMSESP::rxservice_.loop();
    TEST_ASSERT_EQUAL_UINT16(0, EMSESP::response_id());
    TEST_ASSERT_TRUE(EMSESP::txservice_.tx_queue_empty());
    EMSbus::tx_state(Telegram::Operation::NONE);
    EMSbus::tx_mode(tx_mode);
}

// an EMS 1.0 boiler answers an EMS+ read it doesn't know (HPPressure 0x02CC on a GB172) with "08 49 FF 00", without
// the type. It's queued as an empty reply to 0x02CC, so the fetch is turned off like any unknown telegram (#3549)
void ems1_empty_reply_test() {
    EMSESP::rxservice_.loop();
    const uint8_t id      = EMSbus::ems_bus_id();
    const uint8_t tx_mode = EMSbus::tx_mode();
    EMSbus::tx_mode(EMS_TXMODE_OFF); // drops what earlier tests queued
    while (!EMSESP::txservice_.tx_queue_empty()) {
        EMSESP::txservice_.send();
    }
    EMSbus::tx_mode(1);

    char raw[24];
    snprintf(raw, sizeof(raw), "%02X 88 FF 00 0A 01 CC", id);
    TEST_ASSERT_TRUE(EMSESP::txservice_.send_raw(raw));
    EMSESP::txservice_.send();

    std::vector<uint8_t> frame;
    es_append(frame, {0x08, id, 0xFF, 0x00});
    EMSESP::incoming_telegram(frame.data(), frame.size());
    TEST_ASSERT_EQUAL_UINT8(1, es_queued(0x08, 0x02CC));
    EMSESP::rxservice_.loop();
    EMSESP::set_response_id(0);
    EMSESP::set_read_id(0);
    EMSbus::tx_state(Telegram::Operation::NONE);
    EMSbus::tx_mode(tx_mode);
}

// with "publish to command topics" our own publish comes back once, a later identical command still runs
void mqtt_own_echo_test() {
    auto set_single2cmd = [](bool on) {
        EMSESP::esp32React.getMqttSettingsService()->updateWithoutPropagation([on](MqttSettings & s) {
            s.publish_single2cmd = on;
            return StateUpdateResult::CHANGED;
        });
        Mqtt::load_settings();
    };
    set_single2cmd(true);
    Mqtt::note_own_publish("ems-esp/boiler/selflowtemp", "40", 2);
    TEST_ASSERT_FALSE(Mqtt::own_echo("ems-esp/boiler/selflowtemp", "41", 2));
    TEST_ASSERT_TRUE(Mqtt::own_echo("ems-esp/boiler/selflowtemp", "40", 2));
    TEST_ASSERT_FALSE(Mqtt::own_echo("ems-esp/boiler/selflowtemp", "40", 2));
    set_single2cmd(false);
    Mqtt::note_own_publish("ems-esp/boiler/selflowtemp", "40", 2);
    TEST_ASSERT_FALSE(Mqtt::own_echo("ems-esp/boiler/selflowtemp", "40", 2));
}

// the emulated remote answers a read for it, not one with a damaged CRC, and a short 0xF7 query gets no 0xF7 reply
void roomctrl_crc_test() {
    const uint8_t hc   = 3; // RC20 on hc4 answers on 0x1B
    const uint8_t addr = 0x18 + hc;
    Roomctrl::set_remotetemp(Roomctrl::RC20, hc, 215);

    std::vector<uint8_t> read;
    es_append(read, {0x10, static_cast<uint8_t>(addr | 0x80), 0xAF, 0x00, 0x03});
    es_poll(0);
    Roomctrl::check(read[1], read.data(), read.size());
    TEST_ASSERT_EQUAL_UINT8(8, EMSuart::last_tx_len()); // RC20 temperature reply

    read.back() ^= 0x01;
    es_poll(0);
    Roomctrl::check(read[1], read.data(), read.size());
    TEST_ASSERT_EQUAL_UINT8(1, EMSuart::last_tx_len()); // nothing sent since the poll

    std::vector<uint8_t> f7;
    es_append(f7, {0x10, static_cast<uint8_t>(addr | 0x80), 0xF7, 0x00, 0x03});
    es_poll(0);
    Roomctrl::check(f7[1], f7.data(), f7.size());
    TEST_ASSERT_NOT_EQUAL(10, EMSuart::last_tx_len()); // no 0xF7 reply built from bytes after the telegram

    Roomctrl::set_remotetemp(Roomctrl::RC20, hc, EMS_VALUE_INT16_NOTSET);
}

static void shower_run(uint32_t seconds) {
    while (seconds--) {
        delay(1000000); // the native uptime clock counts in microseconds
        uuid::set_uptime();
        EMSESP::shower_.loop();
    }
}

static bool boiler_tap_activated() {
    JsonDocument doc_in;
    JsonDocument doc_out;
    JsonObject   input  = doc_in.to<JsonObject>();
    JsonObject   output = doc_out.to<JsonObject>();
    TEST_ASSERT_EQUAL(CommandRet::OK, Command::process("/api/boiler/dhw/tapactivated/value", true, input, output));
    return output["api_data"].as<std::string>() == "on";
}

// after 7 minutes of hot water the shower alert turns it off for 10 seconds, and turning the timer off during that restores it
void shower_coldshot_test() {
    WriteLimiter::instance().reset();
    // a flow-type dhw (UBAMonitorWW byte 8) and the next UBAMonitorFast give the boiler its tapactivated value
    uart_telegram({0x08, 0x00, 0x34, 0x00, 0x30, 0x01, 0xBA, 0x7D, 0x00, 0x21, 0x00, 0x00, 0x01, 0x00, 0x01, 0x22, 0x2B, 0x00, 0x19, 0x5B});
    uart_telegram({0x08, 0x00, 0x18, 0x00, 0x00, 0x02, 0x5A, 0x73, 0x3D, 0x0A, 0x10, 0x65, 0x40, 0x02, 0x1A,
                   0x80, 0x00, 0x01, 0xE1, 0x01, 0x76, 0x0E, 0x3D, 0x48, 0x00, 0xC9, 0x44, 0x02, 0x00});
    EMSESP::rxservice_.loop();
    TEST_ASSERT_TRUE(boiler_tap_activated());
    EMSESP::shower_.shower_timer(true);
    EMSESP::shower_.shower_alert(true);
    EMSESP::tap_water_active(true);

    shower_run(1);   // hot water starts
    shower_run(420); // 7 minutes, not over yet
    TEST_ASSERT_TRUE(boiler_tap_activated());
    shower_run(1);
    TEST_ASSERT_FALSE(boiler_tap_activated()); // cold shot
    shower_run(10);
    TEST_ASSERT_FALSE(boiler_tap_activated());
    shower_run(1);
    TEST_ASSERT_TRUE(boiler_tap_activated()); // back to hot after 10 seconds

    shower_run(409); // the next alert is 7 minutes later
    TEST_ASSERT_FALSE(boiler_tap_activated());
    EMSESP::shower_.shower_timer(false);
    shower_run(1);
    TEST_ASSERT_TRUE(boiler_tap_activated());

    // a cold shot asked for while the water is paused must not wait for the next hot water use
    EMSESP::shower_.shower_alert(false);
    EMSESP::shower_.shower_timer(true);
    shower_run(1);
    shower_run(420); // long enough to be a shower
    EMSESP::tap_water_active(false);
    shower_run(1);
    JsonDocument doc;
    Command::call(EMSdevice::DeviceType::BOILER, "coldshot", "", true, -1, doc.to<JsonObject>());
    TEST_ASSERT_EQUAL_STRING("OK", doc["message"]);
    shower_run(16); // the shower is over
    EMSESP::tap_water_active(true);
    shower_run(1);
    shower_run(1);
    TEST_ASSERT_TRUE(boiler_tap_activated());

    EMSESP::shower_.shower_timer(false);
    EMSESP::tap_water_active(false);
}

void run_echo_split_tests() {
    RUN_TEST(echo_split_poll_reply_test);
    RUN_TEST(echo_split_write_ack_test);
    RUN_TEST(write_reject_retry_test);
    RUN_TEST(echo_split_broadcast_test);
    RUN_TEST(echo_split_damaged_echo_test);
    RUN_TEST(echo_split_trailing_ff_test);
    RUN_TEST(echo_split_bad_crc_test);
    RUN_TEST(resync_tail_test);
    RUN_TEST(raw_read_multipart_test);
    RUN_TEST(ems1_empty_reply_test);
    RUN_TEST(mqtt_own_echo_test);
    RUN_TEST(roomctrl_crc_test);
    RUN_TEST(shower_coldshot_test);
}
