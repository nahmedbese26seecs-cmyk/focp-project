// ui.cpp - Console menu actions and input validation.
#include "ui.h"
#include "crypto.h"
#include "block.h"
#include "ledger.h"
#include "mempool.h"
#include "mining.h"
#include "verify.h"
#include "persistence.h"
#include "state.h"
#include <iostream>
#include <ctime>

using namespace std;

int getnumber(string message, int minimum, int maximum) {
    int value;
    while (true) {
        cout << message;
        cin >> value;
        if (cin.fail()) {
            if (cin.eof()) return minimum;
            cin.clear();
            cin.ignore(1000, '\n');
            cout << "Enter a number from " << minimum << " to " << maximum << endl;
            continue;
        }
        cin.ignore(1000, '\n');
        if (value >= minimum && value <= maximum) return value;
        cout << "Enter a number from " << minimum << " to " << maximum << endl;
    }
}

void createwallet() {
    if (walletcount >= maxwallets) { cout << "No space for more wallets\n"; return; }
    wallet walletitem;
    cout << "Owner name: ";
    getline(cin, walletitem.ownername);
    if (walletitem.ownername == "") { cout << "Name cannot be empty\n"; return; }
    walletitem.role = getnumber("Role (1 donor, 2 blood bank, 3 hospital): ", 1, 3);
    walletitem.balance = startinggrant;
    for (int j = 0; j < bloodtypecount; j++) walletitem.bloodunits[j] = 0;
    generatekeypair(walletitem, walletcount);
    while (findwalletindex(wallets, walletcount, walletitem.address) != -1)
        walletitem.address++;
    wallets[walletcount] = walletitem;
    walletcount++;
    refreshwallets(chain, wallets, walletcount);
    cout << "Wallet created, number " << walletcount
         << ", address " << walletitem.address << endl;
}

void showwallets() {
    if (walletcount == 0) { cout << "No wallets yet\n"; return; }
    for (int i = 0; i < walletcount; i++) {
        cout << i + 1 << ". " << wallets[i].ownername << " ("
             << rolenames[wallets[i].role] << ") address "
             << wallets[i].address << " balance " << wallets[i].balance << endl;
        cout << "   Blood: ";
        for (int j = 0; j < bloodtypecount; j++)
            cout << bloodnames[j] << "=" << wallets[i].bloodunits[j] << " ";
        cout << endl;
    }
}

void createtransaction() {
    if (walletcount < 2) { cout << "Create at least 2 wallets first\n"; return; }
    showwallets();
    transaction transactionitem;
    transactionitem.transactiontype =
        getnumber("Type (1 collection, 2 transfer): ", 1, 2);
    int senderindex = getnumber("Sender wallet number: ", 1, walletcount) - 1;
    int receiverindex = getnumber("Receiver wallet number: ", 1, walletcount) - 1;
    for (int j = 0; j < bloodtypecount; j++)
        cout << j + 1 << "=" << bloodnames[j] << " ";
    cout << endl;
    transactionitem.bloodtype = getnumber("Blood type: ", 1, bloodtypecount) - 1;
    transactionitem.units = getnumber("Units: ", 1, 1000);
    transactionitem.fee = getnumber("Fee: ", 0, 1000000);
    transactionitem.id = transactioncounter;
    transactionitem.sender = wallets[senderindex].address;
    transactionitem.receiver = wallets[receiverindex].address;
    transactionitem.coinbasereward = 0;
    transactionitem.timestamp = time(0);
    transactionitem.status = statuspending;
    transactionitem.signature = signtransaction(transactionitem, wallets[senderindex]);
    string reason = addpendingtransaction(chain, wallets, walletcount,
                                          pool, transactionitem);
    if (reason == "") {
        transactioncounter++;
        cout << "Transaction " << transactionitem.id << " added to mempool\n";
    } else {
        cout << "Rejected: " << reason << endl;
        if (rejectedcount < maxrejectedtransactions)
            rejectedreasons[rejectedcount++] = reason;
    }
}

