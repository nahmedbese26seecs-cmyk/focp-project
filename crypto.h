// crypto.h - Toy RSA: key generation, signing and signature verification.
#ifndef CRYPTO_H
#define CRYPTO_H

#include <string>
#include "types.h"

long long powermod(long long base, long long exponent, long long modulus);
void generatekeypair(wallet& walletitem, int number);
std::string transactiondata(const transaction& transactionitem);
long long messagenumber(const transaction& transactionitem, long long modulus);
long long signtransaction(const transaction& transactionitem, const wallet& walletitem);
bool verifysignature(const transaction& transactionitem, const wallet& walletitem);

#endif
