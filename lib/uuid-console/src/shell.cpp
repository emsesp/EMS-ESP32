/*
 * uuid-console - Microcontroller console shell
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

#include <uuid/console.h>

#include <Arduino.h>
#include <stdarg.h>

#include <algorithm>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include <uuid/common.h>
#include <uuid/log.h>

namespace uuid {

namespace console {

// a character can have more than one byte, the ones after the first are 10xxxxxx
static bool is_continuation(const char c) {
    return (c & 0xC0) == 0x80;
}

static constexpr char INVALID_TEXT[] = "Invalid characters, set the terminal to UTF-8";

size_t Shell::count_characters(const std::string & text) {
    return std::count_if(text.cbegin(), text.cend(), [](const char c) { return !is_continuation(c); });
}

// a terminal that isn't set to UTF-8, noise on the serial line, or a character cut off at the maximum length
static bool valid_utf8(const std::string & text) {
    size_t expected = 0;
    for (const unsigned char c : text) {
        if (is_continuation(c) != (expected > 0)) {
            return false;
        }
        if (expected) {
            expected--;
        } else if (c >= 0xC2 && c <= 0xDF) {
            expected = 1;
        } else if (c >= 0xE0 && c <= 0xEF) {
            expected = 2;
        } else if (c >= 0xF0 && c <= 0xF4) {
            expected = 3;
        } else if (c >= 0x80) {
            return false;
        }
    }
    return expected == 0;
}

Shell::Shell(Stream & stream, std::shared_ptr<Commands> commands, unsigned int context, unsigned int flags)
    : stream_(stream)
    , commands_(std::move(commands))
    , context_(context)
    , flags_(flags) {
}

void Shell::started() {
}

bool Shell::running() const {
    return !stopped_;
}

void Shell::start() {
    line_buffer_.reserve(MAX_COMMAND_LINE_LENGTH);
    for (uint8_t i = 0; i < MAX_LINES; i++) {
        line_old_[i].reserve(MAX_COMMAND_LINE_LENGTH);
        line_old_[i].clear();
    }
    display_banner();

    // added for EMS-ESP. No log while the banner asks for a login
    if (!waiting()) {
#if defined(EMSESP_DEBUG)
        uuid::log::Logger::register_handler(this, uuid::log::Level::DEBUG);
#else
        uuid::log::Logger::register_handler(this, uuid::log::Level::INFO);
#endif
    }

    display_prompt();
    registered_shells().insert(shared_from_this());
    idle_time_ = uuid::get_uptime_ms();
    started();
};

void Shell::stop() {
    if (running()) {
        stopped_ = true;
        stopped();
    }
}

void Shell::stopped() {
}

Commands::AvailableCommands Shell::available_commands() const {
    return commands_->available_commands(*this);
}

void Shell::loop_one() {
    if (!running()) {
        return;
    }

    switch (mode_) {
    case Mode::NORMAL:
        output_logs();
        loop_normal();
        break;

    case Mode::PASSWORD:
        output_logs();
        loop_password();
        break;

    case Mode::DELAY:
        output_logs();
        loop_delay();
        break;
    }
}

void Shell::redraw_line() {
    erase_current_line();
    prompt_displayed_ = false;
    display_prompt();
}

void Shell::set_command_str(const char * str) {
    line_buffer_ = (str);
    cursor_      = 0;
    redraw_line();
    process_command();
}

void Shell::loop_normal() {
    const int input = stream_.read();

    if (input < 0) {
        check_idle_timeout();
        return;
    }

    const unsigned char c = input;

    if (previous_ == '\033' && c != '[' && c != 'O') {
        esc_ = 0; // only the Esc key, not the start of a sequence
    }

    switch (c) {
    case '\x03':
        // Interrupt (^C)
        line_buffer_.clear();
        println();
        cursor_  = 0;
        line_no_ = 0;
        // prompt_displayed_ = false;
        // display_prompt();
        break;

    case '\x04':
        // End of transmission (^D)
        if (line_buffer_.empty()) {
            end_of_transmission();
        }
        break;

    case '\x08':
        // Backspace (^H)
    case '\x7F':
        // Del/Backspace (^?)
        if (line_buffer_.length() > cursor_) {
            delete_character();
            line_no_ = 0;
        }
        break;

    case '\x09':
        // Tab (^I)
        cursor_ = 0;
        process_completion();
        line_no_ = 0;
        break;

    case '\x0A':
        // Line feed (^J)
        if (previous_ != '\x0D') {
#ifndef EMSESP_STANDALONE
            cursor_ = 0;
            redraw_line(); // pasted text isn't shown yet
#endif
            process_command();
        }
        break;

    case '\x0D':
        // Carriage return (^M)
#ifndef EMSESP_STANDALONE
        cursor_ = 0;
        redraw_line(); // pasted text isn't shown yet
#endif
        process_command();
        break;

    case '\x0C':
        // New page (^L)
    case '\x15':
        // Delete line (^U)
        line_buffer_.clear();
        cursor_  = 0;
        line_no_ = 0;
        break;

    case '\x17':
        // Delete word (^W)
        delete_buffer_word(true);
        line_no_ = 0;
        break;

    case '\033':
        // esc
        esc_ = 0x80;
        break;

    default:
        if (esc_) {
            if (c == 'A') { // cursor up
                if (line_no_ < MAX_LINES) {
                    line_buffer_ = line_old_[line_no_++];
                }
                cursor_ = 0;
            } else if (c == 'B') { // cursor down
                if (line_no_) {
                    line_no_--;
                }
                if (line_no_) {
                    line_buffer_ = line_old_[line_no_ - 1];
                } else {
                    line_buffer_.clear();
                }
                cursor_ = 0;
            } else if (c == 'C') { // cursor  right
                cursor_right();
            } else if (c == 'D') { // cursor left
                cursor_left();
            } else if (c == 'H') { // Home
                cursor_ = line_buffer_.length();
            } else if (c == 'F') { // End
                cursor_ = 0;
            } else if (c >= 'P' && c <= 'Y') { // F1 - F9, Linux, VT100. 'Z' is Shift+Tab
                // set esc-number like ESCn~
                esc_ = 11 + c - 'P';
            }
            if (c == '~' || (c >= 'P' && c <= 'Y')) { // function keys with number ESCn~
                if ((esc_ == 3) && cursor_) {         // del
                    cursor_right();
                    delete_character();
                    line_no_ = 0;
                } else if (esc_ == 4) { // end
                    cursor_ = 0;
                } else if (esc_ == 1) { // pos1
                    cursor_ = line_buffer_.length();
                } else if (esc_ == 11) { // F1
                    set_command_str("help");
                } else if (esc_ == 12) { // F2
                    set_command_str("show values");
                } else if (esc_ == 13) { // F3
                    set_command_str("log notice");
                } else if (esc_ == 14) { // F4
                    set_command_str("log info");
                } else if (esc_ == 15) { // F5
                    set_command_str("log debug");
                } else if (esc_ == 17) { // F6
                    set_command_str("watch off");
                } else if (esc_ == 18) { // F7
                    set_command_str("watch on");
                } else if (esc_ == 19) { // F8
                    set_command_str("watch raw");
                } else if (esc_ == 20) { // F9
                    set_command_str("call system info");
                } else if (esc_ == 21) { // F10
                    set_command_str("call system settings");
                } else if (esc_ == 23) { // F11
                    line_buffer_ = ("call system send \"0B \"");
                    cursor_      = 1;
                } else if (esc_ == 24) { // F12
                    set_command_str("log debug; watch raw");
                }
                esc_ = 0;
            } else if (c >= '0' && (c <= '9')) { // numbers
                esc_ = (esc_ & 0x7F) * 10 + c - '0';
            } else if ((c != '[') && (c != 'O') && (c != ';')) { // all other chars except start of sequence and modifiers, e.g. Ctrl+Left
                esc_ = 0;
            }
            // process normal text
        } else if (c >= '\x20') {
            if (line_buffer_.length() < MAX_COMMAND_LINE_LENGTH) {
                line_buffer_.insert(line_buffer_.length() - cursor_, 1, c);
                line_no_ = 0;
            }
        }
        break;
    }

#ifndef EMSESP_STANDALONE
    // added for EMS-ESP. Display the complete line, once all pending input (e.g. a paste) is read
    if (!stream_.available()) {
        redraw_line();
    }
#endif

    previous_ = c;

    // This is a hack to let TelnetStream know that command
    // execution is complete and that output can be flushed.
    stream_.available();

    idle_time_ = uuid::get_uptime_ms();
}

Shell::PasswordData::PasswordData(const char * password_prompt, password_function && password_function, bool echo)
    : password_prompt_(password_prompt)
    , password_function_(std::move(password_function))
    , echo_(echo) {
}

void Shell::loop_password() {
    const int input = stream_.read();

    if (input < 0) {
        check_idle_timeout();
        return;
    }

    const unsigned char c    = input;
    const bool          echo = reinterpret_cast<Shell::PasswordData *>(mode_data_.get())->echo_;

    switch (c) {
    case '\x03':
        // Interrupt (^C)
        process_password(false);
        break;

    case '\x08':
    case '\x7F':
        // Backspace (^H)
        // Delete (^?)
        if (!line_buffer_.empty()) {
            delete_character();
            if (echo) {
                erase_characters(1);
            }
        }
        break;

    case '\x0A':
        // Line feed (^J)
        if (previous_ != '\x0D') {
            process_password(true);
        }
        break;

    case '\x0C':
        // New page (^L)
        erase_current_line();
        prompt_displayed_ = false;
        display_prompt();
        break;

    case '\x0D':
        // Carriage return (^M)
        process_password(true);
        break;

    case '\x15':
        // Delete line (^U)
        if (echo) {
            erase_characters(count_characters(line_buffer_));
        }
        line_buffer_.clear();
        break;

    case '\x17':
        // Delete word (^W)
        if (echo) {
            erase_characters(count_characters(line_buffer_));
        }
        delete_buffer_word(false);
        if (echo) {
            print(line_buffer_);
        }
        break;

    default:
        if (c >= '\x20') {
            // text
            if (line_buffer_.length() < MAX_COMMAND_LINE_LENGTH) {
                line_buffer_.push_back(c);
                if (echo) {
                    print(static_cast<char>(c));
                }
            }
        }
        break;
    }

    previous_ = c;

    // This is a hack to let TelnetStream know that command
    // execution is complete and that output can be flushed.
    stream_.available();

    idle_time_ = uuid::get_uptime_ms();
}

Shell::DelayData::DelayData(uint64_t delay_time, delay_function && delay_function)
    : delay_time_(delay_time)
    , delay_function_(std::move(delay_function)) {
}

void Shell::loop_delay() {
    auto * delay_data = reinterpret_cast<Shell::DelayData *>(mode_data_.get());

    if (uuid::get_uptime_ms() >= delay_data->delay_time_) {
        auto function_copy = delay_data->delay_function_;

        mode_ = Mode::NORMAL;
        mode_data_.reset();

        function_copy(*this);

        if (running()) {
            display_prompt();
        }

        idle_time_ = uuid::get_uptime_ms();
    }
}

void Shell::enter_password(const char * prompt, password_function function) {
    if (mode_ == Mode::NORMAL) {
        mode_      = Mode::PASSWORD;
        mode_data_ = std::make_unique<Shell::PasswordData>(prompt, std::move(function));
    }
}

void Shell::enter_text(const char * prompt, password_function function) {
    if (mode_ == Mode::NORMAL) {
        mode_      = Mode::PASSWORD;
        mode_data_ = std::make_unique<Shell::PasswordData>(prompt, std::move(function), true);
    }
}

void Shell::delay_until(uint64_t ms, delay_function function) {
    if (mode_ == Mode::NORMAL) {
        mode_      = Mode::DELAY;
        mode_data_ = std::make_unique<Shell::DelayData>(ms, std::move(function));
    }
}

void Shell::delete_buffer_word(bool display) {
    size_t pos = line_buffer_.find_last_of(' ');

    if (pos == std::string::npos) {
        line_buffer_.clear();
        cursor_ = 0;
    } else {
        if (display) {
            size_t pos1 = 0;
            pos         = 0;
            while (pos1 < line_buffer_.length() - cursor_) {
                pos  = pos1;
                pos1 = line_buffer_.find(' ', pos + 1);
            }
            line_buffer_.erase(pos, pos1 - pos);
            if (line_buffer_.find(' ') == 0) {
                line_buffer_.erase(0, 1);
            }
            cursor_ = line_buffer_.length() - std::min(pos, line_buffer_.length());
        } else {
            line_buffer_.resize(pos);
            cursor_ = 0;
        }
    }
}

void Shell::cursor_left() {
    const size_t length = line_buffer_.length();
    while (cursor_ < length && is_continuation(line_buffer_[length - ++cursor_])) {
    }
}

void Shell::cursor_right() {
    const size_t length = line_buffer_.length();
    if (cursor_) {
        while (--cursor_ && is_continuation(line_buffer_[length - cursor_])) {
        }
    }
}

// delete the character before the cursor
void Shell::delete_character() {
    const size_t end   = line_buffer_.length() - cursor_;
    size_t       start = end;
    while (start && is_continuation(line_buffer_[--start])) {
    }
    line_buffer_.erase(start, end - start);
}

void Shell::process_command() {
    // added for EMS-ESP
    if (line_buffer_.empty()) {
#ifndef EMSESP_STANDALONE
        println();
#else
        display_prompt();
#endif
        return;
    }

    if (!valid_utf8(line_buffer_)) {
        line_buffer_.clear();
        cursor_ = 0;
        println();
        println(INVALID_TEXT);
        display_prompt();
        return;
    }

    uint8_t no = line_no_ ? line_no_ : MAX_LINES;
    while (--no) {
        line_old_[no] = line_old_[no - 1];
    }

    line_no_     = 0;
    cursor_      = 0;
    line_old_[0] = line_buffer_;

    const std::string line = line_buffer_;
    line_buffer_.clear();

    // drop the rest of the line after an exit, or when a command asks for more input
    for (size_t start = 0; start < line.length() && running() && !waiting();) {
        const size_t end = CommandLine::find_separator(line, start);
        CommandLine  command_line{line.substr(start, end - start)};
        start = end + 1;

#ifndef EMSESP_STANDALONE
        println();
#endif
        prompt_displayed_ = false;

        if (!command_line->empty()) {
            if (commands_) {
                auto execution = commands_->execute_command(*this, std::move(command_line));

                if (execution.error != nullptr) {
                    println(execution.error);
                }
            } else {
                println("No commands configured");
            }
        }
    }

    if (running()) {
        display_prompt();
    }

    ::yield();
}

void Shell::process_completion() {
    CommandLine command_line{line_buffer_};

    if (!command_line->empty() && commands_) {
        auto completion = commands_->complete_command(*this, command_line);
        bool redisplay  = false;

        if (!completion.help.empty()) {
            println();
            redisplay = true;

            for (auto & help : completion.help) {
                std::string help_line = help.to_string(MAX_COMMAND_LINE_LENGTH);
                println(help_line);
            }
        }

        if (!completion.replacement->empty()) {
            if (!redisplay) {
                erase_current_line();
                prompt_displayed_ = false;
                redisplay         = true;
            }

            line_buffer_ = completion.replacement.to_string(MAX_COMMAND_LINE_LENGTH);
        }

        if (redisplay) {
            display_prompt();
        }
    }

    ::yield();
}

void Shell::process_password(bool completed) {
    println();

    if (completed && !valid_utf8(line_buffer_)) {
        println(INVALID_TEXT);
        completed = false;
    }

    auto * password_data = reinterpret_cast<Shell::PasswordData *>(mode_data_.get());
    auto   function_copy = password_data->password_function_;

    mode_ = Mode::NORMAL;
    mode_data_.reset();

    function_copy(*this, completed, line_buffer_);
    line_buffer_.clear();

    if (running()) {
        display_prompt();
    }
}

void Shell::invoke_command(const std::string & line) {
    erase_current_line();
    if (!line_buffer_.empty()) {
        println();
        prompt_displayed_ = false;
    }
    if (!prompt_displayed_) {
        display_prompt();
    }
    line_buffer_ = line;
    print(line_buffer_);
    process_command();
}

unsigned long Shell::idle_timeout() const {
    return idle_timeout_ / 1000;
}

void Shell::idle_timeout(unsigned long timeout) {
    idle_timeout_ = (uint64_t)timeout * 1000;
}

void Shell::check_idle_timeout() {
    if (idle_timeout_ > 0 && uuid::get_uptime_ms() - idle_time_ >= idle_timeout_) {
        println();
        stop();
    }
}

} // namespace console

} // namespace uuid
