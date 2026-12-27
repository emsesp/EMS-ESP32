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

#include <lwip/sockets.h>

#include <initializer_list>

namespace uuid {

namespace telnet {

TelnetStream::TelnetStream(WiFiClient & client, unsigned long write_timeout)
    : client_(client)
    , write_timeout_(write_timeout) {
    output_buffer_.reserve(BUFFER_SIZE);
}

TelnetStream::~TelnetStream() {
    buffer_flush(); // the last message before closing, nothing reads after it
}

void TelnetStream::start() {
    raw_write({IAC, WILL, OPT_ECHO, IAC, WILL, OPT_BINARY, IAC, WILL, OPT_SGA, IAC, DONT, OPT_ECHO, IAC, DO, OPT_BINARY, IAC, DO, OPT_SGA});
}

int TelnetStream::available() {
    if (peek() == -1) {
        return 0;
    } else {
        return 1;
    }
}

int TelnetStream::read() {
    if (peek_ != -1) {
        int data = peek_;
        peek_    = -1;
        return data;
    }

    buffer_flush();

    size_t count = 0;

restart:
    // commands aren't returned, so a client sending only those must not keep us here
    if (count++ == MAX_READ) {
        return -1;
    }

    int data = raw_read();

    if (data == -1) {
        return -1;
    }

    unsigned char c = data;

    if (sub_negotiation_) {
        if (previous_raw_in_ == IAC) {
            switch (c) {
            case SE:
                sub_negotiation_ = false;
                previous_raw_in_ = 0;
                goto restart;

            case IAC:
            default:
                previous_raw_in_ = 0;
                goto restart;
            }
        } else {
            switch (c) {
            case IAC:
                previous_raw_in_ = c;
                goto restart;

            default:
                previous_raw_in_ = 0;
                goto restart;
            }
        }
    } else {
        if (previous_raw_in_ == IAC) {
            switch (c) {
            case IP:
                // Interrupt (^C)
                previous_raw_in_ = 0;
                c                = '\x03';
                break;

            case EC:
                // Backspace (^H)
                previous_raw_in_ = 0;
                c                = '\x08';
                break;

            case EL:
                // Delete line (^U)
                previous_raw_in_ = 0;
                c                = '\x15';
                break;

            case IAC:
                previous_raw_in_ = 0;
                break;

            case SB:
            case WILL:
            case WONT:
            case DO:
            case DONT:
                previous_raw_in_ = c;
                goto restart;

            case SE:
            case DM:
            case BRK:
            case AO:
            case AYT:
            case GA:
            case NOP:
            default:
                previous_raw_in_ = 0;
                goto restart;
            }
        } else if (previous_raw_in_ == SB) {
            sub_negotiation_ = true;
            previous_raw_in_ = 0;
            goto restart;
        } else if (previous_raw_in_ == WILL || previous_raw_in_ == WONT) {
            switch (c) {
            case OPT_ECHO:
                // Don't do these
                raw_write({IAC, DONT, c});
                break;

            case OPT_BINARY:
            case OPT_SGA:
                // Do these
                raw_write({IAC, DO, c});
                break;

            default:
                // Don't do anything else
                raw_write({IAC, DONT, c});
                break;
            }

            previous_raw_in_ = 0;
            goto restart;
        } else if (previous_raw_in_ == DO) {
            switch (c) {
            case OPT_ECHO:
            case OPT_BINARY:
            case OPT_SGA:
                // These are always enabled
                break;

            default:
                // Refuse to do anything else
                raw_write({IAC, WONT, c});
                break;
            }

            previous_raw_in_ = 0;
            goto restart;
        } else if (previous_raw_in_ == DONT) {
            switch (c) {
            case OPT_ECHO:
            case OPT_BINARY:
            case OPT_SGA:
                // Insist that we do these
                raw_write({IAC, WILL, c});
                break;

            default:
                // Everything else is always disabled
                break;
            }

            previous_raw_in_ = 0;
            goto restart;
        } else {
            switch (c) {
            case IAC:
                previous_raw_in_ = c;
                goto restart;

            default:
                previous_raw_in_ = 0;
                break;
            }
        }
    }

    if (previous_in_ == CR) {
        if (c == NUL) {
            previous_in_ = 0;
            goto restart;
        }
    }

    previous_in_ = c;
    return c;
}

int TelnetStream::peek() {
    buffer_flush();

    // It's too complicated to implement this by calling peek()
    // on the original stream, especially if the original stream
    // doesn't actually support peeking.
    if (peek_ == -1) {
        peek_ = read();
    }

    return peek_;
}

size_t TelnetStream::write(uint8_t data) {
    const bool bare_cr = previous_out_ == CR && data != LF;
    previous_out_      = data;

    if (bare_cr && !raw_write(NUL)) {
        return 0;
    }

    if (data == IAC && !raw_write(IAC)) {
        return 0;
    }

    return raw_write(data) ? 1 : 0;
}

size_t TelnetStream::write(const uint8_t * buffer, size_t size) {
    for (size_t i = 0; i < size; i++) {
        if (write(buffer[i]) != 1) {
            return i;
        }
    }

    return size;
}

void TelnetStream::flush() {
    // This is a pure virtual function in Arduino's Stream class, which
    // makes no sense because that class is for input and this is an
    // output function. Later versions move it to Print as an empty
    // virtual function so this is here for backward compatibility.
}

int TelnetStream::raw_read() {
    return client_.read();
}

bool TelnetStream::buffer_flush() {
    if (output_buffer_.empty()) {
        return true;
    }

    // WiFiClient::write() has no usable timeout, it blocks for 10 seconds when the socket buffer is full.
    // A socket that is ready has room for more than BUFFER_SIZE (TCP_SNDLOWAT), so the write won't block.
    const int fd    = client_.fd();
    bool      ready = false;
    if (fd >= 0) {
        fd_set set;
        FD_ZERO(&set);
        FD_SET(fd, &set);
        struct timeval tv;
        tv.tv_sec  = write_timeout_ / 1000;
        tv.tv_usec = (write_timeout_ % 1000) * 1000;
        ready      = select(fd + 1, nullptr, &set, nullptr, &tv) > 0;
    }

    const bool sent = ready && client_.write(output_buffer_.data(), output_buffer_.size()) == output_buffer_.size();
    if (!sent) {
        client_.stop();
    }
    output_buffer_.clear();
    return sent;
}

bool TelnetStream::raw_write(unsigned char data) {
    output_buffer_.push_back(data);
    return output_buffer_.size() < BUFFER_SIZE || buffer_flush();
}

void TelnetStream::raw_write(std::initializer_list<unsigned char> data) {
    for (unsigned char c : data) {
        raw_write(c);
    }
}

} // namespace telnet

} // namespace uuid
