//
// Created by Marcelo Garcia on 12/7/26.
//

#include "Cipher.h"

Cipher::Cipher(const QByteArray &key) : key_(key) {}

QByteArray Cipher::encrypt(const QByteArray &data) const {
    if (key_.isEmpty()) {
        return  data;
    }
    QByteArray encryptedData;
    for (int i = 0; i<data.length(); i++) {
        encryptedData.append(data[i] ^ key_[i % key_.size()]);
    }
    return encryptedData.toBase64();
}

QByteArray Cipher::decrypt(const QByteArray &data) const {
    if (key_.isEmpty()) {
        return  data;
    }
    QByteArray raw = QByteArray::fromBase64(data);
    for (int i = 0; i<raw.length(); i++) {
        raw[i] = raw[i] ^ key_[i % key_.size()];
    }
    return raw;
}
