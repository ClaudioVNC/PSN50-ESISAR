#ifndef SOBEL_SIMULATION_HLS_STREAM_H
#define SOBEL_SIMULATION_HLS_STREAM_H

#include <queue>

namespace hls {
struct stream_empty {};

template <typename T>
class stream {
public:
    void write(const T& value) { values_.push(value); }

    T read() {
        if (values_.empty()) {
            throw stream_empty();
        }
        T value = values_.front();
        values_.pop();
        return value;
    }

    bool empty() const { return values_.empty(); }

private:
    std::queue<T> values_;
};
}

#endif
