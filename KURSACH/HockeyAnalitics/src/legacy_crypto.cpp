#include "crypto.h"

#include <QByteArrayView>
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <limits>

using namespace std;

namespace {

constexpr int32_t NonceSize = 12;
constexpr int32_t TagSize = 16;
constexpr int32_t BlockSize = 64;
constexpr int32_t PolyBlockSize = 16;
constexpr int64_t MaximumMessageSize =
    static_cast<int64_t>(numeric_limits<uint32_t>::max()) * BlockSize;

using ChaChaState = array<uint32_t, 16>;
using ChaChaBlock = array<uint8_t, BlockSize>;

uint32_t read32(const uint8_t *bytes)
{
    return uint32_t(bytes[0]) | (uint32_t(bytes[1]) << 8)
        | (uint32_t(bytes[2]) << 16) | (uint32_t(bytes[3]) << 24);
}

void write32(uint8_t *bytes, uint32_t value)
{
    for (uint32_t i = 0; i < 4; ++i)
        bytes[i] = static_cast<uint8_t>(value >> (8 * i));
}

void write64(uint8_t *bytes, uint64_t value)
{
    for (uint32_t i = 0; i < 8; ++i)
        bytes[i] = static_cast<uint8_t>(value >> (8 * i));
}

uint32_t rotateLeft(uint32_t value, uint32_t bits)
{
    return (value << bits) | (value >> (32 - bits));
}

// RFC 8439, section 2.1.
void quarterRound(ChaChaState &s, uint32_t a, uint32_t b,
                  uint32_t c, uint32_t d)
{
    s[a] += s[b];
    s[d] = rotateLeft(s[d] ^ s[a], 16);
    s[c] += s[d];
    s[b] = rotateLeft(s[b] ^ s[c], 12);
    s[a] += s[b];
    s[d] = rotateLeft(s[d] ^ s[a], 8);
    s[c] += s[d];
    s[b] = rotateLeft(s[b] ^ s[c], 7);
}

ChaChaBlock chachaBlock(QByteArrayView key, QByteArrayView nonce, uint32_t counter)
{
    ChaChaState initial{0x61707865, 0x3320646e, 0x79622d32, 0x6b206574};
    const auto *keyBytes = reinterpret_cast<const uint8_t *>(key.data());
    const auto *nonceBytes = reinterpret_cast<const uint8_t *>(nonce.data());
    for (uint32_t i = 0; i < 8; ++i)
        initial[4 + i] = read32(keyBytes + 4 * i);
    initial[12] = counter;
    for (uint32_t i = 0; i < 3; ++i)
        initial[13 + i] = read32(nonceBytes + 4 * i);

    auto state = initial;
    for (uint32_t round = 0; round < 10; ++round) {
        quarterRound(state, 0, 4, 8, 12);
        quarterRound(state, 1, 5, 9, 13);
        quarterRound(state, 2, 6, 10, 14);
        quarterRound(state, 3, 7, 11, 15);
        quarterRound(state, 0, 5, 10, 15);
        quarterRound(state, 1, 6, 11, 12);
        quarterRound(state, 2, 7, 8, 13);
        quarterRound(state, 3, 4, 9, 14);
    }

    ChaChaBlock output{};
    for (uint32_t i = 0; i < state.size(); ++i)
        write32(output.data() + 4 * i, state[i] + initial[i]);
    return output;
}

QByteArray applyKeystream(QByteArrayView input, QByteArrayView key, QByteArrayView nonce)
{
    QByteArray output(input.size(), Qt::Uninitialized);
    uint32_t counter = 1;
    const auto *inputBytes = reinterpret_cast<const uint8_t *>(input.data());
    auto *outputBytes = reinterpret_cast<uint8_t *>(output.data());

    for (int64_t offset = 0; offset < input.size(); offset += BlockSize) {
        const auto block = chachaBlock(key, nonce, counter++);
        const auto count = min<int64_t>(BlockSize, input.size() - offset);
        for (int64_t i = 0; i < count; ++i)
            outputBytes[offset + i] = inputBytes[offset + i] ^ block[i];
    }
    return output;
}

// Poly1305 arithmetic modulo 2^130 - 5, using five 26-bit limbs.
class Poly1305 {
public:
    explicit Poly1305(const uint8_t *key)
    {
        r_[0] = read32(key) & 0x3ffffff;
        r_[1] = (read32(key + 3) >> 2) & 0x3ffff03;
        r_[2] = (read32(key + 6) >> 4) & 0x3ffc0ff;
        r_[3] = (read32(key + 9) >> 6) & 0x3f03fff;
        r_[4] = (read32(key + 12) >> 8) & 0x00fffff;
        for (uint32_t i = 0; i < pad_.size(); ++i)
            pad_[i] = read32(key + 16 + 4 * i);
    }

    void absorbPadded(QByteArrayView bytes)
    {
        const auto *data = reinterpret_cast<const uint8_t *>(bytes.data());
        int64_t left = bytes.size();
        while (left >= PolyBlockSize) {
            absorbBlock(data);
            data += PolyBlockSize;
            left -= PolyBlockSize;
        }
        if (left > 0) {
            array<uint8_t, PolyBlockSize> last{};
            memcpy(last.data(), data, left);
            absorbBlock(last.data());
        }
    }

