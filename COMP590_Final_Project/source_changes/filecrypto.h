#pragma once

#include <QByteArray>

#include <optional>

class QIODevice;

namespace FileCrypto
{
inline constexpr qsizetype MaxEncryptedFileSize = 100 * 1024 * 1024;

bool hasHeader(QIODevice &file);
std::optional<QByteArray> encrypt(const QByteArray &plaintext,
                                  const QByteArray &password);
std::optional<QByteArray> decrypt(const QByteArray &encrypted,
                                  const QByteArray &password);
}
