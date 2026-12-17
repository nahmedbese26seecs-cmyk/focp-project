// ledger.h - Balances, blood units and transaction rules.
#ifndef LEDGER_H
#define LEDGER_H

#include <string>
#include "types.h"

int findwalletindex(wallet wallets[], int walletcount, int address);
void resetbalances(int balances[], int bloodunits[][bloodtypecount],
                   int walletcount);
void applytransaction(wallet wallets[], int walletcount, const transaction& t,
                      int balances[], int bloodunits[][bloodtypecount]);
std::string checktransaction(wallet wallets[], int walletcount,
                        const transaction& t);
std::string checkbalance(wallet wallets[], int walletcount, const transaction& t,
                    int balances[], int bloodunits[][bloodtypecount]);
void recalculate(blockchain& chain, wallet wallets[], int walletcount,
                 int balances[], int bloodunits[][bloodtypecount]);
void refreshwallets(blockchain& chain, wallet wallets[], int walletcount);

#endif
