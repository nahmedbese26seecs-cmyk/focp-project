// mining.cpp - Fills a new block (highest fee first) and runs proof-of-work.
#include "mining.h"
#include "block.h"
#include "ledger.h"

using namespace std;

void fillblock(blockchain& chain, wallet wallets[], int walletcount,
               mempool& pool, block* blockitem) {
    int balances[maxwallets];
    int bloodunits[maxwallets][bloodtypecount];
    recalculate(chain, wallets, walletcount, balances, bloodunits);
    transaction& coinbasetx = blockitem->transactions[0];
    coinbasetx.id = 0;
    coinbasetx.sender = 0;
    coinbasetx.receiver = blockitem->mineraddress;
    coinbasetx.transactiontype = transactioncoinbase;
    coinbasetx.bloodtype = -1;
    coinbasetx.units = 0;
    coinbasetx.fee = 0;
    coinbasetx.coinbasereward = rewardfor(blockitem->index);
    coinbasetx.timestamp = blockitem->timestamp;
    coinbasetx.signature = 0;
    coinbasetx.status = statusconfirmed;
    blockitem->transactioncount = 1;
    int totalfees = 0;
    while (blockitem->transactioncount < maxtransactionarraysize) {
        int bestindex = -1;
        for (int i = 0; i < pool.transactioncount; i++) {
            if (checkbalance(wallets, walletcount, pool.transactions[i],
                             balances, bloodunits) == "") {
                if (bestindex == -1 ||
                    pool.transactions[i].fee > pool.transactions[bestindex].fee)
                    bestindex = i;
            }
        }
        if (bestindex == -1) break;
        applytransaction(wallets, walletcount, pool.transactions[bestindex],
                         balances, bloodunits);
        blockitem->transactions[blockitem->transactioncount] =
            pool.transactions[bestindex];
        blockitem->transactions[blockitem->transactioncount].status =
            statusconfirmed;
        blockitem->transactioncount++;
        totalfees += pool.transactions[bestindex].fee;
        for (int i = bestindex; i < pool.transactioncount - 1; i++)
            pool.transactions[i] = pool.transactions[i + 1];
        pool.transactioncount--;
    }
    coinbasetx.coinbasereward = rewardfor(blockitem->index) + totalfees;
}

long long mineblock(block* blockitem) {
    long long attempts = 0;
    blockitem->nonce = 0;
    while (true) {
        blockitem->blockhash = computeblockhash(blockitem);
        attempts++;
        if (goodproof(blockitem->blockhash, blockitem->difficulty)) break;
        blockitem->nonce++;
    }
    return attempts;
}
