//
// Created by greye on 2/16/2025.
//
#include <catch2/catch_test_macros.hpp>
#include <codemorph/codemorph.hpp>

#include <span>
#include <stdexcept>
#include <vector>

TEST_CASE("hex_to_bytes converts hex string to byte vector correctly", "[hex_to_bytes]") {
    const std::string hex_input = "4F20A1";
    auto result = codemorph::hex_to_bytes(hex_input);

    REQUIRE(result.size() == 3);
    REQUIRE(result[0] == std::byte{0x4F});
    REQUIRE(result[1] == std::byte{0x20});
    REQUIRE(result[2] == std::byte{0xA1});
}

TEST_CASE("bytes_to_hex converts byte vector to hex string correctly", "[bytes_to_hex]") {
    std::vector bytes = {std::byte{0x4F}, std::byte{0x20}, std::byte{0xA1}};
    auto result = codemorph::bytes_to_hex(bytes);

    REQUIRE(result == "4F20A1");
}

TEST_CASE("int_to_bytes converts integer to byte vector correctly", "[int_to_bytes]") {
    constexpr int value = 12345;
    auto result = codemorph::int_to_bytes(value, 2);

    REQUIRE(result.size() == 2);
    REQUIRE(result[0] == std::byte{0x39});
    REQUIRE(result[1] == std::byte{0x30});
}

TEST_CASE("bytes_to_int converts byte vector to integer correctly", "[bytes_to_int]") {
    std::vector bytes = {std::byte{0x30}, std::byte{0x39}};
    const auto result = codemorph::bytes_to_int(bytes, 4);

    REQUIRE(result == 12345);
}

TEST_CASE("ascii_to_bcd converts ASCII string to BCD correctly", "[ascii_to_bcd]") {
    const std::string ascii = "1234";
    auto result = codemorph::ascii_to_bcd(ascii, codemorph::FieldPadding::NONE);

    REQUIRE(result.size() == 2);
    REQUIRE(result[0] == std::byte{0x12});
    REQUIRE(result[1] == std::byte{0x34});
}

TEST_CASE("Decoders reject a width past the source span and keep the index", "[bounds]") {
    const std::vector<std::byte> packed{std::byte{0xF1}, std::byte{0xF2}};
    const std::span<const std::byte> source{packed};
    std::size_t index = 1;

    REQUIRE_THROWS_AS(codemorph::bytes_to_hex(source, index, 2), std::out_of_range);
    REQUIRE_THROWS_AS(codemorph::bytes_to_int(source, index, 4), std::out_of_range);
    REQUIRE_THROWS_AS(codemorph::bcd_to_int(source, index, 4), std::out_of_range);
    REQUIRE_THROWS_AS(codemorph::bcd_to_ascii(source, index, codemorph::FieldPadding::LEFT, 3), std::out_of_range);
    REQUIRE_THROWS_AS(codemorph::bytes_to_ascii(source, index, 2), std::out_of_range);
    REQUIRE_THROWS_AS(codemorph::ebcdic_to_ascii(source, index, 2), std::out_of_range);
    REQUIRE_THROWS_AS(codemorph::ebcdic_to_ascii_visa(source, index, 2), std::out_of_range);
    REQUIRE_THROWS_AS(codemorph::ebcdic_to_int(source, index, 2), std::out_of_range);
    REQUIRE(index == 1);

    REQUIRE_THROWS_AS(codemorph::bytes_to_int(source, 6), std::out_of_range);
    REQUIRE_THROWS_AS(codemorph::bcd_to_int(source, 6), std::out_of_range);
    REQUIRE_THROWS_AS(codemorph::bcd_to_ascii(source, codemorph::FieldPadding::NONE, 5), std::out_of_range);
    REQUIRE_THROWS_AS(codemorph::bytes_to_ascii(source, 3), std::out_of_range);
    REQUIRE_THROWS_AS(codemorph::ebcdic_to_ascii(source, 3), std::out_of_range);
    REQUIRE_THROWS_AS(codemorph::ebcdic_to_ascii_visa(source, 3), std::out_of_range);
    REQUIRE_THROWS_AS(codemorph::ebcdic_to_int(source, 3), std::out_of_range);
}

