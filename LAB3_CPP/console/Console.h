#pragma once

#include <iosfwd>
#include <string>

// Запускает команды над одной пустой структурой. false означает неизвестное имя.
bool runConsole(const std::string& name, std::istream& input, std::ostream& output);
