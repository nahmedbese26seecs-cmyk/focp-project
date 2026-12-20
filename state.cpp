// state.cpp - the single definition of the program-wide data
#include "state.h"
#include <cstddef>

using namespace std;

wallet wallets[maxwallets];
int walletcount = 0;
mempool pool;
blockchain chain = {NULL, NULL, 0};
string rejectedreasons[maxrejectedtransactions];
int rejectedcount = 0;
int transactioncounter = 1;
int minedblocks = 0;
long long totalattempts = 0;
double totaltime = 0;