TEST_CASE("Decoders reject an index past the source span", "[bounds]") {
    const std::vector<std::byte> packed{std::byte{0x12}};
    std::size_t index = 2;
    REQUIRE_THROWS_AS(codemorph::bytes_to_hex(packed, index, 0), std::out_of_range);
    REQUIRE_THROWS_AS(codemorph::bcd_to_int(packed, index, 2), std::out_of_range);
    REQUIRE(index == 2);
}

TEST_CASE("Integer decoders accept the largest value and reject the next one", "[bounds][overflow]") {
    const auto bcd_max = codemorph::hex_to_bytes("2147483647");
    const auto bcd_over = codemorph::hex_to_bytes("2147483648");
    REQUIRE(codemorph::bcd_to_int(bcd_max, 10) == 2147483647);
    REQUIRE_THROWS_AS(codemorph::bcd_to_int(bcd_over, 10), std::out_of_range);

    // Leading zeros do not count against the limit.
    const auto bcd_wide = codemorph::hex_to_bytes("000000000000000000001234");
    REQUIRE(codemorph::bcd_to_int(bcd_wide, 24) == 1234);

    const auto bin_max = codemorph::hex_to_bytes("7FFFFFFF");
    const auto bin_over = codemorph::hex_to_bytes("80000000");
    const auto bin_wide = codemorph::hex_to_bytes("000000000000000102");
    REQUIRE(codemorph::bytes_to_int(bin_max, 8) == 2147483647);
    REQUIRE_THROWS_AS(codemorph::bytes_to_int(bin_over, 8), std::out_of_range);
    REQUIRE(codemorph::bytes_to_int(bin_wide, 18) == 258);

    const auto ebcdic_max = codemorph::ascii_to_ebcdic("9223372036854775807");
    const auto ebcdic_over = codemorph::ascii_to_ebcdic("9223372036854775808");
    REQUIRE(codemorph::ebcdic_to_int(ebcdic_max, 19) == 9223372036854775807LL);
    REQUIRE_THROWS_AS(codemorph::ebcdic_to_int(ebcdic_over, 19), std::out_of_range);
}

TEST_CASE("bcd_to_ascii converts BCD to ASCII string correctly", "[bcd_to_ascii]") {
    std::vector bcd = {std::byte{0x12}, std::byte{0x34}};
    auto result = codemorph::bcd_to_ascii(bcd, codemorph::FieldPadding::NONE, 4);

    REQUIRE(result == "1234");
}

TEST_CASE("ascii_to_ebcdic and ebcdic_to_ascii roundtrip", "[ascii_to_ebcdic][ebcdic_to_ascii]") {
    std::string text = "AB";
    std::vector<std::byte> buffer(2);
    size_t index = 0;

    codemorph::ascii_to_ebcdic(text, buffer, index);

    index = 0;
    std::string result = codemorph::ebcdic_to_ascii(buffer, index, 2);

    REQUIRE(result == text);
}

TEST_CASE("bcd_to_int with index converts BCD to integer correctly", "[bcd_to_int]") {
    std::vector bcd = {std::byte{0x12}, std::byte{0x34}};
    size_t index = 0;
    int32_t result = codemorph::bcd_to_int(bcd, index, 4);

    REQUIRE(result == 1234);
    REQUIRE(index == 2);
}

TEST_CASE("bcd_to_int without index converts BCD to integer correctly", "[bcd_to_int]") {
    std::vector bcd = {std::byte{0x12}, std::byte{0x34}};
    int result = codemorph::bcd_to_int(bcd, 4);

    REQUIRE(result == 1234);
}

TEST_CASE("int_to_bcd uint64_t converts small values correctly", "[int_to_bcd][uint64]") {
    auto result = codemorph::int_to_bcd(uint64_t{1234}, 4);

    REQUIRE(result.size() == 2);
    REQUIRE(result[0] == std::byte{0x12});
    REQUIRE(result[1] == std::byte{0x34});
}

