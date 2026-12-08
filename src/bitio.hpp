#pragma once
#include <cstdint>
#include <istream>
#include <ostream>
#include <stdexcept>
#include <string>

class BitWriter {
public:
    explicit BitWriter(std::ostream& out) : out_(out) {}
    ~BitWriter() { try { flush(); } catch (...) {} }
    BitWriter(const BitWriter&) = delete;
    BitWriter& operator=(const BitWriter&) = delete;

    void writeBit(uint8_t bit) {
        if (bit > 1) throw std::invalid_argument("writeBit: bit must be 0 or 1");
        buffer_ = static_cast<uint8_t>((buffer_ << 1) | bit);
        if (++count_ == 8) emitByte();
    }

    void writeBits(const std::string& bits) {
        for (char c : bits) {
            if (c != '0' && c != '1')
                throw std::invalid_argument("writeBits: only '0' and '1' allowed");
            writeBit(static_cast<uint8_t>(c - '0'));
        }
    }

    void flush() {
        if (count_ > 0) {
            buffer_ = static_cast<uint8_t>(buffer_ << (8 - count_));
            emitByte();
        }
        out_.flush();
    }

private:
    void emitByte() {
        out_.put(static_cast<char>(buffer_));
        if (!out_) throw std::runtime_error("BitWriter: write failed");
        buffer_ = 0;
        count_ = 0;
    }
    std::ostream& out_;
    uint8_t buffer_ = 0;
    int count_ = 0;
};

class BitReader {
public:
    explicit BitReader(std::istream& in) : in_(in) {}

    bool readBit(uint8_t& outBit) {
        if (remaining_ == 0) {
            int c = in_.get();
            if (c == std::char_traits<char>::eof()) return false;
            buffer_ = static_cast<uint8_t>(c);
            remaining_ = 8;
        }
        --remaining_;
        outBit = (buffer_ >> remaining_) & 1u;
        return true;
    }

private:
    std::istream& in_;
    uint8_t buffer_ = 0;
    int remaining_ = 0;
};