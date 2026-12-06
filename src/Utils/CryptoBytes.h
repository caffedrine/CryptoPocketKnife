#ifndef _CRYPTOPOCKETKNIFE_CRYPTOBYTES_H_
#define _CRYPTOPOCKETKNIFE_CRYPTOBYTES_H_

// Moves bytes between Qt and the QSecurity crypto API (Base::Crypto): QByteArray in, Bytes/SecureBytes out

#include <QByteArray>
#include <QString>
#include <cstdint>
#include <QSecurity/Crypto/Common/Types.h>

namespace CryptoBytes
{
    // A view of the bytes of data: it must not outlive data, nor be used while data changes
    inline Base::Crypto::ByteView View(const QByteArray &data)
    {
        return {reinterpret_cast<const std::uint8_t *>(data.constData()), static_cast<std::size_t>(data.size())};
    }

    // A copy of bytes (Bytes, SecureBytes, std::array) as a QByteArray
    template<typename Container>
    QByteArray ToQByteArray(const Container &bytes)
    {
        return QByteArray(reinterpret_cast<const char *>(bytes.data()), static_cast<qsizetype>(bytes.size()));
    }

    // The name of a status, for the messages shown to the user
    inline QString ErrorText(Base::Crypto::Status status)
    {
        return QString::fromLatin1(Base::Crypto::ToString(status).data());
    }
}

#endif // _CRYPTOPOCKETKNIFE_CRYPTOBYTES_H_
