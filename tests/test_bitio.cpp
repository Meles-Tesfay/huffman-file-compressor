#include "../src/bitio.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>

static std::string readAll(const std::string& bytes, size_t nbits) {
    std::istringstream in(bytes);
    BitReader r(in);
    std::string s; uint8_t b;
    while (s.size() < nbits && r.readBit(b)) s.push_back('0' + b);
    return s;
}

static void test(const char* name, void (*fn)()) { fn(); std::printf("PASS  %s\n", name); }

static void byteLayout() {
    std::ostringstream out;
    { BitWriter w(out); w.writeBits("10110000"); w.writeBits("1"); w.flush(); }
    std::string s = out.str();
    assert(s.size() == 2);
    assert((uint8_t)s[0] == 0xB0);
    assert((uint8_t)s[1] == 0x80);   // '1' then 7 zero pad bits
}
static void emptyAndAligned() {
    std::ostringstream out; BitWriter w(out);
    w.flush(); assert(out.str().empty());
    w.writeBits("11111111"); w.flush(); w.flush();   // flush is idempotent
    assert(out.str().size() == 1 && (uint8_t)out.str()[0] == 0xFF);
}
static void partialRoundTrip() {
    for (size_t n = 0; n <= 40; ++n) {
        std::string bits;
        for (size_t i = 0; i < n; ++i) bits.push_back((i * 7 % 3 == 0) ? '1' : '0');
        std::ostringstream out;
        { BitWriter w(out); w.writeBits(bits); w.flush(); }
        assert(out.str().size() == (n + 7) / 8);
        assert(readAll(out.str(), n) == bits);
    }
}
static void padIsZero() {
    std::ostringstream out;
    { BitWriter w(out); w.writeBits("101"); w.flush(); }
    std::istringstream in(out.str()); BitReader r(in);
    uint8_t b; std::string all;
    while (r.readBit(b)) all.push_back('0' + b);
    assert(all == "10100000");   // padding is visible to the reader
}
static void eofBehaviour() {
    std::istringstream in(""); BitReader r(in);
    uint8_t b = 9; assert(!r.readBit(b)); assert(b == 9);
    assert(!r.readBit(b));       // stays at EOF
}
static void invalidInput() {
    std::ostringstream out; BitWriter w(out);
    bool t1 = false, t2 = false;
    try { w.writeBit(2); } catch (const std::invalid_argument&) { t1 = true; }
    try { w.writeBits("01x"); } catch (const std::invalid_argument&) { t2 = true; }
    assert(t1 && t2);
}
static void randomLarge() {
    std::mt19937 rng(12345);
    std::string bits(100003, '0');
    for (auto& c : bits) c = '0' + (rng() & 1);
    std::ostringstream out;
    { BitWriter w(out); w.writeBits(bits); w.flush(); }
    assert(readAll(out.str(), bits.size()) == bits);
}
static void realFile() {
    const char* path = "bitio_test.bin";
    std::string bits = "0100100001101001001000010"; // 25 bits
    {
        std::ofstream f(path, std::ios::binary);
        BitWriter w(f); w.writeBits(bits); w.flush();
    }
    std::ifstream f(path, std::ios::binary);
    BitReader r(f); std::string got; uint8_t b;
    while (r.readBit(b)) got.push_back('0' + b);
    assert(got.size() == 32);
    assert(got.substr(0, bits.size()) == bits);
    assert(got.find('1', bits.size()) == std::string::npos);
    std::remove(path);
}
static void interleavedSingleAndString() {
    std::ostringstream out;
    { BitWriter w(out); w.writeBit(1); w.writeBits("0011"); w.writeBit(0); w.writeBits("111"); w.writeBit(1); w.flush(); }
    assert(readAll(out.str(), 10) == "1001101111");
}

int main() {
    test("byte layout & padding", byteLayout);
    test("empty / aligned / idempotent flush", emptyAndAligned);
    test("round trip, 0..40 bits", partialRoundTrip);
    test("padding bits are zeros", padIsZero);
    test("EOF behaviour", eofBehaviour);
    test("invalid input throws", invalidInput);
    test("mixed writeBit/writeBits", interleavedSingleAndString);
    test("random 100003-bit round trip", randomLarge);
    test("real file round trip", realFile);
    std::puts("All tests passed.");
}