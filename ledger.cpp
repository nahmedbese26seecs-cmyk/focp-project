// ledger.cpp - Balances, blood units and transaction rules.
#include "ledger.h"
#include <cstddef>

using namespace std;

int findwalletindex(wallet wallets[], int walletcount, int address) {
    for (int i = 0; i < walletcount; i++)
        if (wallets[i].address == address) return i;
    return -1;
}

void resetbalances(int balances[], int bloodunits[][bloodtypecount],
                   int walletcount) {
    for (int i = 0; i < walletcount; i++) {
        balances[i] = startinggrant;
        for (int j = 0; j < bloodtypecount; j++) bloodunits[i][j] = 0;
    }
}

void applytransaction(wallet wallets[], int walletcount, const transaction& t,
                      int balances[], int bloodunits[][bloodtypecount]) {
    if (t.transactiontype == transactioncoinbase) {
        int minerindex = findwalletindex(wallets, walletcount, t.receiver);
        if (minerindex != -1) balances[minerindex] += t.coinbasereward;
        return;
    }
    int senderindex = findwalletindex(wallets, walletcount, t.sender);
    int receiverindex = findwalletindex(wallets, walletcount, t.receiver);
    balances[senderindex] -= t.fee;
    if (t.transactiontype == transactiontransfer)
        bloodunits[senderindex][t.bloodtype] -= t.units;
    bloodunits[receiverindex][t.bloodtype] += t.units;
}

string checktransaction(wallet wallets[], int walletcount,
                        const transaction& t) {
    if (t.transactiontype == transactioncoinbase) return "";
    int senderindex = findwalletindex(wallets, walletcount, t.sender);
    int receiverindex = findwalletindex(wallets, walletcount, t.receiver);
    if (senderindex == -1) return "sender does not exist";
    if (receiverindex == -1) return "receiver does not exist";
    if (senderindex == receiverindex) return "self transfer not allowed";
    if (t.bloodtype < 0 || t.bloodtype >= bloodtypecount) return "wrong blood type";
    if (t.units <= 0 || t.units > 1000) return "units must be 1 to 1000";
    if (t.fee < 0) return "fee cannot be negative";
    if (t.transactiontype == transactioncollection) {
        if (wallets[senderindex].role != roledonor ||
            wallets[receiverindex].role != rolebloodbank)
            return "collection must be donor to blood bank";
    } else if (t.transactiontype == transactiontransfer) {
        if (wallets[senderindex].role != rolebloodbank ||
            wallets[receiverindex].role != rolehospital)
            return "transfer must be blood bank to hospital";
    } else {
        return "wrong transaction type";
    }
    return "";
}

string checkbalance(wallet wallets[], int walletcount, const transaction& t,
                    int balances[], int bloodunits[][bloodtypecount]) {
    string problem = checktransaction(wallets, walletcount, t);
    if (problem != "") return problem;
    if (t.transactiontype == transactioncoinbase) return "";
    int senderindex = findwalletindex(wallets, walletcount, t.sender);
    if (balances[senderindex] < t.fee) return "not enough balance for fee";
    if (t.transactiontype == transactiontransfer &&
        bloodunits[senderindex][t.bloodtype] < t.units)
        return "not enough blood units";
    return "";
}

void recalculate(blockchain& chain, wallet wallets[], int walletcount,
                 int balances[], int bloodunits[][bloodtypecount]) {
    resetbalances(balances, bloodunits, walletcount);
    block* currentblock = chain.genesisblock;
    while (currentblock != NULL) {
        for (int i = 0; i < currentblock->transactioncount; i++) {
            transaction& t = currentblock->transactions[i];
            if (t.transactiontype == transactioncoinbase)
                applytransaction(wallets, walletcount, t, balances, bloodunits);
            else if (checkbalance(wallets, walletcount, t, balances, bloodunits) == "")
                applytransaction(wallets, walletcount, t, balances, bloodunits);
        }
        currentblock = currentblock->nextblock;
    }
}

void refreshwallets(blockchain& chain, wallet wallets[], int walletcount) {
    int balances[maxwallets];
    int bloodunits[maxwallets][bloodtypecount];
    recalculate(chain, wallets, walletcount, balances, bloodunits);
    for (int i = 0; i < walletcount; i++) {
        wallets[i].balance = balances[i];
        for (int j = 0; j < bloodtypecount; j++)
            wallets[i].bloodunits[j] = bloodunits[i][j];
    }
}
