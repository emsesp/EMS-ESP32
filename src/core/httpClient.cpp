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

#include "emsesp.h"

#include "emsesp_http_client.h"

#include <WiFiClient.h>
#include <ESP_SSLClient.h>

namespace emsesp {

// roots of the public alert services, whose requests carry a token: Go Daddy Root G2 for api.telegram.org (valid to 2037)
// and DigiCert Global Root G2 for api.pushover.net (to 2038). Other servers may be self-signed and aren't checked
static constexpr char ALERT_ROOT_CA[] = R"(-----BEGIN CERTIFICATE-----
MIIDxTCCAq2gAwIBAgIBADANBgkqhkiG9w0BAQsFADCBgzELMAkGA1UEBhMCVVMx
EDAOBgNVBAgTB0FyaXpvbmExEzARBgNVBAcTClNjb3R0c2RhbGUxGjAYBgNVBAoT
EUdvRGFkZHkuY29tLCBJbmMuMTEwLwYDVQQDEyhHbyBEYWRkeSBSb290IENlcnRp
ZmljYXRlIEF1dGhvcml0eSAtIEcyMB4XDTA5MDkwMTAwMDAwMFoXDTM3MTIzMTIz
NTk1OVowgYMxCzAJBgNVBAYTAlVTMRAwDgYDVQQIEwdBcml6b25hMRMwEQYDVQQH
EwpTY290dHNkYWxlMRowGAYDVQQKExFHb0RhZGR5LmNvbSwgSW5jLjExMC8GA1UE
AxMoR28gRGFkZHkgUm9vdCBDZXJ0aWZpY2F0ZSBBdXRob3JpdHkgLSBHMjCCASIw
DQYJKoZIhvcNAQEBBQADggEPADCCAQoCggEBAL9xYgjx+lk09xvJGKP3gElY6SKD
E6bFIEMBO4Tx5oVJnyfq9oQbTqC023CYxzIBsQU+B07u9PpPL1kwIuerGVZr4oAH
/PMWdYA5UXvl+TW2dE6pjYIT5LY/qQOD+qK+ihVqf94Lw7YZFAXK6sOoBJQ7Rnwy
DfMAZiLIjWltNowRGLfTshxgtDj6AozO091GB94KPutdfMh8+7ArU6SSYmlRJQVh
GkSBjCypQ5Yj36w6gZoOKcUcqeldHraenjAKOc7xiID7S13MMuyFYkMlNAJWJwGR
tDtwKj9useiciAF9n9T521NtYJ2/LOdYq7hfRvzOxBsDPAnrSTFcaUaz4EcCAwEA
AaNCMEAwDwYDVR0TAQH/BAUwAwEB/zAOBgNVHQ8BAf8EBAMCAQYwHQYDVR0OBBYE
FDqahQcQZyi27/a9BUFuIMGU2g/eMA0GCSqGSIb3DQEBCwUAA4IBAQCZ21151fmX
WWcDYfF+OwYxdS2hII5PZYe096acvNjpL9DbWu7PdIxztDhC2gV7+AJ1uP2lsdeu
9tfeE8tTEH6KRtGX+rcuKxGrkLAngPnon1rpN5+r5N9ss4UXnT3ZJE95kTXWXwTr
gIOrmgIttRD02JDHBHNA7XIloKmf7J6raBKZV8aPEjoJpL1E/QYVN8Gb5DKj7Tjo
2GTzLH4U/ALqn83/B2gX2yKQOC16jdFU8WnjXzPKej17CuPKf1855eJ1usV2GDPO
LPAvTK33sefOT6jEm0pUBsV/fdUID+Ic/n4XuKxe9tQWskMJDE32p2u0mYRlynqI
4uJEvlz36hz1
-----END CERTIFICATE-----
-----BEGIN CERTIFICATE-----
MIIDjjCCAnagAwIBAgIQAzrx5qcRqaC7KGSxHQn65TANBgkqhkiG9w0BAQsFADBh
MQswCQYDVQQGEwJVUzEVMBMGA1UEChMMRGlnaUNlcnQgSW5jMRkwFwYDVQQLExB3
d3cuZGlnaWNlcnQuY29tMSAwHgYDVQQDExdEaWdpQ2VydCBHbG9iYWwgUm9vdCBH
MjAeFw0xMzA4MDExMjAwMDBaFw0zODAxMTUxMjAwMDBaMGExCzAJBgNVBAYTAlVT
MRUwEwYDVQQKEwxEaWdpQ2VydCBJbmMxGTAXBgNVBAsTEHd3dy5kaWdpY2VydC5j
b20xIDAeBgNVBAMTF0RpZ2lDZXJ0IEdsb2JhbCBSb290IEcyMIIBIjANBgkqhkiG
9w0BAQEFAAOCAQ8AMIIBCgKCAQEAuzfNNNx7a8myaJCtSnX/RrohCgiN9RlUyfuI
2/Ou8jqJkTx65qsGGmvPrC3oXgkkRLpimn7Wo6h+4FR1IAWsULecYxpsMNzaHxmx
1x7e/dfgy5SDN67sH0NO3Xss0r0upS/kqbitOtSZpLYl6ZtrAGCSYP9PIUkY92eQ
q2EGnI/yuum06ZIya7XzV+hdG82MHauVBJVJ8zUtluNJbd134/tJS7SsVQepj5Wz
tCO7TG1F8PapspUwtP1MVYwnSlcUfIKdzXOS0xZKBgyMUNGPHgm+F6HmIcr9g+UQ
vIOlCsRnKPZzFBQ9RnbDhxSJITRNrw9FDKZJobq7nMWxM4MphQIDAQABo0IwQDAP
BgNVHRMBAf8EBTADAQH/MA4GA1UdDwEB/wQEAwIBhjAdBgNVHQ4EFgQUTiJUIBiV
5uNu5g/6+rkS7QYXjzkwDQYJKoZIhvcNAQELBQADggEBAGBnKJRvDkhj6zHd6mcY
1Yl9PMWLSn/pvtsrF9+wX3N3KjITOYFnQoQj8kVnNeyIv/iPsGEMNKSuIEyExtv4
NeF22d+mQrvHRAiGfzZ0JFrabA0UWTW98kndth/Jsw1HKj2ZL7tcu7XUIOGZX1NG
Fdtom/DzMNU+MeKNhJ7jitralj41E6Vf8PlwUHBHQRFXGU7Aj64GxJUTFy8bJZ91
8rGOmaFvE7FBcf6IKshPECBV1/MUReXgRPTqh5Uykw7+U0b6LJ3/iyK5S9kJRaTe
pLiaWN0bfVKfjllDiIGknibVb63dDcY3fe0Dkhvld1927jyNxF1WW6LZZm6zNTfl
MrY=
-----END CERTIFICATE-----)";

