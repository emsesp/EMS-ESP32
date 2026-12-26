/*
 * uuid-telnet - Telnet service
 * Copyright 2019  Simon Arlott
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

#include "uuid/telnet.h"

#include <Arduino.h>
#include <WiFi.h>
#include <lwip/sockets.h>

#include <algorithm>
#include <list>
#include <memory>
#include <string>

#include <uuid/common.h>
#include <uuid/log.h>

namespace uuid {

namespace telnet {

uuid::log::Logger TelnetService::logger_{"telnet", uuid::log::Facility::DAEMON};

TelnetService::TelnetService(shell_factory_function shell_factory)
    : server_(DEFAULT_PORT)
    , shell_factory_(shell_factory) {
}

void TelnetService::start() {
    server_.begin();
}

void TelnetService::maximum_connections(size_t count) {
    maximum_connections_ = std::max((size_t)1, count);
}

void TelnetService::initial_idle_timeout(unsigned long timeout) {
    initial_idle_timeout_ = timeout;
}

void TelnetService::default_write_timeout(unsigned long timeout) {
    write_timeout_ = timeout;
}

void TelnetService::loop() {
    for (auto it = connections_.begin(); it != connections_.end();) {
        if (!it->loop()) {
            it = connections_.erase(it);
        } else {
            it++;
        }
    }

    WiFiClient client = server_.accept();
    if (client) {
        if (connections_.size() >= maximum_connections_) {
            logger_.info("New connection from [%s]:%u rejected (connection limit reached)",
                         uuid::printable_to_string(client.remoteIP()).c_str(),
                         client.remotePort());
            client.println("Maximum connection limit reached");
            client.stop();
        } else {
            logger_.info("New connection from [%s]:%u accepted", uuid::printable_to_string(client.remoteIP()).c_str(), client.remotePort());
            connections_.emplace_back(shell_factory_, std::move(client), initial_idle_timeout_, write_timeout_);
        }
    }
}

TelnetService::Connection::Connection(shell_factory_function & shell_factory, WiFiClient && client, unsigned long idle_timeout, unsigned long write_timeout)
    : client_(std::move(client))
    , stream_(client_, write_timeout) {
    // These have to be copied because they're not accessible on closed connections
    addr_ = client_.remoteIP();
    port_ = client_.remotePort();

    client_.setNoDelay(true);

    // Disconnect after 30 seconds without a response, a client that is gone would keep its slot until the idle timeout
    int keepalive = 5; // seconds before the first probe, seconds between probes and number of probes
    client_.setOption(TCP_KEEPIDLE, &keepalive);
    client_.setOption(TCP_KEEPINTVL, &keepalive);
    client_.setOption(TCP_KEEPCNT, &keepalive);

    stream_.start();

    if (client_.connected()) {
        std::shared_ptr<uuid::console::Shell> shell = shell_factory(stream_, addr_, port_);
        shell->idle_timeout(idle_timeout);
        shell->start();
        shell_ = shell;
    }
}

bool TelnetService::Connection::loop() {
    if (!shell_.expired()) {
        if (!client_.connected()) {
            auto shell = shell_.lock();

            if (shell) {
                shell->stop();
            }
        }
        return true;
    } else {
        logger_.info("Connection from [%s]:%u closed", uuid::printable_to_string(addr_).c_str(), port_);
        return false;
    }
}

} // namespace telnet

} // namespace uuid
