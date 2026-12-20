// types.h - the data structures shared by every module
#ifndef TYPES_H
#define TYPES_H

#include <string>
#include "config.h"

struct wallet {
    std::string ownername;
    int role;
    int address;
    long long publicexponent;
    long long privateexponent;
    long long modulus;
    int balance;
    int bloodunits[bloodtypecount];
};

struct transaction {
    int id;
    int sender;
    int receiver;
    int transactiontype;
    int bloodtype;
    int units;
    int fee;
    int coinbasereward;
    long long timestamp;
    long long signature;
    int status;
};

struct block {
    int index;
    long long timestamp;
    std::string previoushash;
    std::string merkleroot;
    long long nonce;
    int difficulty;
    int mineraddress;
    int miningreward;
    std::string note;
    std::string blockhash;
    int transactioncount;
    transaction transactions[maxtransactionarraysize];
    block* nextblock;
};

struct blockchain {
    block* genesisblock;
    block* latestblock;
    int length;
};

struct mempool {
    transaction transactions[mempoolcapacity];
    int transactioncount;
};

#endif