std::string HttpClient::reason_phrase(const std::string & response) {
    std::string  reason;
    const size_t end = std::min(response.find_first_of("\r\n"), response.length());
    for (size_t i = response.find(' ') + 5; i < end; i++) { // after " 503 "
        if (response[i] >= ' ' && response[i] <= '~') {
            reason += response[i];
        }
    }
    return reason;
}

int HttpClient::request(std::string         url,
                        const std::string & method,
                        const std::string & value,
                        JsonObjectConst     headers,
                        std::string &       result,
                        const char *        ca_cert,
                        std::string *       reason) {
    int        httpResult = 0;
    const bool is_post    = value.length() || Helpers::toLower(method) == "post";
    const auto lower_url  = Helpers::toLower(url.c_str());

    const bool is_https = lower_url.starts_with("https://");
    if (!is_https && !lower_url.starts_with("http://")) {
        return 0; // unsupported scheme
    }

    // split the host from the path before anything is allocated, so a bad URL costs nothing
    url.replace(0, is_https ? 8 : 7, "");
    std::string host  = url;
    auto        index = url.find_first_of('/');
    if (index != std::string::npos) {
        host = url.substr(0, index);
        url.replace(0, index, "");
    } else {
        url = "/";
    }

    // the Host header keeps the port, the connection needs it apart
    uint16_t    port     = is_https ? 443 : 80;
    std::string hostname = host;
    auto        colon    = host.rfind(':');
    if (colon != std::string::npos && colon + 1 < host.length() && colon + 6 > host.length()
        && host.find_first_not_of("0123456789", colon + 1) == std::string::npos) {
        const int p = atoi(host.c_str() + colon + 1);
        if (p < 1 || p > 65535) {
            return 0;
        }
        port     = static_cast<uint16_t>(p);
        hostname = host.substr(0, colon);
    }

    if (hostname.empty()) {
        return 0;
    }

    // ESP_SSLClient keeps the host in a fixed char[64] and strcpy()s into it without a length
    // check, so a longer name would corrupt whatever follows it and crash somewhere unrelated
    if (hostname.length() > MAX_HOSTNAME_LENGTH) {
        EMSESP::logger().warning("%s hostname is too long (%u characters, max is %u)",
                                 is_https ? "HTTPS" : "HTTP",
                                 (unsigned)hostname.length(),
                                 (unsigned)MAX_HOSTNAME_LENGTH);
        return 0;
    }

    WiFiClient *    basic_client = new WiFiClient;
    ESP_SSLClient * ssl_client   = new ESP_SSLClient;
    if (is_https) {
        if (!ca_cert && (hostname == "api.telegram.org" || hostname == "api.pushover.net")) {
            ca_cert = ALERT_ROOT_CA;
        }
        if (ca_cert) {
            ssl_client->setCACert(ca_cert); // the validity dates are checked against time(), so this needs the clock set
        } else {
            ssl_client->setInsecure();
        }
        // 1 KB RX buffer is fine for small JSON-style endpoints used by the scheduler/shunting-yard but it is NOT enough for servers that send full-size TLS records (>1 KB)
        ssl_client->setBufferSizes(TLS_RX_BUFFER_SIZE, TLS_TX_BUFFER_SIZE);
        ssl_client->setSessionTimeout(TLS_SESSION_TIMEOUT_S);
    }

    // WiFiClient is NetworkClient, which declares no setTimeout() of its own - calling it binds to
    // Stream::setTimeout() and only affects readBytes(), leaving the socket on the core's 3s default
    basic_client->setConnectionTimeout(CONNECT_TIMEOUT_MS);
    ssl_client->setTimeout(TLS_READ_TIMEOUT_S);    // drives BearSSL only - unused on the plain HTTP path
    ssl_client->setClient(basic_client, is_https); // enableSSL = false for plain HTTP

    if (ssl_client->connect(hostname.c_str(), port)) {
        bool content_set = false;
        bool agent_set   = false;

        // assemble the request in one buffer. Sent as a dozen small writes it is left to Nagle to
        // dribble them out an ACK at a time, which on a slow link can cost more than the read budget
        std::string req = (is_post ? "POST " : "GET ") + url + " HTTP/1.0\r\nHost: " + host + "\r\n";
        for (JsonPairConst p : headers) {
            const auto key = Helpers::toLower(p.key().c_str());
            content_set |= (key == "content-type");
            agent_set |= (key == "user-agent");
            req += std::string(p.key().c_str()) + ": " + p.value().as<std::string>() + "\r\n";
        }

        if (!agent_set) {
            req += "User-Agent: EMS-ESP\r\n"; // CDNs are more likely to stall on a request without one
        }

        if (is_post) {
            if (!content_set) {
                req += "Content-Type: ";
                req += value.starts_with('{') ? asyncsrv::T_application_json : asyncsrv::T_text_plain;
                req += "\r\n";
            }

            req += "Content-Length: " + std::to_string(value.length()) + "\r\n";
        }

        req += "Connection: close\r\n\r\n"; // the blank line terminates the headers - without it the server never responds

        ssl_client->print(req.c_str());
        if (is_post && value.length()) {
            ssl_client->print(value.c_str()); // sent separately so the body isn't copied into req
        }

        // available() drops to zero between TCP segments, so stopping at the first gap truncates
        // any response that doesn't arrive in a single packet. Keep reading until the peer closes,
        // the stream goes idle, or the overall budget runs out
        const uint32_t started   = millis();
        uint32_t       last_data = started;
        bool           truncated = false;
        bool           closed    = false;
        while (millis() - started < TOTAL_TIMEOUT_MS) {
            const int avail = ssl_client->available();
            if (avail > 0) {
                if (result.length() >= MAX_RESPONSE_BYTES) {
                    truncated = true;
                    break;
                }

                uint8_t      buf[128];
                const size_t want = (avail < (int)sizeof(buf)) ? (size_t)avail : sizeof(buf);
                const int    len  = ssl_client->read(buf, want);
                if (len > 0) {
                    result.append(reinterpret_cast<const char *>(buf), len);
                    last_data = millis();
                    continue;
                }

                // available() reported bytes the client won't hand over. Yielding here keeps a
                // stale count from busy-spinning the whole read budget on this task's core
                delay(1);
                continue;
            }

            if (!ssl_client->connected()) {
                closed = true;
                break; // closed, with nothing left buffered
            }

            // the server may take a while to start replying
            if (millis() - last_data > (result.empty() ? FIRST_BYTE_TIMEOUT_MS : IDLE_TIMEOUT_MS)) {
                break;
            }

            delay(1);
        }

        ssl_client->stop();

        const auto received = result.length();
        if (truncated) {
            EMSESP::logger().warning("%s response from %s truncated at %u bytes", is_https ? "HTTPS" : "HTTP", host.c_str(), (unsigned)received);
        }

        // parse the status line "HTTP/1.x <code> <reason>". stoi() would abort rather than throw on
        // a malformed response, since the firmware is built with -fno-exceptions
        if (result.starts_with("HTTP/")) {
            index = result.find_first_of(' ');
            if (index != std::string::npos) {
                httpResult = Helpers::atoint(result.c_str() + index + 1);
                if (reason) {
                    *reason = reason_phrase(result);
                }
            }
        }

        index = result.find("\r\n\r\n");
        if (index != std::string::npos) {
            result.replace(0, index + 4, "");
        }

        if (httpResult == 0) {
            // the TCP connect worked but nothing usable came back
            const char * why = closed ? "closed by server" : "timed out";
            if (reason) {
                *reason = "no valid response, " + std::to_string(received) + " bytes, " + why;
            } else {
                EMSESP::logger().warning("%s no valid response from %s (%u bytes, %s)", is_https ? "HTTPS" : "HTTP", host.c_str(), (unsigned)received, why);
            }
        }
    } else if (reason) {
        *reason = "connection failed";
    } else {
        EMSESP::logger().warning("%s connection to %s failed", is_https ? "HTTPS" : "HTTP", host.c_str());
    }

    delete ssl_client;
    delete basic_client;

    return httpResult;
}

} // namespace emsesp