    void absorbBlock(const uint8_t *block)
    {
        h_[0] += read32(block) & LimbMask;
        h_[1] += (read32(block + 3) >> 2) & LimbMask;
        h_[2] += (read32(block + 6) >> 4) & LimbMask;
        h_[3] += (read32(block + 9) >> 6) & LimbMask;
        h_[4] += (read32(block + 12) >> 8) | (uint64_t{1} << 24);

        array<uint64_t, 5> product{};
        for (uint32_t i = 0; i < h_.size(); ++i) {
            for (uint32_t j = 0; j < r_.size(); ++j) {
                const auto power = i + j;
                if (power < product.size())
                    product[power] += h_[i] * r_[j];
                else
                    product[power - product.size()] += 5 * h_[i] * r_[j];
            }
        }

        for (uint32_t i = 0; i < 4; ++i) {
            product[i + 1] += product[i] >> 26;
            h_[i] = product[i] & LimbMask;
        }
        h_[4] = product[4] & LimbMask;
        h_[0] += 5 * (product[4] >> 26);
        h_[1] += h_[0] >> 26;
        h_[0] &= LimbMask;
    }

    QByteArray tag()
    {
        for (uint32_t i = 1; i < 4; ++i) {
            h_[i + 1] += h_[i] >> 26;
            h_[i] &= LimbMask;
        }
        h_[0] += 5 * (h_[4] >> 26);
        h_[4] &= LimbMask;
        h_[1] += h_[0] >> 26;
        h_[0] &= LimbMask;

        // Select h - (2^130 - 5) only if that subtraction did not underflow.
        auto reduced = h_;
        reduced[0] += 5;
        for (uint32_t i = 0; i < 4; ++i) {
            reduced[i + 1] += reduced[i] >> 26;
            reduced[i] &= LimbMask;
        }
        reduced[4] -= uint64_t{1} << 26;
        const auto keepOriginal = uint64_t{0} - (reduced[4] >> 63);
        for (uint32_t i = 0; i < h_.size(); ++i)
            h_[i] = (h_[i] & keepOriginal) | (reduced[i] & ~keepOriginal);

        array<uint32_t, 4> words{
            static_cast<uint32_t>(h_[0] | (h_[1] << 26)),
            static_cast<uint32_t>((h_[1] >> 6) | (h_[2] << 20)),
            static_cast<uint32_t>((h_[2] >> 12) | (h_[3] << 14)),
            static_cast<uint32_t>((h_[3] >> 18) | (h_[4] << 8))
        };

        QByteArray result(TagSize, Qt::Uninitialized);
        auto *out = reinterpret_cast<uint8_t *>(result.data());
        uint64_t sum = 0;
        for (uint32_t i = 0; i < words.size(); ++i) {
            sum = uint64_t(words[i]) + pad_[i] + (sum >> 32);
            write32(out + 4 * i, static_cast<uint32_t>(sum));
        }
        return result;
    }

private:
    static constexpr uint64_t LimbMask = (uint64_t{1} << 26) - 1;
    array<uint64_t, 5> h_{};
    array<uint64_t, 5> r_{};
    array<uint32_t, 4> pad_{};
};

// RFC 8439, section 2.8. The header is authenticated as associated data.
QByteArray authenticationTag(QByteArrayView key, QByteArrayView nonce,
                             QByteArrayView header, QByteArrayView ciphertext)
{
    const auto firstBlock = chachaBlock(key, nonce, 0);
    Poly1305 poly(firstBlock.data());
    poly.absorbPadded(header);
    poly.absorbPadded(ciphertext);

    array<uint8_t, PolyBlockSize> lengths{};
    write64(lengths.data(), static_cast<uint64_t>(header.size()));
    write64(lengths.data() + 8, static_cast<uint64_t>(ciphertext.size()));
    poly.absorbBlock(lengths.data());
    return poly.tag();
}

bool tagsMatch(QByteArrayView first, QByteArrayView second)
{
    uint32_t difference = 0;
    for (int32_t i = 0; i < TagSize; ++i)
        difference |= static_cast<uint8_t>(first[i]) ^ static_cast<uint8_t>(second[i]);
    return difference == 0;
}

} // namespace

namespace Crypto {

optional<QByteArray> openLegacy(QByteArrayView packet, const QByteArray &key, const QByteArray &context)
{
    if (key.size() != 32 || packet.size() < NonceSize + TagSize
        || packet.size() - NonceSize - TagSize > MaximumMessageSize)
        return nullopt;
    const auto nonce = packet.first(NonceSize);
    const auto encrypted = packet.sliced(NonceSize, packet.size() - NonceSize - TagSize);
    if (!tagsMatch(authenticationTag(key, nonce, context, encrypted), packet.last(TagSize)))
        return nullopt;
    return applyKeystream(encrypted, key, nonce);
}

} // namespace Crypto
