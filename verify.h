// verify.h - Walks the whole chain and reports the first problem.
#ifndef VERIFY_H
#define VERIFY_H

#include <string>
#include "types.h"

std::string verifychain(blockchain& chain, wallet wallets[], int walletcount);

#endif
