# Team Contributions

This project is developed collaboratively by **seven team members** using C++ and GitHub.

---

## Team Responsibilities

| Member | GitHub Username | Assigned Responsibility |
| --- | --- | --- |
| 1 | To be added | Huffman tree construction & tree/header serialization |
| 2 | To be added | Byte frequency calculation, CLI interface & compression metrics |
| 3 | medibrhanu86-droid | Huffman code table generation & edge-case handling (empty / single-byte files) |
| 4 | To be added | File compression pipeline (encoding + writing header & bitstream) |
| 5 | To be added | File decompression pipeline (reading header + decoding bitstream) |
| 6 | To be added | Bit-level binary file I/O (`BitWriter` / `BitReader`) & integration testing |
| 7 | To be added | Documentation, test coordination & File I/O / efficiency analysis (`docs/ANALYSIS.md`) |

---

## Collaboration Guidelines

- **Individual Accounts:** Every member must commit and open pull requests using their own GitHub account.
- **Shared Interfaces First:** Agree on shared header structs (`FrequencyTable`, `HuffmanNode`, binary file header format, and `BitWriter`/`BitReader` APIs) before parallel implementation begins.
- **Branch Naming:** Use descriptive feature branches off `main` (e.g., `feat/bit-io`, `feat/huffman-tree`, `feat/compressor`, `docs/analysis`). Never push directly to `main`.
- **Pull Requests & Code Review:** Submit a Pull Request (PR) for every change and require at least **1–2 peer reviews** before merging.
- **Commit Messages:** Write clear, meaningful commit messages (e.g., `feat: implement buffered BitWriter for binary output`).
- **Testing Before Merge:** Verify that the project compiles cleanly and all relevant tests pass before requesting a merge.
- **No Build Artifacts:** Never commit compiled binaries (`.exe`, `.o`, `.out`) or temporary compressed test outputs (enforced by `.gitignore`).

---

## Contribution Tracking

Individual contributions are tracked through:
- Commits and Pull Requests on GitHub
- Code reviews and issue discussions
- Unit/integration testing
- Technical documentation and performance analysis

> Each member is expected to understand the complete architecture of the project—including Huffman coding, binary file I/O, and compression efficiency—not only their assigned module.
