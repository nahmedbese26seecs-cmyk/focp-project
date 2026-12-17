// crypto.cpp - Toy RSA: key generation, signing and signature verification.
#include "crypto.h"
#include "hash.h"

using namespace std;

long long powermod(long long base, long long exponent, long long modulus) {
    long long result = 1;
    base = base % modulus;
    while (exponent > 0) {
        if (exponent % 2 == 1) result = (result * base) % modulus;
        base = (base * base) % modulus;
        exponent = exponent / 2;
    }
    return result;
}

void generatekeypair(wallet& walletitem, int number) {
    // 11 primes give 55 different pairs, enough for all 50 wallets
    const int primecount = 11;
    long long primes[primecount] = {
        10007, 10009, 10037, 10039, 10061,
        10067, 10069, 10079, 10091, 10093, 10103
    };
    long long firstprime = 0, secondprime = 0;
    int pair = 0;
    for (int i = 0; i < primecount; i++) {
        for (int j = i + 1; j < primecount; j++) {
            if (pair == number) { firstprime = primes[i]; secondprime = primes[j]; }
            pair++;
        }
    }
    long long totient = (firstprime - 1) * (secondprime - 1);
    walletitem.modulus = firstprime * secondprime;
    walletitem.publicexponent = 17;
    for (long long k = 1; k < 17; k++) {
        if ((k * totient + 1) % 17 == 0)
            walletitem.privateexponent = (k * totient + 1) / 17;
    }
    walletitem.address = (int)((walletitem.modulus * 31 + 17) % 900000 + 100000);
}

string transactiondata(const transaction& transactionitem) {
    return to_string(transactionitem.id) + "|" +
           to_string(transactionitem.sender) + "|" +
           to_string(transactionitem.receiver) + "|" +
           to_string(transactionitem.transactiontype) + "|" +
           to_string(transactionitem.bloodtype) + "|" +
           to_string(transactionitem.units) + "|" +
           to_string(transactionitem.fee) + "|" +
           to_string(transactionitem.coinbasereward) + "|" +
           to_string(transactionitem.timestamp);
}

long long messagenumber(const transaction& transactionitem, long long modulus) {
    string hashvalue = myhash(transactiondata(transactionitem));
    long long result = 0;
    for (size_t i = 0; i < hashvalue.length(); i++)
        result = (result * 31 + (unsigned char)hashvalue[i]) % modulus;
    if (result < 2) result = 2;
    return result;
}

long long signtransaction(const transaction& transactionitem, const wallet& walletitem) {
    return powermod(messagenumber(transactionitem, walletitem.modulus),
                    walletitem.privateexponent, walletitem.modulus);
}

bool verifysignature(const transaction& transactionitem, const wallet& walletitem) {
    if (transactionitem.signature < 0 ||
        transactionitem.signature >= walletitem.modulus) return false;
    return powermod(transactionitem.signature, walletitem.publicexponent,
                    walletitem.modulus) ==
           messagenumber(transactionitem, walletitem.modulus);
}
