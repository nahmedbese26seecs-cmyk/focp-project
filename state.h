// state.h - program-wide data (defined once in state.cpp)
#ifndef STATE_H
#define STATE_H

#include <string>
#include "types.h"

extern wallet wallets[maxwallets];
extern int walletcount;
extern mempool pool;
extern blockchain chain;
extern std::string rejectedreasons[maxrejectedtransactions];
extern int rejectedcount;
extern int transactioncounter;
extern int minedblocks;
extern long long totalattempts;
extern double totaltime;

#endif
