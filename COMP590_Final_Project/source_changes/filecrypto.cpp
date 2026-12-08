#include "filecrypto.h"

#include <QIODevice>
#include <sodium.h>

namespace
{
constexpr char FormatPrefix[] = "FPADENC\x01";
constexpr qsizetype PrefixSize = sizeof(FormatPrefix) - 1;
constexpr qsizetype SaltSize = crypto_pwhash_SALTBYTES;
constexpr qsizetype NonceSize = crypto_aead_xchacha20poly1305_ietf_NPUBBYTES;
constexpr qsizetype TagSize = crypto_aead_xchacha20poly1305_ietf_ABYTES;
constexpr qsizetype HeaderSize = PrefixSize + SaltSize + NonceSize;

// These parameters are part of the version 1 file format.
constexpr unsigned long long Argon2Operations = 2;
constexpr size_t Argon2Memory = 64 * 1024 * 1024;

struct Key
{
    unsigned char bytes[crypto_aead_xchacha20poly1305_ietf_KEYBYTES]{};

    ~Key()
    {
        sodium_memzero(bytes, sizeof(bytes));
    }
};

bool deriveKey(Key &key, const QByteArray &password, const unsigned char *salt)
{
    return crypto_pwhash(key.bytes, sizeof(key.bytes),
                         password.constData(), password.size(), salt,
                         Argon2Operations, Argon2Memory,
                         crypto_pwhash_ALG_ARGON2ID13) == 0;
}
}

namespace FileCrypto
{
bool hasHeader(QIODevice &file)
{
    return file.peek(PrefixSize) == QByteArray(FormatPrefix, PrefixSize);
}

std::optional<QByteArray> encrypt(const QByteArray &plaintext,
                                  const QByteArray &password)
{
    if (password.isEmpty() ||
        plaintext.size() > MaxEncryptedFileSize - HeaderSize - TagSize ||
        sodium_init() < 0)
    {
        return std::nullopt;
    }

    QByteArray encrypted(FormatPrefix, PrefixSize);
    encrypted.resize(HeaderSize + plaintext.size() + TagSize);

    auto *header = reinterpret_cast<unsigned char *>(encrypted.data());
    auto *salt = header + PrefixSize;
    auto *nonce = salt + SaltSize;
    randombytes_buf(salt, SaltSize);
    randombytes_buf(nonce, NonceSize);

    Key key;
    if (!deriveKey(key, password, salt))
        return std::nullopt;

    const auto *message = reinterpret_cast<const unsigned char *>(plaintext.constData());
    if (crypto_aead_xchacha20poly1305_ietf_encrypt(
            header + HeaderSize, nullptr, message, plaintext.size(),
            header, HeaderSize, nullptr, nonce, key.bytes) != 0)
    {
        return std::nullopt;
    }

    return encrypted;
}

std::optional<QByteArray> decrypt(const QByteArray &encrypted,
                                  const QByteArray &password)
{
    if (password.isEmpty() ||
        encrypted.size() < HeaderSize + TagSize ||
        encrypted.size() > MaxEncryptedFileSize ||
        !encrypted.startsWith(FormatPrefix) ||
        sodium_init() < 0)
    {
        return std::nullopt;
    }

    const auto *header = reinterpret_cast<const unsigned char *>(encrypted.constData());
    const auto *salt = header + PrefixSize;
    const auto *nonce = salt + SaltSize;

    Key key;
    if (!deriveKey(key, password, salt))
        return std::nullopt;

    const qsizetype messageSize = encrypted.size() - HeaderSize - TagSize;
    QByteArray plaintext(messageSize == 0 ? 1 : messageSize, '\0');
    auto *message = reinterpret_cast<unsigned char *>(plaintext.data());

    if (crypto_aead_xchacha20poly1305_ietf_decrypt(
            message, nullptr, nullptr,
            header + HeaderSize, encrypted.size() - HeaderSize,
            header, HeaderSize, nonce, key.bytes) != 0)
    {
        return std::nullopt;
    }

    plaintext.resize(messageSize);
    return plaintext;
}
}
