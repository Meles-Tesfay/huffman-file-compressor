# Technical Specification & Shared Interfaces

This document defines the **binary file format** and **shared C++ interfaces** so all 7 team members can develop their modules in parallel without integration conflicts.

---

## 1. Compressed File Format (`.huff`)

All multi-byte integers are stored in **little-endian** order.

| Field | Size | Type | Description |
| --- | --- | --- | --- |
| Magic Number | 4 bytes | `char[4]` | Fixed ASCII signature `"HUFF"` to validate `.huff` files |
| Original Size | 8 bytes | `uint64_t` | Exact size of the uncompressed file in bytes (`0` for empty files) |
| Unique Symbols | 2 bytes | `uint16_t` | Number of distinct byte values (`0` to `256`) |
| Frequency Entries | `9 × N` bytes | `(uint8_t, uint64_t)` | `N = Unique Symbols` pairs of `(byte, frequency)` for non-zero bytes |
| Bitstream | Variable | `uint8_t[]` | Huffman-encoded bits packed **MSB-first**, zero-padded to the last byte |

### Why store `Original Size`?
- Storing `Original Size` tells the decompressor the exact number of bytes to decode, so trailing padding bits in the final byte are automatically ignored.
- For an **empty file (`Original Size == 0`)**, `Unique Symbols == 0` and no bitstream is written; the decompressor simply creates an empty output file.

### Single-Symbol Edge Case
If a file contains only **1 unique byte value** (e.g., `"aaaaaa"`), the Huffman tree has a single leaf. Assign it the 1-bit code `"0"` (instead of an empty string) and decode `Original Size` copies of that byte.

### Deterministic Tree Reconstruction
Both compression and decompression build the Huffman tree from the same frequency table. To guarantee identical trees:
- Insert leaves in ascending byte order (`0` to `255`).
- In the min-heap, order nodes by **lowest frequency**, then by the **lowest byte value contained in the node's subtree**, then by creation order.
- When combining nodes, remove the first node as the left child and the second as the right child.

---

## 2. Shared C++ Interfaces (`src/`)

Each member implements against these shared types and function signatures:

### Member 2 — Byte Frequency Calculation
```cpp
#include <array>
#include <cstdint>
#include <string>

using FrequencyTable = std::array<uint64_t, 256>;

// Reads file in std::ios::binary mode and returns byte counts + total size.
FrequencyTable calculateFrequencies(const std::string& inputPath, uint64_t& outFileSize);
```

### Member 1 — Huffman Tree Construction
```cpp
struct HuffmanNode {
    uint8_t byte = 0;
    uint64_t freq = 0;
    HuffmanNode* left = nullptr;
    HuffmanNode* right = nullptr;
    bool isLeaf() const { return !left && !right; }
};

HuffmanNode* buildHuffmanTree(const FrequencyTable& freqs);
void freeHuffmanTree(HuffmanNode* root);
```

### Member 3 — Huffman Code Generation
```cpp
using CodeTable = std::array<std::string, 256>;

// Generates prefix-free binary codes ("0"/"1" strings) for all non-zero symbols.
CodeTable generateCodes(const HuffmanNode* root);
```

### Member 6 — Bit-Level Binary File I/O
```cpp
class BitWriter {
public:
    explicit BitWriter(std::ostream& out);
    void writeBit(uint8_t bit);               // 0 or 1
    void writeBits(const std::string& bits);  // MSB-first
    void flush();                             // Pads remaining bits with 0s and writes
};

class BitReader {
public:
    explicit BitReader(std::istream& in);
    bool readBit(uint8_t& outBit);            // Returns false on EOF
};
```

### Member 4 & Member 5 — Compression & Decompression Pipelines
```cpp
struct CompressionStats {
    uint64_t originalBytes = 0;
    uint64_t compressedBytes = 0;
    double elapsedMs = 0.0;
};

CompressionStats compressFile(const std::string& inputPath, const std::string& outputPath);
CompressionStats decompressFile(const std::string& inputPath, const std::string& outputPath);
```
