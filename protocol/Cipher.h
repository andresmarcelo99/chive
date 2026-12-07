//
// Created by Marcelo Garcia on 12/7/26.
//

#ifndef CHIVE_CIPHER_H
#define CHIVE_CIPHER_H
#include <QByteArray>

// Cifrado XOR byte a byte para las tramas del nivel 3 (#15)
class Cipher {
public:
    explicit Cipher(const QByteArray &key);

    QByteArray encrypt(const QByteArray &data) const;
    QByteArray decrypt(const QByteArray &data) const;

private:
    QByteArray key_;
};


#endif //CHIVE_CIPHER_H
