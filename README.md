# compression-lab

Compare educational run-length and Huffman encodings on text input.

## Features

- RLE encoding
- Huffman code table and bitstream
- encoded-size estimates (Huffman header excluded)
- no file overwrite.

## Requirements

C++17 compiler and CMake 3.16+.

## Installation

```sh
cmake -S . -B build
cmake --build build
```

## Usage

```sh
compression-lab --help
compression-lab sample.txt
```

## License

MIT. See [LICENSE](LICENSE).

## Author

Astafofo Labs: [GitHub](https://github.com/astafofo-labs)
