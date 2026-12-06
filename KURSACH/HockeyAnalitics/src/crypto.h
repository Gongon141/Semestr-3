#pragma once

#include <QByteArray>
#include <QByteArrayView>
#include <QString>
#include <cstdint>
#include <optional>

namespace Crypto {
QByteArray randomBytes(std::int32_t size);
QByteArray loginKey(const QString &login, const QString &password, const QByteArray &salt);
QByteArray seal(const QByteArray &plain, const QByteArray &key, const QByteArray &context);
std::optional<QByteArray> open(QByteArrayView packet, const QByteArray &key, const QByteArray &context);
std::optional<QByteArray> openLegacy(QByteArrayView packet, const QByteArray &key,
                                     const QByteArray &context);
}
