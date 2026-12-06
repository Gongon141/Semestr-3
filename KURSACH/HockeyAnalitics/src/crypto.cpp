#include "crypto.h"

#include <QPasswordDigestor>
#include <QRandomGenerator>
#include <QtEndian>
#include <algorithm>
#include <array>
#include <cstring>
#include <limits>
#include <stdexcept>

using namespace std;

namespace {

constexpr int32_t KeySize = 32;
constexpr int32_t BlockSize = 16;
constexpr int32_t NonceSize = 12;
constexpr int32_t TagSize = 16;
constexpr int32_t Rounds = 14;
constexpr int32_t PbkdfIterations = 600000;
constexpr int64_t MaxMessageSize =
    (int64_t{numeric_limits<uint32_t>::max()} - 1) * BlockSize;

using Block = array<uint8_t, BlockSize>;

// Таблица подстановки AES из FIPS 197.
constexpr array<uint8_t, 256> SBox{
    0x63,0x7c,0x77,0x7b,0xf2,0x6b,0x6f,0xc5,0x30,0x01,0x67,0x2b,0xfe,0xd7,0xab,0x76,
    0xca,0x82,0xc9,0x7d,0xfa,0x59,0x47,0xf0,0xad,0xd4,0xa2,0xaf,0x9c,0xa4,0x72,0xc0,
    0xb7,0xfd,0x93,0x26,0x36,0x3f,0xf7,0xcc,0x34,0xa5,0xe5,0xf1,0x71,0xd8,0x31,0x15,
    0x04,0xc7,0x23,0xc3,0x18,0x96,0x05,0x9a,0x07,0x12,0x80,0xe2,0xeb,0x27,0xb2,0x75,
    0x09,0x83,0x2c,0x1a,0x1b,0x6e,0x5a,0xa0,0x52,0x3b,0xd6,0xb3,0x29,0xe3,0x2f,0x84,
    0x53,0xd1,0x00,0xed,0x20,0xfc,0xb1,0x5b,0x6a,0xcb,0xbe,0x39,0x4a,0x4c,0x58,0xcf,
    0xd0,0xef,0xaa,0xfb,0x43,0x4d,0x33,0x85,0x45,0xf9,0x02,0x7f,0x50,0x3c,0x9f,0xa8,
    0x51,0xa3,0x40,0x8f,0x92,0x9d,0x38,0xf5,0xbc,0xb6,0xda,0x21,0x10,0xff,0xf3,0xd2,
    0xcd,0x0c,0x13,0xec,0x5f,0x97,0x44,0x17,0xc4,0xa7,0x7e,0x3d,0x64,0x5d,0x19,0x73,
    0x60,0x81,0x4f,0xdc,0x22,0x2a,0x90,0x88,0x46,0xee,0xb8,0x14,0xde,0x5e,0x0b,0xdb,
    0xe0,0x32,0x3a,0x0a,0x49,0x06,0x24,0x5c,0xc2,0xd3,0xac,0x62,0x91,0x95,0xe4,0x79,
    0xe7,0xc8,0x37,0x6d,0x8d,0xd5,0x4e,0xa9,0x6c,0x56,0xf4,0xea,0x65,0x7a,0xae,0x08,
    0xba,0x78,0x25,0x2e,0x1c,0xa6,0xb4,0xc6,0xe8,0xdd,0x74,0x1f,0x4b,0xbd,0x8b,0x8a,
    0x70,0x3e,0xb5,0x66,0x48,0x03,0xf6,0x0e,0x61,0x35,0x57,0xb9,0x86,0xc1,0x1d,0x9e,
    0xe1,0xf8,0x98,0x11,0x69,0xd9,0x8e,0x94,0x9b,0x1e,0x87,0xe9,0xce,0x55,0x28,0xdf,
    0x8c,0xa1,0x89,0x0d,0xbf,0xe6,0x42,0x68,0x41,0x99,0x2d,0x0f,0xb0,0x54,0xbb,0x16
};

uint8_t timesTwo(uint8_t byte)
{
    return static_cast<uint8_t>((byte << 1) ^ (0x1b & -(byte >> 7)));
}

void shiftRows(Block &state)
{
    const auto previous = state;
    for (int32_t row = 1; row < 4; ++row)
        for (int32_t column = 0; column < 4; ++column)
            state[4 * column + row] = previous[4 * ((column + row) % 4) + row];
}

void mixColumns(Block &state)
{
    for (int32_t column = 0; column < 4; ++column) {
        auto *bytes = state.data() + 4 * column;
        const uint8_t first = bytes[0];
        const uint8_t sum = bytes[0] ^ bytes[1] ^ bytes[2] ^ bytes[3];
        for (int32_t i = 0; i < 3; ++i)
            bytes[i] ^= sum ^ timesTwo(bytes[i] ^ bytes[i + 1]);
        bytes[3] ^= sum ^ timesTwo(bytes[3] ^ first);
    }
}

class Aes256 {
public:
    explicit Aes256(const QByteArray &key)
    {
        memcpy(roundKeys_.data(), key.constData(), KeySize);
        uint8_t roundConstant = 1;
        for (int32_t offset = KeySize; offset < (Rounds + 1) * BlockSize; offset += 4) {
            array<uint8_t, 4> word{};
            copy_n(roundKeys_.data() + offset - 4, 4, word.begin());
            if (offset % KeySize == 0) {
                rotate(word.begin(), word.begin() + 1, word.end());
                for (auto &byte : word)
                    byte = SBox[byte];
                word[0] ^= roundConstant;
                roundConstant = timesTwo(roundConstant);
            } else if (offset % KeySize == 16) {
                for (auto &byte : word)
                    byte = SBox[byte];
            }
            for (int32_t i = 0; i < 4; ++i)
                roundKeys_[offset + i] = roundKeys_[offset - KeySize + i] ^ word[i];
        }
    }

