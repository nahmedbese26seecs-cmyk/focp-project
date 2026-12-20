// persistence.cpp - Saving and loading wallets, chain and mempool.
#include "persistence.h"
#include "hash.h"
#include "crypto.h"
#include "block.h"
#include "ledger.h"
#include "mempool.h"
#include "verify.h"
#include <fstream>
#include <cstddef>

using namespace std;

// set to false as soon as any value in the file cannot be read
bool readok = true;

string makeseal(const wallet& walletitem) {
    return myhash(walletitem.ownername + "|" + to_string(walletitem.role) + "|" +
                  to_string(walletitem.address) + "|" +
                  to_string(walletitem.publicexponent) + "|" +
                  to_string(walletitem.privateexponent) + "|" +
                  to_string(walletitem.modulus));
}

void writetransaction(ofstream& outputfile, const transaction& t) {
    outputfile << t.id << endl << t.sender << endl << t.receiver << endl
               << t.transactiontype << endl << t.bloodtype << endl
               << t.units << endl << t.fee << endl << t.coinbasereward << endl
               << t.timestamp << endl << t.signature << endl << t.status << endl;
}

string readline(ifstream& inputfile) {
    string line;
    if (!getline(inputfile, line)) { readok = false; return ""; }
    if (line.length() > 0 && line[line.length() - 1] == '\r')
        line.erase(line.length() - 1);
    return line;
}

long long readnumber(ifstream& inputfile) {
    string line = readline(inputfile);
    if (!readok) return 0;
    long long value = 0;
    size_t i = 0;
    bool negative = false;
    if (line.size() > 0 && line[0] == '-') { negative = true; i = 1; }
    // at most 18 digits, so the value can never overflow
    if (line.size() == i || line.size() - i > 18) { readok = false; return 0; }
    for (; i < line.size(); i++) {
        if (line[i] < '0' || line[i] > '9') { readok = false; return 0; }
        value = value * 10 + (line[i] - '0');
    }
    if (negative) value = -value;
    // reject forms like 007 or -0 that were not written by savefile
    if (to_string(value) != line) { readok = false; return 0; }
    return value;
}

// like readnumber, but the value must also fit in an int
int readint(ifstream& inputfile) {
    long long value = readnumber(inputfile);
    if (value < -2000000000LL || value > 2000000000LL) { readok = false; return 0; }
    return (int)value;
}

transaction readtransaction(ifstream& inputfile) {
    transaction t;
    t.id = readint(inputfile);
    t.sender = readint(inputfile);
    t.receiver = readint(inputfile);
    t.transactiontype = readint(inputfile);
    t.bloodtype = readint(inputfile);
    t.units = readint(inputfile);
    t.fee = readint(inputfile);
    t.coinbasereward = readint(inputfile);
    t.timestamp = readnumber(inputfile);
    t.signature = readnumber(inputfile);
    t.status = readint(inputfile);
    return t;
}

bool transactioninchain(blockchain& chain, int transactionid) {
    block* currentblock = chain.genesisblock;
    while (currentblock != NULL) {
        for (int i = 0; i < currentblock->transactioncount; i++)
            if (currentblock->transactions[i].id == transactionid) return true;
        currentblock = currentblock->nextblock;
    }
    return false;
}

bool savefile(string filename, blockchain& chain, wallet wallets[],
              int walletcount, mempool& pool) {
    ofstream outputfile(filename.c_str());
    if (!outputfile) return false;
    outputfile << walletcount << endl;
    for (int i = 0; i < walletcount; i++) {
        outputfile << wallets[i].ownername << endl << wallets[i].role << endl
                   << wallets[i].address << endl;
        outputfile << wallets[i].publicexponent << endl
                   << wallets[i].privateexponent << endl
                   << wallets[i].modulus << endl;
        outputfile << wallets[i].balance << endl;
        for (int j = 0; j < bloodtypecount; j++)
            outputfile << wallets[i].bloodunits[j] << endl;
        outputfile << makeseal(wallets[i]) << endl;
    }
    outputfile << chain.length << endl;
    block* currentblock = chain.genesisblock;
    while (currentblock != NULL) {
        outputfile << currentblock->index << endl
                   << currentblock->timestamp << endl
                   << currentblock->previoushash << endl
                   << currentblock->merkleroot << endl
                   << currentblock->nonce << endl
                   << currentblock->difficulty << endl
                   << currentblock->mineraddress << endl
                   << currentblock->miningreward << endl
                   << currentblock->note << endl
                   << currentblock->blockhash << endl
                   << currentblock->transactioncount << endl;
        for (int i = 0; i < currentblock->transactioncount; i++)
            writetransaction(outputfile, currentblock->transactions[i]);
        currentblock = currentblock->nextblock;
    }
    outputfile << pool.transactioncount << endl;
    for (int i = 0; i < pool.transactioncount; i++)
        writetransaction(outputfile, pool.transactions[i]);
    outputfile << "END" << endl;
    outputfile.close();
    return !outputfile.fail();
}

