// mempool.cpp - Queue of pending transactions.
#include "mempool.h"
#include "ledger.h"

using namespace std;

string addpendingtransaction(blockchain& chain, wallet wallets[],
                             int walletcount, mempool& pool,
                             const transaction& transactionitem) {
    if (pool.transactioncount >= mempoolcapacity) return "mempool is full";
    string errormessage = checktransaction(wallets, walletcount, transactionitem);
    if (errormessage != "") return errormessage;
    int balances[maxwallets];
    int bloodunits[maxwallets][bloodtypecount];
    recalculate(chain, wallets, walletcount, balances, bloodunits);
    for (int i = 0; i < pool.transactioncount; i++) {
        int senderindex =
            findwalletindex(wallets, walletcount, pool.transactions[i].sender);
        balances[senderindex] -= pool.transactions[i].fee;
        if (pool.transactions[i].transactiontype == transactiontransfer)
            bloodunits[senderindex][pool.transactions[i].bloodtype] -=
                pool.transactions[i].units;
    }
    errormessage = checkbalance(wallets, walletcount, transactionitem,
                                balances, bloodunits);
    if (errormessage != "") return errormessage;
    pool.transactions[pool.transactioncount] = transactionitem;
    pool.transactioncount++;
    return "";
}
