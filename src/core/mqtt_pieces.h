#ifndef EMSESP_MQTT_PIECES_H
#define EMSESP_MQTT_PIECES_H

#include <cstddef>
#include <string>

namespace emsesp {

// the MQTT client hands over a payload larger than its buffer in pieces (index, total), which are put back together here
class MqttPieces {
  public:
    enum class Result { MORE, DONE, TOO_BIG };

    explicit MqttPieces(size_t max)
        : max_(max) {
    }

    // DONE when the payload is complete, take() then returns it. TOO_BIG once, on the last piece of a payload over max
    Result add(const char * data, size_t len, size_t index, size_t total) {
        if (index == 0) {
            take(); // also drops the rest of a payload cut off by a disconnect
        }
        const bool last = index + len >= total;
        if (total > max_) {
            return last ? Result::TOO_BIG : Result::MORE;
        }
        if (index != buffer_.size()) {
            return Result::MORE; // a piece is missing, the payload is dropped
        }
        buffer_.append(data, len);
        return last ? Result::DONE : Result::MORE;
    }

    // the payload, its memory is freed here
    std::string take() {
        std::string s;
        s.swap(buffer_);
        return s;
    }

  private:
    size_t      max_;
    std::string buffer_;
};

} // namespace emsesp

#endif
