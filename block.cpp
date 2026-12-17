// block.cpp - Block and chain basics: Merkle root, block hash, proof check, reward, linked list.
#include "block.h"
#include "hash.h"
#include "crypto.h"
#include <cstddef>

using namespace std;

string merkleroot(block* blockitem) {
    if (blockitem->transactioncount == 0) return myhash("empty");
    string hashes[maxtransactionarraysize];
    int count = blockitem->transactioncount;
    for (int i = 0; i < count; i++)
        hashes[i] = myhash(transactiondata(blockitem->transactions[i]) + "|" +
                           to_string(blockitem->transactions[i].signature));
    while (count > 1) {
        if (count % 2 == 1) { hashes[count] = hashes[count - 1]; count++; }
        for (int i = 0; i < count / 2; i++)
            hashes[i] = myhash(hashes[2 * i] + hashes[2 * i + 1]);
        count = count / 2;
    }
    return hashes[0];
}

string computeblockhash(block* blockitem) {
    string hashinput =
        to_string(blockitem->index) + "|" +
        to_string(blockitem->timestamp) + "|" +
        blockitem->previoushash + "|" + blockitem->merkleroot + "|" +
        to_string(blockitem->nonce) + "|" +
        to_string(blockitem->difficulty) + "|" +
        to_string(blockitem->mineraddress) + "|" +
        to_string(blockitem->miningreward) + "|" +
        to_string(blockitem->transactioncount) + "|" + blockitem->note;
    return myhash(hashinput);
}

bool goodproof(const string& hashvalue, int difficulty) {
    if ((int)hashvalue.length() < difficulty) return false;
    for (int i = 0; i < difficulty; i++)
        if (hashvalue[i] != '0') return false;
    return true;
}

int rewardfor(int height) {
    int reward = initialreward;
    int total = 0;
    for (int block = 1; block <= height; block++) {
        if (total + reward > supplycap) return 0;   // supply cap reached
        total += reward;
        if (block == height) return reward;
        if (block % halvinginterval == 0) reward /= 2;
    }
    return 0;
}

block* creategenesisblock() {
    block* newblock = new block();
    newblock->index = 0;
    newblock->timestamp = 0;
    newblock->previoushash = "0";
    newblock->difficulty = startingdifficulty;
    newblock->mineraddress = 0;
    newblock->miningreward = 0;
    newblock->transactioncount = 0;
    newblock->nonce = 0;
    newblock->note = "Team: " + teamname + " | Members: " +
        membernames[0] + ", " + membernames[1] + ", " + membernames[2] +
        " | Message: " + genesismessage;
    newblock->merkleroot = merkleroot(newblock);
    newblock->blockhash = computeblockhash(newblock);
    newblock->nextblock = NULL;
    return newblock;
}

void appendblock(blockchain& chain, block* blockitem) {
    blockitem->nextblock = NULL;
    if (chain.genesisblock == NULL)
        chain.genesisblock = blockitem;
    else
        chain.latestblock->nextblock = blockitem;
    chain.latestblock = blockitem;
    chain.length++;
}

void freechain(blockchain& chain) {
    block* currentblock = chain.genesisblock;
    while (currentblock != NULL) {
        block* nextblock = currentblock->nextblock;
        delete currentblock;
        currentblock = nextblock;
    }
    chain.genesisblock = NULL;
    chain.latestblock = NULL;
    chain.length = 0;
}