string readfile(ifstream& inputfile, blockchain& newchain, wallet newwallets[],
                int& newwalletcount, mempool& newpool) {
    newwalletcount = readint(inputfile);
    if (!readok || newwalletcount < 0 || newwalletcount > maxwallets)
        return "Wallets: wrong count";
    for (int i = 0; i < newwalletcount; i++) {
        newwallets[i].ownername = readline(inputfile);
        newwallets[i].role = readint(inputfile);
        newwallets[i].address = readint(inputfile);
        newwallets[i].publicexponent = readnumber(inputfile);
        newwallets[i].privateexponent = readnumber(inputfile);
        newwallets[i].modulus = readnumber(inputfile);
        newwallets[i].balance = readint(inputfile);
        for (int j = 0; j < bloodtypecount; j++)
            newwallets[i].bloodunits[j] = readint(inputfile);
        string seal = readline(inputfile);
        if (!readok || seal != makeseal(newwallets[i]))
            return "Wallet " + to_string(i + 1) + " details changed";
    }
    int blockcount = readint(inputfile);
    if (!readok || blockcount < 1 || blockcount > maxblocks)
        return "Chain: wrong block count";
    for (int n = 0; n < blockcount; n++) {
        block* newblock = new block();
        newblock->index = readint(inputfile);
        newblock->timestamp = readnumber(inputfile);
        newblock->previoushash = readline(inputfile);
        newblock->merkleroot = readline(inputfile);
        newblock->nonce = readnumber(inputfile);
        newblock->difficulty = readint(inputfile);
        newblock->mineraddress = readint(inputfile);
        newblock->miningreward = readint(inputfile);
        newblock->note = readline(inputfile);
        newblock->blockhash = readline(inputfile);
        newblock->transactioncount = readint(inputfile);
        if (!readok || newblock->transactioncount < 0 ||
            newblock->transactioncount > maxtransactionarraysize) {
            delete newblock;
            return "Block " + to_string(n) + ": bad transaction count";
        }
        for (int i = 0; i < newblock->transactioncount; i++)
            newblock->transactions[i] = readtransaction(inputfile);
        appendblock(newchain, newblock);
        if (!readok)
            return "Block " + to_string(n) + ": unreadable or out-of-range value";
    }
    string verifierresult = verifychain(newchain, newwallets, newwalletcount);
    if (verifierresult != "") return verifierresult;
    int totaltransactions = readint(inputfile);
    if (!readok || totaltransactions < 0 || totaltransactions > mempoolcapacity)
        return "Mempool: wrong count";
    newpool.transactioncount = 0;
    for (int i = 0; i < totaltransactions; i++) {
        transaction t = readtransaction(inputfile);
        string where = "Mempool tx " + to_string(i + 1) + ": ";
        if (!readok || t.status != statuspending)
            return where + "unreadable or wrong status";
        int senderindex = findwalletindex(newwallets, newwalletcount, t.sender);
        if (senderindex == -1 || !verifysignature(t, newwallets[senderindex]))
            return where + "bad signature";
        if (transactioninchain(newchain, t.id))
            return where + "already confirmed";
        for (int k = 0; k < newpool.transactioncount; k++)
            if (newpool.transactions[k].id == t.id)
                return where + "appears twice";
        string problem = addpendingtransaction(newchain, newwallets,
                                               newwalletcount, newpool, t);
        if (problem != "") return where + problem;
    }
    if (readline(inputfile) != "END") return "End of file does not match";
    string extra;
    if (getline(inputfile, extra)) return "Extra data after end";
    int balances[maxwallets];
    int bloodunits[maxwallets][bloodtypecount];
    recalculate(newchain, newwallets, newwalletcount, balances, bloodunits);
    for (int i = 0; i < newwalletcount; i++) {
        bool same = newwallets[i].balance == balances[i];
        for (int j = 0; j < bloodtypecount; j++)
            if (newwallets[i].bloodunits[j] != bloodunits[i][j]) same = false;
        if (!same)
            return "Wallet " + newwallets[i].ownername + ": balance mismatch";
    }
    return "";
}

string loadfile(string filename, blockchain& chain, wallet wallets[],
                int& walletcount, mempool& pool) {
    ifstream inputfile(filename.c_str());
    if (!inputfile) return "Could not open file";
    readok = true;
    blockchain newchain = {NULL, NULL, 0};
    wallet newwallets[maxwallets];
    mempool newpool;
    newpool.transactioncount = 0;
    int newwalletcount = 0;
    string result = readfile(inputfile, newchain, newwallets,
                             newwalletcount, newpool);
    if (result != "") { freechain(newchain); return result; }
    freechain(chain);
    chain = newchain;
    walletcount = newwalletcount;
    for (int i = 0; i < walletcount; i++) wallets[i] = newwallets[i];
    pool = newpool;
    return "";
}
