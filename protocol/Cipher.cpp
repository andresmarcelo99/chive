//
// Created by Marcelo Garcia on 12/7/26.
//

#include "Cipher.h"

Cipher::Cipher(const QByteArray &key) : key_(key) {}

QByteArray Cipher::encrypt(const QByteArray &data) const {
    // TODO (#15): XOR de cada byte con key_[i % key_.size()].
    // Ojo: el resultado puede tener un '\n' y romper MessageBuffer -> codificar en Base64 despues de cifrar
    return data;
}

QByteArray Cipher::decrypt(const QByteArray &data) const {
    // TODO (#15): lo inverso de encrypt (Base64 -> XOR con la misma clave)
    return data;
}