    Block encryptBlock(Block state) const
    {
        addRoundKey(state, 0);
        for (int32_t round = 1; round <= Rounds; ++round) {
            for (auto &byte : state)
                byte = SBox[byte];
            shiftRows(state);
            if (round != Rounds)
                mixColumns(state);
            addRoundKey(state, round);
        }
        return state;
    }

private:
    void addRoundKey(Block &state, int32_t round) const
    {
        for (int32_t i = 0; i < BlockSize; ++i)
            state[i] ^= roundKeys_[round * BlockSize + i];
    }

    array<uint8_t, (Rounds + 1) * BlockSize> roundKeys_{};
};

struct FieldElement {
    uint64_t high = 0;
    uint64_t low = 0;
};

FieldElement asField(const Block &block)
{
    return {qFromBigEndian<uint64_t>(block.data()),
            qFromBigEndian<uint64_t>(block.data() + 8)};
}

// Умножение GHASH в поле GF(2^128) по NIST SP 800-38D.
FieldElement multiply(FieldElement left, FieldElement right)
{
    FieldElement product;
    for (const uint64_t half : {left.high, left.low}) {
        for (int32_t i = 63; i >= 0; --i) {
            const uint64_t mask = uint64_t{0} - ((half >> i) & 1);
            product.high ^= right.high & mask;
            product.low ^= right.low & mask;
            const uint64_t reduction = uint64_t{0} - (right.low & 1);
            right.low = (right.low >> 1) | (right.high << 63);
            right.high = (right.high >> 1) ^ (0xe100000000000000ULL & reduction);
        }
    }
    return product;
}

FieldElement hashPadded(QByteArrayView input, const FieldElement &key, FieldElement running)
{
    for (int64_t offset = 0; offset < input.size(); offset += BlockSize) {
        Block bytes{};
        const auto count = min<int64_t>(BlockSize, input.size() - offset);
        memcpy(bytes.data(), input.data() + offset, count);
        const auto block = asField(bytes);
        running = multiply({running.high ^ block.high, running.low ^ block.low}, key);
    }
    return running;
}

// Для 96-битного nonce начальный блок J0 оканчивается числом 1 в big-endian.
Block initialCounter(QByteArrayView nonce)
{
    Block counter{};
    memcpy(counter.data(), nonce.data(), NonceSize);
    counter.back() = 1;
    return counter;
}

QByteArray applyCounterMode(const Aes256 &aes, Block counter, QByteArrayView input)
{
    QByteArray output(input.size(), Qt::Uninitialized);
    auto *bytes = reinterpret_cast<uint8_t *>(output.data());
    uint32_t counterValue = 1;
    for (int64_t offset = 0; offset < input.size(); offset += BlockSize) {
        qToBigEndian(++counterValue, counter.data() + NonceSize);
        const auto stream = aes.encryptBlock(counter);
        const auto count = min<int64_t>(BlockSize, input.size() - offset);
        for (int64_t i = 0; i < count; ++i)
            bytes[offset + i] = static_cast<uint8_t>(input[offset + i]) ^ stream[i];
    }
    return output;
}

Block authenticationTag(const Aes256 &aes, const Block &counter,
                        QByteArrayView context, QByteArrayView ciphertext)
{
    const auto hashKey = asField(aes.encryptBlock(Block{}));
    const auto aadHash = hashPadded(context, hashKey, {});
    const auto dataHash = hashPadded(ciphertext, hashKey, aadHash);
    const auto mask = asField(aes.encryptBlock(counter));
    const auto hash = multiply({dataHash.high ^ (uint64_t(context.size()) * 8),
                                dataHash.low ^ (uint64_t(ciphertext.size()) * 8)}, hashKey);
    Block tag{};
    qToBigEndian(hash.high ^ mask.high, tag.data());
    qToBigEndian(hash.low ^ mask.low, tag.data() + 8);
    return tag;
}

bool validSizes(const QByteArray &key, int64_t messageSize, int64_t contextSize)
{
    return key.size() == KeySize && messageSize <= MaxMessageSize
        && uint64_t(contextSize) <= numeric_limits<uint64_t>::max() / 8;
}

} // namespace

