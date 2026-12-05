# Huffman File Compression Tool

A C++ application for lossless file compression and decompression using the **Huffman Coding** algorithm, accompanied by an analysis of binary file I/O design choices and compression efficiency.

---

## About the Project

This project implements **Huffman Coding**, a lossless data compression technique that assigns shorter variable-length binary codes to frequently occurring bytes and longer codes to less frequent bytes.

By operating at the raw byte level (`0–255`), the tool supports both text and binary files and restores compressed files to their exact original state without any data loss.

---

## Project Objectives

- Understand and implement the Huffman Coding algorithm in modern C++.
- Compute byte frequencies and construct an optimal prefix-free Huffman tree.
- Generate variable-length binary codes for each byte value.
- Compress and decompress arbitrary files losslessly, including edge cases (empty files, single-symbol files, and EOF bit padding).
- Perform efficient buffered binary and bit-level file I/O.
- Measure compression ratio, space savings, and execution time across different file types.
- Discuss implementation choices for file I/O operations and evaluate the efficiency and limitations of Huffman coding.

---

## Main Features

- **Lossless File Compression:** Encodes input files using Huffman codes and writes a compact binary header + bitstream.
- **Exact File Decompression:** Parses the stored header/frequency table and decodes the bitstream back to the original file.
- **Bit-Level Binary File I/O:** Buffered `BitWriter` and `BitReader` utilities for packing/unpacking variable-length bit codes.
- **Compression Metrics:** Reports original size, compressed size, compression ratio, space savings (`%`), and elapsed time.
- **Multi-Format Testing:** Tested against plain text, source code, repetitive data, and binary/already-compressed files.

---

## Technologies

- **Language:** C++ (C++17)
- **Concepts:** Data Structures & Algorithms (Priority Queues, Binary Trees), Huffman Coding, Bitwise Operations
- **I/O:** Binary File I/O (`std::ifstream` / `std::ofstream` with `std::ios::binary`)
- **Version Control:** Git & GitHub

---

## Project Structure

```text
huffman-file-compressor/
├── src/          # C++ header and source files
├── tests/        # Unit and integration tests
├── docs/         # Implementation choices (File I/O) and efficiency analysis
├── samples/      # Sample input files for benchmarking and testing
├── CONTRIBUTIONS.md
├── README.md
└── .gitignore
```

- See [docs/](docs/) (specifically `docs/ANALYSIS.md`, to be added during implementation) for the detailed discussion on **file I/O implementation choices** and **compression efficiency**.

---

## Team Members

This project is developed collaboratively by a 7-member team.
See [CONTRIBUTIONS.md](CONTRIBUTIONS.md) for team responsibilities, member details, and Git workflow guidelines.

---

## How to Run

Build and execution instructions will be finalized once the core source files are implemented in `src/`.

*(Expected compilation example using `g++`)*:
```bash
g++ -std=c++17 -O2 src/*.cpp -o build/huffman
```

---

## Project Goal

To deliver a reliable, well-structured C++ lossless file compression tool alongside a clear engineering analysis of its binary file I/O design and compression efficiency.
