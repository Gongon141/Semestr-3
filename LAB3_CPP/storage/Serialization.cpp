#include "Serialization.h"

#include <algorithm>
#include <iomanip>
#include <istream>
#include <limits>
#include <ostream>

using namespace std;

namespace {

const char* signature(Format format) {
    if (format == Format::Binary) {
        return "LR3-B1\n";
    }
    return "LR3-T1\n";
}

}

DataWriter::DataWriter(ostream& stream, Format fileFormat, const string& type)
    : output(stream), format(fileFormat) {
    output << signature(format);
    write(type);
}

void DataWriter::number(uint32_t value) {
    if (format == Format::Text) {
        output << value << '\n';
        return;
    }
    // Четыре байта в одном порядке на любой машине, начиная с младшего.
    unsigned char bytes[4];
    for (unsigned i = 0; i < 4; i++) {
        bytes[i] = static_cast<unsigned char>(value >> (8 * i));
    }
    output.write(reinterpret_cast<const char*>(bytes), sizeof(bytes));
}

void DataWriter::write(const string& value) {
    if (format == Format::Text) {
        output << quoted(value) << '\n';
        return;
    }
    if (value.size() > numeric_limits<uint32_t>::max()) {
        output.setstate(ios::failbit);
        return;
    }
    number(static_cast<uint32_t>(value.size()));
    output.write(value.data(), static_cast<streamsize>(value.size()));
}

void DataWriter::write(int value) {
    if (format == Format::Text) {
        output << value << '\n';
        return;
    }
    number(static_cast<uint32_t>(value));
}

void DataWriter::item(const string& value) {
    number(1);
    write(value);
}

bool DataWriter::endSequence() {
    number(0);
    return good();
}

bool DataWriter::good() const {
    return static_cast<bool>(output);
}

DataReader::DataReader(istream& stream, Format fileFormat, const string& type)
    : input(stream), format(fileFormat) {
    char header[7];
    if (!input.read(header, sizeof(header)) || string(header, sizeof(header)) != signature(format)) {
        valid = false;
        return;
    }
    string storedType;
    valid = read(storedType) && storedType == type;
}

bool DataReader::number(uint32_t& value) {
    if (!valid) {
        return false;
    }
    if (format == Format::Text) {
        uint64_t parsed;
        if (!(input >> parsed) || parsed > numeric_limits<uint32_t>::max()) {
            return false;
        }
        value = static_cast<uint32_t>(parsed);
        return true;
    }

    unsigned char bytes[4];
    if (!input.read(reinterpret_cast<char*>(bytes), sizeof(bytes))) {
        return false;
    }
    value = 0;
    for (unsigned i = 0; i < 4; i++) {
        value |= static_cast<uint32_t>(bytes[i]) << (8 * i);
    }
    return true;
}

bool DataReader::read(string& value) {
    if (!valid) {
        return false;
    }
    if (format == Format::Text) {
        input >> ws;
        if (input.peek() != '"') {
            return false;
        }
        return static_cast<bool>(input >> quoted(value));
    }

    uint32_t length;
    if (!number(length)) {
        return false;
    }
    // Читаем частями. Ошибочная длина в заголовке не вызывает большое выделение памяти.
    value.clear();
    char buffer[4096];
    while (length > 0) {
        auto part = min(length, static_cast<uint32_t>(sizeof(buffer)));
        if (!input.read(buffer, part)) {
            return false;
        }
        value.append(buffer, part);
        length -= part;
    }
    return true;
}

bool DataReader::read(int& value) {
    if (!valid) {
        return false;
    }
    if (format == Format::Text) {
        return static_cast<bool>(input >> value);
    }

    uint32_t raw;
    if (!number(raw)) {
        return false;
    }

    // В бинарном формате значения таблиц записаны как знаковые 32-битные числа.
    int64_t decoded = raw;
    if (raw > 0x7fffffffu) {
        decoded -= 0x100000000LL;
    }
    value = static_cast<int>(decoded);
    return true;
}

bool DataReader::nextItem(string& value) {
    uint32_t marker;
    if (!number(marker)) {
        return false;
    }
    if (marker == 0) {
        sequenceEnded = true;
        return false;
    }
    return marker == 1 && read(value);
}

bool DataReader::sequenceComplete() {
    return sequenceEnded && atEnd();
}

bool DataReader::atEnd() {
    if (!valid || input.fail()) {
        return false;
    }
    if (format == Format::Text && !input.eof()) {
        input >> ws;
    }
    if (input.eof()) {
        return !input.fail();
    }
    return input.peek() == istream::traits_type::eof() && !input.fail();
}
