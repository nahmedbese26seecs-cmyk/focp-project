// hash.cpp - Custom hash function, seeded from the team's roll numbers.
#include "hash.h"

using namespace std;

int hexcharvalue(char character) {
    if (character >= '0' && character <= '9') return character - '0';
    if (character >= 'a' && character <= 'f') return character - 'a' + 10;
    if (character >= 'A' && character <= 'F') return character - 'A' + 10;
    return 0;
}

unsigned long long rotateleft(unsigned long long value, int amount) {
    amount &= 63;
    if (amount == 0) return value;
    return (value << amount) | (value >> (64 - amount));
}

unsigned long long computeteamseed() {
    unsigned long long seed = seedstartvalue;
    for (int i = 0; i < membercount; i++)
        seed = seed * seedmultiplier + rollnumbers[i];
    return seed;
}

string myhash(const string& input) {
    unsigned long long seed = computeteamseed();
    unsigned long long lane[4];
    unsigned long long primes[4] = {
        11400714785074694791ULL, 14029467366897019727ULL,
        1609587929392839161ULL, 9650029242287828579ULL
    };
    unsigned long long goldenstep = 0x9E3779B97F4A7C15ULL;
    string hexdigits = "0123456789abcdef";
    string result = "";
    for (int i = 0; i < 4; i++)
        lane[i] = seed + (unsigned long long)(i + 1) * goldenstep;
    for (size_t position = 0; position < input.size(); position++) {
        unsigned long long charactervalue = (unsigned char)input[position];
        for (int i = 0; i < 4; i++) {
            lane[i] = lane[i] * primes[i];
            lane[i] = lane[i] + charactervalue + position;
            lane[i] = lane[i] ^ (lane[i] >> 29);
            lane[i] = rotateleft(lane[i], 17 + 7 * i);
            lane[i] = lane[i] + lane[(i + 3) % 4];
        }
    }
    lane[0] = lane[0] ^ ((unsigned long long)input.size() * primes[1]);
    for (int round = 0; round < hashfinalrounds; round++) {
        for (int i = 0; i < 4; i++) {
            lane[i] = lane[i] ^ lane[(i + 1) % 4];
            lane[i] = lane[i] * primes[(i + round) % 4];
            lane[i] = lane[i] ^ (lane[i] >> 32);
            lane[i] = rotateleft(lane[i], 11 + round);
        }
    }
    for (int i = 0; i < 4; i++)
        for (int shift = 60; shift >= 0; shift -= 4)
            result += hexdigits[(lane[i] >> shift) & 0xF];
    return result;
}
