#pragma once

#include <cstdint>
#include <iosfwd>
#include <string>

enum class Format {
    Binary,
    Text
};

// В каждом файле записаны версия, формат и имя структуры.
class DataWriter {
private:
    std::ostream& output;
    Format format;

public:
    DataWriter(std::ostream& output, Format format, const std::string& type);
    void number(std::uint32_t value);
    void write(const std::string& value);
    void write(int value);
    void item(const std::string& value);
    bool endSequence();
    bool good() const;
};

class DataReader {
private:
    std::istream& input;
    Format format;
    bool valid = true;
    bool sequenceEnded = false;

public:
    DataReader(std::istream& input, Format format, const std::string& type);
    bool number(std::uint32_t& value);
    bool read(std::string& value);
    bool read(int& value);
    bool nextItem(std::string& value);
    bool sequenceComplete();
    bool atEnd();
};
