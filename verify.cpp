// verify.cpp - Walks the whole chain and reports the first problem.
#include "verify.h"
#include "hash.h"
#include "crypto.h"
#include "block.h"
#include "ledger.h"
#include <cstddef>

using namespace std;

string verifychain(blockchain& chain, wallet wallets[], int walletcount) {
    if (chain.genesisblock == NULL) return "Block 0: genesis missing";
    block* originalgenesis = creategenesisblock();
    bool same = chain.genesisblock->blockhash == originalgenesis->blockhash &&
                computeblockhash(chain.genesisblock) == originalgenesis->blockhash &&
                chain.genesisblock->transactioncount == 0;
    delete originalgenesis;
    if (!same) return "Block 0: genesis mismatch";

    int balances[maxwallets];
    int bloodunits[maxwallets][bloodtypecount];
    resetbalances(balances, bloodunits, walletcount);
    int usedids[maxblocks * maxtransactionarraysize];
    int usedcount = 0;

    block* previousblock = chain.genesisblock;
    block* currentblock = chain.genesisblock->nextblock;
    int blocknumber = 1;
    while (currentblock != NULL) {
        string where = "Block " + to_string(blocknumber) + ": ";
        if (currentblock->index != blocknumber) return where + "wrong index";
        if (currentblock->previoushash != previousblock->blockhash)
            return where + "(b) link broken";
        if (computeblockhash(currentblock) != currentblock->blockhash)
            return where + "(a) hash mismatch";
        if (currentblock->difficulty != startingdifficulty ||
            !goodproof(currentblock->blockhash, startingdifficulty))
            return where + "(c) proof of work failed";
        if (merkleroot(currentblock) != currentblock->merkleroot)
            return where + "(d) merkle mismatch";
        if (currentblock->miningreward != rewardfor(blocknumber))
            return where + "wrong mining reward";
        if (currentblock->transactioncount < 1 ||
            currentblock->transactioncount > maxtransactionarraysize)
            return where + "wrong transaction count";
        int minerindex = findwalletindex(wallets, walletcount,
                                         currentblock->mineraddress);
        if (minerindex == -1) return where + "miner does not exist";

        transaction& coinbasetx = currentblock->transactions[0];
        if (coinbasetx.transactiontype != transactioncoinbase)
            return where + "first tx not coinbase";
        if (coinbasetx.id != 0) return where + "coinbase id wrong";
        if (coinbasetx.status != statusconfirmed)
            return where + "coinbase status wrong";
        if (coinbasetx.signature != 0) return where + "coinbase signature wrong";
        if (coinbasetx.timestamp != currentblock->timestamp)
            return where + "coinbase timestamp wrong";
        if (coinbasetx.sender != 0) return where + "coinbase sender wrong";
        if (coinbasetx.receiver != currentblock->mineraddress)
            return where + "coinbase receiver wrong";
        if (coinbasetx.fee != 0) return where + "coinbase fee wrong";
        if (coinbasetx.units != 0) return where + "coinbase units wrong";
        if (coinbasetx.bloodtype != -1) return where + "coinbase bloodtype wrong";

        int totalfees = 0;
        for (int i = 1; i < currentblock->transactioncount; i++) {
            transaction& t = currentblock->transactions[i];
            string txname = where + "tx " + to_string(t.id) + ": ";
            if (t.transactiontype == transactioncoinbase)
                return txname + "extra coinbase";
            if (t.status != statusconfirmed) return txname + "not confirmed";
            for (int k = 0; k < usedcount; k++)
                if (usedids[k] == t.id) return txname + "(f) double spend";
            usedids[usedcount++] = t.id;
            int senderindex = findwalletindex(wallets, walletcount, t.sender);
            if (senderindex == -1) return txname + "sender missing";
            if (!verifysignature(t, wallets[senderindex]))
                return txname + "(e) bad signature";
            string problem = checkbalance(wallets, walletcount, t,
                                          balances, bloodunits);
            if (problem != "") return txname + "(f) " + problem;
            applytransaction(wallets, walletcount, t, balances, bloodunits);
            totalfees += t.fee;
        }
        int expectedreward = rewardfor(blocknumber) + totalfees;
        if (coinbasetx.coinbasereward != expectedreward)
            return where + "coinbase amount wrong (expected " +
                   to_string(expectedreward) + ")";
        applytransaction(wallets, walletcount, coinbasetx, balances, bloodunits);
        previousblock = currentblock;
        currentblock = currentblock->nextblock;
        blocknumber++;
    }
    if (blocknumber != chain.length || chain.latestblock != previousblock)
        return "Chain length or last block pointer wrong";
    return "";
}
