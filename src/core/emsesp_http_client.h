/*
 * EMS-ESP - https://github.com/emsesp/EMS-ESP32
 * Copyright (C) 2020-2026 The EMS-ESP authors and contributors
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef EMSESP_HTTPCLIENT_H
#define EMSESP_HTTPCLIENT_H

#include <ArduinoJson.h>

#include <string>

namespace emsesp {

class HttpClient {
  public:
    // ca_cert: PEM root certificates the HTTPS server must chain up to. Without them the certificate isn't checked,
    // as user-entered URLs (webhooks, values) can point at any server, also with a self-signed certificate
    // reason: gets the reason_phrase() of the response, or why there was none. That failure is then not logged here, the caller does
    static int request(std::string         url,
                       const std::string & method,
                       const std::string & value,
                       JsonObjectConst     headers,
                       std::string &       result,
                       const char *        ca_cert = nullptr,
                       std::string *       reason  = nullptr);

    // the text after the code in the status line "HTTP/1.x <code> <reason>", like "Service Unavailable", printable ASCII only
    static std::string reason_phrase(const std::string & response);

    // any 2xx answer, e.g. 204 from a server that has nothing to say
    static bool is_success(const int code) {
        return code >= 200 && code < 300;
    }

    // ESP_SSLClient (BearSSL) settings, shared by every TLS client in the project.
    // The RX buffer must hold one full TLS record: servers such as GitHub's CDN send up-to-16 KB
    // records and don't negotiate max_fragment_length, so a smaller buffer can't decode the body
    static constexpr size_t   TLS_RX_BUFFER_SIZE    = 16384;
    static constexpr size_t   TLS_TX_BUFFER_SIZE    = 1024;
    static constexpr uint32_t TLS_SESSION_TIMEOUT_S = 120; // in seconds, the library minimum
    static constexpr uint32_t TLS_READ_TIMEOUT_S    = 5;   // in seconds, not ms like the socket timeouts
    static constexpr size_t   MAX_HOSTNAME_LENGTH   = 63;  // ESP_SSLClient strcpy()s the host into a char[64]

  private:
    static constexpr uint32_t CONNECT_TIMEOUT_MS    = 5000;  // TCP connect, the core defaults to 3s
    static constexpr uint32_t FIRST_BYTE_TIMEOUT_MS = 8000;  // how long the server may take to start replying
    static constexpr uint32_t IDLE_TIMEOUT_MS       = 500;   // gap in the stream that marks the end of a response
    static constexpr uint32_t TOTAL_TIMEOUT_MS      = 10000; // ceiling for the whole read

    // ceiling on the response we'll buffer. Without it a chatty or hijacked endpoint can grow the
    // result string until the heap runs out, which aborts the firmware since it's built -fno-exceptions
    static constexpr size_t MAX_RESPONSE_BYTES = 32 * 1024;
};

} // namespace emsesp

#endif
