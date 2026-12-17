// hash.h - Custom hash function, seeded from the team's roll numbers.
#ifndef HASH_H
#define HASH_H

#include <string>
#include "types.h"

int hexcharvalue(char character);
unsigned long long rotateleft(unsigned long long value, int amount);
unsigned long long computeteamseed();
std::string myhash(const std::string& input);

#endif
