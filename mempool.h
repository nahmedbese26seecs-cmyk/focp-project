// mempool.h - Queue of pending transactions.
#ifndef MEMPOOL_H
#define MEMPOOL_H

#include <string>
#include "types.h"

std::string addpendingtransaction(blockchain& chain, wallet wallets[],
                             int walletcount, mempool& pool,
                             const transaction& transactionitem);

#endif