void mine() {
    if (walletcount == 0) { cout << "Create a wallet first\n"; return; }
    if (chain.length >= maxblocks) { cout << "Chain is full\n"; return; }
    showwallets();
    int minerindex = getnumber("Miner wallet number: ", 1, walletcount) - 1;
    block* newblock = new block();
    newblock->index = chain.length;
    newblock->timestamp = time(0);
    newblock->previoushash = chain.latestblock->blockhash;
    newblock->difficulty = startingdifficulty;
    newblock->mineraddress = wallets[minerindex].address;
    newblock->miningreward = rewardfor(newblock->index);
    newblock->note = "";
    fillblock(chain, wallets, walletcount, pool, newblock);
    if (newblock->transactioncount == 1)
        cout << "No valid transactions, mining empty block\n";
    newblock->merkleroot = merkleroot(newblock);
    clock_t starttime = clock();
    long long attempts = mineblock(newblock);
    double elapsedseconds = (double)(clock() - starttime) / CLOCKS_PER_SEC;
    appendblock(chain, newblock);
    refreshwallets(chain, wallets, walletcount);
    minedblocks++;
    totalattempts += attempts;
    totaltime += elapsedseconds;
    cout << "Block " << newblock->index << " mined, attempts " << attempts
         << ", time " << elapsedseconds << " s, reward "
         << newblock->miningreward << endl;
}

void printtransaction(const transaction& t) {
    cout << "  #" << t.id << " " << transactiontypenames[t.transactiontype]
         << " " << t.sender << " -> " << t.receiver << " " << t.units
         << " units ";
    if (t.bloodtype >= 0 && t.bloodtype < bloodtypecount)
        cout << bloodnames[t.bloodtype];
    else
        cout << "-";
    cout << " fee " << t.fee;
    if (t.transactiontype == transactioncoinbase)
        cout << " reward " << t.coinbasereward;
    cout << " " << statusnames[t.status] << endl;
}

void explorer() {
    cout << "1. Block list  2. Block details  3. Wallet balances  "
            "4. Transaction history\n";
    int choice = getnumber("Choice: ", 1, 4);
    if (choice == 1) {
        block* currentblock = chain.genesisblock;
        while (currentblock != NULL) {
            cout << "Block " << currentblock->index << " hash "
                 << currentblock->blockhash << " txs "
                 << currentblock->transactioncount << endl;
            currentblock = currentblock->nextblock;
        }
    } else if (choice == 2) {
        int blocknumber = getnumber("Block number: ", 0, chain.length - 1);
        block* currentblock = chain.genesisblock;
        for (int i = 0; i < blocknumber; i++)
            currentblock = currentblock->nextblock;
        cout << "Block " << currentblock->index << endl
             << "Time " << currentblock->timestamp << endl
             << "Previous " << currentblock->previoushash << endl
             << "Merkle " << currentblock->merkleroot << endl
             << "Nonce " << currentblock->nonce << endl
             << "Hash " << currentblock->blockhash << endl
             << "Miner " << currentblock->mineraddress << " reward "
             << currentblock->miningreward << endl;
        if (currentblock->note != "") cout << currentblock->note << endl;
        for (int i = 0; i < currentblock->transactioncount; i++)
            printtransaction(currentblock->transactions[i]);
    } else if (choice == 3) {
        showwallets();
    } else {
        block* currentblock = chain.genesisblock;
        while (currentblock != NULL) {
            for (int i = 0; i < currentblock->transactioncount; i++)
                printtransaction(currentblock->transactions[i]);
            currentblock = currentblock->nextblock;
        }
        for (int i = 0; i < pool.transactioncount; i++)
            printtransaction(pool.transactions[i]);
    }
}

void verifyandprint() {
    string result = verifychain(chain, wallets, walletcount);
    if (result == "") cout << "Chain is valid\n";
    else cout << "VERIFY FAILED: " << result << endl;
}