namespace Crypto {

QByteArray randomBytes(int32_t size)
{
    QByteArray bytes(size, Qt::Uninitialized);
    for (char &byte : bytes)
        byte = static_cast<char>(QRandomGenerator::system()->bounded(256));
    return bytes;
}

QByteArray loginKey(const QString &login, const QString &password, const QByteArray &salt)
{
    return QPasswordDigestor::deriveKeyPbkdf2(
        QCryptographicHash::Sha256, password.toUtf8(), salt + login.toUtf8(),
        PbkdfIterations, KeySize);
}

QByteArray seal(const QByteArray &plain, const QByteArray &key, const QByteArray &context)
{
    if (!validSizes(key, plain.size(), context.size()))
        throw runtime_error("Некорректный ключ или размер данных.");
    const auto nonce = randomBytes(NonceSize);
    const auto counter = initialCounter(nonce);
    const Aes256 aes(key);
    const auto ciphertext = applyCounterMode(aes, counter, plain);
    const auto tag = authenticationTag(aes, counter, context, ciphertext);
    return nonce + ciphertext + QByteArray(reinterpret_cast<const char *>(tag.data()), TagSize);
}

optional<QByteArray> open(QByteArrayView packet, const QByteArray &key, const QByteArray &context)
{
    if (packet.size() < NonceSize + TagSize
        || !validSizes(key, packet.size() - NonceSize - TagSize, context.size()))
        return nullopt;
    const auto counter = initialCounter(packet.first(NonceSize));
    const auto ciphertext = packet.sliced(NonceSize, packet.size() - NonceSize - TagSize);
    const auto storedTag = packet.last(TagSize);
    const Aes256 aes(key);
    const auto expectedTag = authenticationTag(aes, counter, context, ciphertext);
    uint32_t difference = 0;
    for (int32_t i = 0; i < TagSize; ++i)
        difference |= expectedTag[i] ^ static_cast<uint8_t>(storedTag[i]);
    if (difference != 0)
        return nullopt;
    return applyCounterMode(aes, counter, ciphertext);
}

} // namespace Crypto