TEST_CASE("int_to_bcd uint64_t converts PAN correctly", "[int_to_bcd][uint64]") {
    auto result = codemorph::int_to_bcd(uint64_t{4761739001010010}, 16);

    REQUIRE(result.size() == 8);
    REQUIRE(result[0] == std::byte{0x47});
    REQUIRE(result[1] == std::byte{0x61});
    REQUIRE(result[2] == std::byte{0x73});
    REQUIRE(result[3] == std::byte{0x90});
    REQUIRE(result[4] == std::byte{0x01});
    REQUIRE(result[5] == std::byte{0x01});
    REQUIRE(result[6] == std::byte{0x00});
    REQUIRE(result[7] == std::byte{0x10});
}

TEST_CASE("int_to_bcd uint64_t pads with zeros correctly", "[int_to_bcd][uint64]") {
    auto result = codemorph::int_to_bcd(uint64_t{840}, 4);

    REQUIRE(result.size() == 2);
    REQUIRE(result[0] == std::byte{0x08});
    REQUIRE(result[1] == std::byte{0x40});
}

TEST_CASE("bcd_to_uint64 converts BCD to uint64 correctly", "[bcd_to_uint64]") {
    std::vector bcd = {std::byte{0x47}, std::byte{0x61}, std::byte{0x73}, std::byte{0x90},
                       std::byte{0x01}, std::byte{0x01}, std::byte{0x00}, std::byte{0x10}};
    uint64_t result = codemorph::bcd_to_uint64(bcd, 16);

    REQUIRE(result == 4761739001010010ULL);
}

TEST_CASE("int_to_bcd and bcd_to_uint64 roundtrip", "[int_to_bcd][bcd_to_uint64][roundtrip]") {
    constexpr uint64_t original = 5425233430109903ULL;
    auto bcd = codemorph::int_to_bcd(original, 16);
    uint64_t recovered = codemorph::bcd_to_uint64(bcd, 16);

    REQUIRE(recovered == original);
}

TEST_CASE("bcd_to_ascii with index converts BCD to ASCII correctly", "[bcd_to_ascii]") {
    std::vector bcd = {std::byte{0x12}, std::byte{0x34}};
    size_t index = 0;
    std::string result = codemorph::bcd_to_ascii(bcd, index, codemorph::FieldPadding::NONE, 4);

    REQUIRE(result == "1234");
    REQUIRE(index == 2);
}

TEST_CASE("bcd_to_ascii without index converts BCD to ASCII correctly", "[bcd_to_ascii]") {
    std::vector bcd = {std::byte{0x12}, std::byte{0x34}};
    std::string result = codemorph::bcd_to_ascii(bcd, codemorph::FieldPadding::NONE, 4);

    REQUIRE(result == "1234");
}

TEST_CASE("bytes_to_ascii with index converts bytes to ASCII correctly", "[bytes_to_ascii]") {
    std::vector bytes = {std::byte{'A'}, std::byte{'B'}};
    size_t index = 0;
    std::string result = codemorph::bytes_to_ascii(bytes, index, 2);

    REQUIRE(result == "AB");
    REQUIRE(index == 2);
}

TEST_CASE("bytes_to_ascii without index converts bytes to ASCII correctly", "[bytes_to_ascii]") {
    std::vector bytes = {std::byte{'A'}, std::byte{'B'}};
    std::string result = codemorph::bytes_to_ascii(bytes, 2);

    REQUIRE(result == "AB");
}

TEST_CASE("ebcdic_to_ascii with index converts EBCDIC to ASCII correctly", "[ebcdic_to_ascii]") {
    std::vector ebcdic = {std::byte{0xC1}, std::byte{0xC2}}; // EBCDIC for "AB"
    size_t index = 0;
    std::string result = codemorph::ebcdic_to_ascii(ebcdic, index, 2);

    REQUIRE(result == "AB");
    REQUIRE(index == 2);
}

TEST_CASE("ebcdic_to_ascii without index converts EBCDIC to ASCII correctly", "[ebcdic_to_ascii]") {
    std::vector ebcdic = {std::byte{0xC1}, std::byte{0xC2}}; // EBCDIC for "AB"
    std::string result = codemorph::ebcdic_to_ascii(ebcdic, 2);

    REQUIRE(result == "AB");
}
