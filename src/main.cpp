#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <memory>
#include <queue>
#include <sstream>
#include <string>
#include <vector>

namespace {

struct Node {
    std::uint64_t frequency;
    unsigned char symbol;
    unsigned char minimum_symbol;
    std::size_t order;
    Node* left;
    Node* right;
    bool leaf() const { return left == nullptr && right == nullptr; }
};

struct LaterNode {
    bool operator()(const Node* a, const Node* b) const {
        if (a->frequency != b->frequency) return a->frequency > b->frequency;
        if (a->minimum_symbol != b->minimum_symbol) return a->minimum_symbol > b->minimum_symbol;
        return a->order > b->order;
    }
};

std::string symbol_name(unsigned char value) {
    if (value >= 32 && value <= 126 && value != '\\' && value != '\'')
        return std::string("'") + static_cast<char>(value) + "'";
    std::ostringstream result;
    result << "0x" << std::hex << std::uppercase << std::setw(2) << std::setfill('0')
           << static_cast<unsigned int>(value);
    return result.str();
}

void append_varint(std::vector<unsigned char>& output, std::uint64_t value) {
    while (value >= 0x80) {
        output.push_back(static_cast<unsigned char>((value & 0x7f) | 0x80));
        value >>= 7;
    }
    output.push_back(static_cast<unsigned char>(value));
}

std::vector<unsigned char> run_length_encode(const std::string& input) {
    std::vector<unsigned char> output;
    for (std::size_t start = 0; start < input.size();) {
        std::size_t end = start + 1;
        while (end < input.size() && input[end] == input[start]) ++end;
        append_varint(output, static_cast<std::uint64_t>(end - start));
        output.push_back(static_cast<unsigned char>(input[start]));
        start = end;
    }
    return output;
}

std::string hex_bytes(const std::vector<unsigned char>& bytes) {
    std::ostringstream result;
    for (std::size_t i = 0; i < bytes.size(); ++i) {
        if (i != 0) result << ' ';
        result << std::hex << std::uppercase << std::setw(2) << std::setfill('0')
               << static_cast<unsigned int>(bytes[i]);
    }
    return result.str();
}

void make_codes(const Node* node, const std::string& prefix, std::vector<std::string>& codes) {
    if (node->leaf()) {
        codes[node->symbol] = prefix.empty() ? "0" : prefix;
        return;
    }
    make_codes(node->left, prefix + '0', codes);
    make_codes(node->right, prefix + '1', codes);
}

std::vector<unsigned char> huffman_encode(const std::string& input, std::vector<std::string>& codes,
                                           std::uint64_t& bit_count) {
    std::uint64_t frequencies[256] = {};
    for (unsigned char symbol : input) ++frequencies[symbol];
    std::vector<std::unique_ptr<Node>> storage;
    std::priority_queue<Node*, std::vector<Node*>, LaterNode> queue;
    std::size_t order = 0;
    for (std::size_t symbol = 0; symbol < 256; ++symbol) {
        if (frequencies[symbol] == 0) continue;
        auto node = std::make_unique<Node>(Node{
            frequencies[symbol], static_cast<unsigned char>(symbol),
            static_cast<unsigned char>(symbol), order++, nullptr, nullptr
        });
        queue.push(node.get());
        storage.push_back(std::move(node));
    }
    std::vector<unsigned char> packed;
    bit_count = 0;
    if (queue.empty()) return packed;
    while (queue.size() > 1) {
        Node* left = queue.top(); queue.pop();
        Node* right = queue.top(); queue.pop();
        auto parent = std::make_unique<Node>(Node{
            left->frequency + right->frequency, 0,
            std::min(left->minimum_symbol, right->minimum_symbol), order++, left, right
        });
        Node* parent_pointer = parent.get();
        storage.push_back(std::move(parent));
        queue.push(parent_pointer);
    }

    make_codes(queue.top(), "", codes);
    unsigned char byte = 0;
    int bits_in_byte = 0;
    for (unsigned char symbol : input) {
        for (char bit : codes[symbol]) {
            byte = static_cast<unsigned char>((byte << 1) | (bit == '1' ? 1 : 0));
            ++bits_in_byte;
            ++bit_count;
            if (bits_in_byte == 8) {
                packed.push_back(byte);
                byte = 0;
                bits_in_byte = 0;
            }
        }
    }
    if (bits_in_byte != 0) {
        byte = static_cast<unsigned char>(byte << (8 - bits_in_byte));
        packed.push_back(byte);
    }
    return packed;
}

int run(std::istream& source) {
    std::string input((std::istreambuf_iterator<char>(source)), std::istreambuf_iterator<char>());
    if (source.bad()) {
        std::cerr << "compression-lab: failed while reading input\n";
        return 1;
    }
    const auto rle = run_length_encode(input);
    std::vector<std::string> codes(256);
    std::uint64_t bit_count = 0;
    const auto huffman = huffman_encode(input, codes, bit_count);
    std::cout << "Input bytes: " << input.size() << "\n";
    std::cout << "RLE bytes: " << rle.size() << " (count varint + byte per run): "
              << hex_bytes(rle) << "\n";
    std::cout << "Huffman data bits: " << bit_count << " (" << ((bit_count + 7) / 8) << " packed bytes)\n";
    std::cout << "Huffman codes:\n";
    for (std::size_t symbol = 0; symbol < codes.size(); ++symbol) {
        if (!codes[symbol].empty())
            std::cout << "  " << symbol_name(static_cast<unsigned char>(symbol)) << " "
                      << codes[symbol] << "\n";
    }
    std::cout << "Huffman bitstream (hex, high bits first): " << hex_bytes(huffman) << "\n";
    std::cout << "Note: Huffman code-table/header storage is excluded from its size estimate.\n";
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    if (argc == 2 && (std::string(argv[1]) == "--help" || std::string(argv[1]) == "-h")) {
        std::cout << "Usage: compression-lab [--help] [FILE|-]\n"
                     "Compare run-length and Huffman encodings; '-' or no file reads standard input.\n"
                     "No input files are modified.\n";
        return 0;
    }
    if (argc > 2) {
        std::cerr << "Usage: compression-lab [FILE|-]\n";
        return 2;
    }
    if (argc == 2 && std::string(argv[1]) != "-") {
        std::ifstream input(argv[1], std::ios::binary);
        if (!input) {
            std::cerr << "compression-lab: cannot open input file: " << argv[1] << '\n';
            return 1;
        }
        return run(input);
    }
    return run(std::cin);
}
