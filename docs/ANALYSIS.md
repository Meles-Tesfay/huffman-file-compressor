# Implementation Choices & Efficiency Analysis

This document addresses the project's core analysis requirements:
1. **File I/O implementation choices**
2. **Efficiency and limitations of Huffman coding**

*(Member 7 coordinates this document and fills in benchmark numbers once implementation and testing are complete.)*

---

## 1. File I/O Implementation Choices

### 1.1 Binary Mode (`std::ios::binary`)
- All input and output streams are opened with `std::ios::binary` to prevent platform-specific newline translation (e.g., `\n` ↔ `\r\n` on Windows) and to allow arbitrary byte values (`0x00–0xFF`).

### 1.2 Buffered Bit-Level I/O (`BitWriter` / `BitReader`)
- Standard C++ file streams operate on whole bytes (`8` bits minimum), whereas Huffman codes have variable bit lengths (e.g., `2`, `5`, or `13` bits).
- `BitWriter` accumulates bits in a `uint8_t` (or `uint64_t`) bit buffer and writes to the stream only when a full byte is ready, with `flush()` zero-padding the final partial byte.
- Using a larger I/O buffer (e.g., 4 KB–64 KB chunks) reduces system call overhead compared to single-byte `get()`/`put()` calls.

### 1.3 Two-Pass Streaming vs. Loading Entire File into Memory
- **Pass 1:** Stream the file in chunks to compute `FrequencyTable` (`O(1)` memory: `256 × 8 bytes = 2 KB`).
- **Pass 2:** Rewind/reopen the file, stream chunks again, and write encoded bits directly to output.
- **Trade-off:** Reading the file twice avoids loading multi-hundred-MB files into RAM, keeping memory usage constant regardless of file size.

### 1.4 Sparse Frequency Header Design
- Instead of always writing all `256` frequency counts (`256 × 8 = 2,048` bytes), the header stores only non-zero entries (`9` bytes per unique byte).
- For ASCII text (~70–90 unique bytes), this saves ~1.2 KB per file compared to a fixed 256-entry table.

---

## 2. Efficiency of the Compression Technique

### 2.1 Time & Space Complexity
- **Frequency counting:** $O(n)$, where $n$ is the input file size in bytes.
- **Tree construction:** $O(k \log k)$ using a min-heap, where $k \le 256$ is the number of unique byte values (effectively $O(1)$).
- **Code generation:** $O(k)$ tree traversal.
- **Encoding & Decoding:** $O(n)$ (with average code length bounded by $O(\log k)$ per byte).
- **Space complexity:** $O(k)$ for the tree and code table (plus optional I/O buffer).

### 2.2 Compression Ratio & Theoretical Limits
- Huffman coding is **optimal among prefix-free symbol-by-symbol codes**, approaching the **Shannon entropy** $H(X) = -\sum p_i \log_2 p_i$ bits/byte.
- Because each symbol must map to an integer number of bits ($\ge 1$ bit), Huffman coding cannot compress below 1 bit per byte even for highly repetitive data (unlike LZ77/DEFLATE or arithmetic coding).

### 2.3 When Huffman Coding Performs Well vs. Poorly
- **Strong compression:** Plain text, source code, JSON/XML, and logs (skewed byte frequencies).
- **Poor / negative compression:**
  - **Very small files** (header overhead outweighs bit savings).
  - **Already-compressed or encrypted files** (`.zip`, `.jpg`, `.mp4`, random data), where byte frequencies are nearly uniform (~8 bits/byte entropy), causing the header to slightly increase total file size.

---

## 3. Benchmark Results

Measured using `build/huffman.exe` (`g++ -std=c++17 -O2`) on the files in `samples/`:

| Sample File | File Type | Original Size (B) | Compressed Size (B) | Compression Ratio | Space Savings (%) | Compress Time (ms) | Decompress Time (ms) |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `sample_text.txt` | Plain Text | 3,507 | 2,911 | 1.20:1 | 16.99% | 7.36 | 6.13 |
| `sample_code.cpp` | Source Code | 13,383 | 8,747 | 1.53:1 | 34.64% | 30.29 | 5.81 |
| `sample_repeat.txt` | Repetitive | 6,800 | 3,971 | 1.71:1 | 41.60% | 58.02 | 3.81 |
| `sample_binary.bin` | Binary | 112,992 | 78,770 | 1.43:1 | 30.29% | 66.06 | 10.82 |
