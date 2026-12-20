// mining.h - Fills a new block (highest fee first) and runs proof-of-work.
#ifndef MINING_H
#define MINING_H

#include <string>
#include "types.h"

void fillblock(blockchain& chain, wallet wallets[], int walletcount,
               mempool& pool, block* blockitem);
long long mineblock(block* blockitem);

#endif