void tamperdemo() {
    if (chain.length < 2) { cout << "Mine at least 1 block first\n"; return; }
    int blocknumber = getnumber("Pick block to tamper (1 to " +
                                to_string(chain.length - 1) + "): ",
                                1, chain.length - 1);
    block* currentblock = chain.genesisblock;
    for (int i = 0; i < blocknumber; i++)
        currentblock = currentblock->nextblock;
    cout << "\n--- Attack 1: timestamp ---\n";
    currentblock->timestamp++;
    cout << verifychain(chain, wallets, walletcount) << endl;
    currentblock->timestamp--;
    cout << "\n--- Attack 2: transaction units ---\n";
    if (currentblock->transactioncount > 1) {
        currentblock->transactions[1].units++;
        cout << verifychain(chain, wallets, walletcount) << endl;
        currentblock->transactions[1].units--;
    } else {
        currentblock->transactions[0].coinbasereward++;
        cout << verifychain(chain, wallets, walletcount) << endl;
        currentblock->transactions[0].coinbasereward--;
    }
    cout << "\n--- Attack 3: blockhash ---\n";
    string oldblockhash = currentblock->blockhash;
    currentblock->blockhash = "abc" + oldblockhash;
    cout << verifychain(chain, wallets, walletcount) << endl;
    currentblock->blockhash = oldblockhash;
    cout << "\n--- After restore ---\n";
    verifyandprint();
}

void savechain() {
    string filename;
    cout << "Filename: ";
    getline(cin, filename);
    if (savefile(filename, chain, wallets, walletcount, pool))
        cout << "Saved to " << filename << endl;
    else
        cout << "Save failed\n";
}

void loadchain() {
    string filename;
    cout << "Filename: ";
    getline(cin, filename);
    string result = loadfile(filename, chain, wallets, walletcount, pool);
    if (result != "") {
        cout << "Load failed: " << result << endl;
    } else {
        int maxid = 0;
        block* currentblock = chain.genesisblock;
        while (currentblock != NULL) {
            for (int i = 0; i < currentblock->transactioncount; i++)
                if (currentblock->transactions[i].id > maxid)
                    maxid = currentblock->transactions[i].id;
            currentblock = currentblock->nextblock;
        }
        for (int i = 0; i < pool.transactioncount; i++)
            if (pool.transactions[i].id > maxid) maxid = pool.transactions[i].id;
        transactioncounter = maxid + 1;
        minedblocks = 0;
        totalattempts = 0;
        totaltime = 0;
        rejectedcount = 0;
        cout << "Loaded " << filename << " (" << walletcount << " wallets, "
             << chain.length - 1 << " blocks)\n";
    }
}

void printstatistics() {
    int totaltransactions = 0;
    int totalfees = 0;
    block* currentblock = chain.genesisblock;
    while (currentblock != NULL) {
        totaltransactions += currentblock->transactioncount;
        for (int i = 0; i < currentblock->transactioncount; i++)
            totalfees += currentblock->transactions[i].fee;
        currentblock = currentblock->nextblock;
    }
    cout << "--- Statistics ---\n";
    cout << "Blocks mined in chain: " << chain.length - 1 << endl;
    cout << "Blocks mined this session: " << minedblocks << endl;
    cout << "Confirmed transactions: " << totaltransactions << endl;
    if (minedblocks > 0)
        cout << "Average mining time: " << totaltime / minedblocks << " s\n";
    cout << "Hash attempts: " << totalattempts << endl;
    if (walletcount > 0) {
        int richestindex = 0;
        for (int i = 1; i < walletcount; i++)
            if (wallets[i].balance > wallets[richestindex].balance)
                richestindex = i;
        cout << "Richest wallet: " << wallets[richestindex].ownername
             << " with " << wallets[richestindex].balance << " tokens\n";
    }
    cout << "Total fees collected: " << totalfees << endl;
    cout << "Rejected transactions: " << rejectedcount << endl;
    for (int i = 0; i < rejectedcount; i++)
        cout << "  - " << rejectedreasons[i] << endl;
}
