#include <iostream>
#include <string>
#include <fstream>
#include <ctime>
using namespace std;

// ==================== CHAIN IDENTITY (HematoChain) ====================
const string teamname = "HematoChain";
const int membercount = 3;
const string membernames[membercount] = {
    "Muhammad Azhmeer", "Ukasha Khan", "Nazir Ahmed"
};
const unsigned long long rollnumbers[membercount] = {
    597446, 615360, 607029     // seed order: Azhmeer, Nazir, Ukasha (never change)
};
const string genesismessage = "Every unit counts, every record is true.";

const unsigned long long seedstartvalue = 7ULL;
const unsigned long long seedmultiplier = 31ULL;
const int hashfinalrounds = 8;

const int startingdifficulty = 4;
const int startinggrant = 20;
const int halvinginterval = 3;
const int supplycap = 525;
const int initialreward = 100;

const int maxwallets = 50;
const int mempoolcapacity = 50;
const int maxtransactionsperblock = 10;
const int maxtransactionarraysize = maxtransactionsperblock + 1;
const int maxblocks = 1000;
const int bloodtypecount = 8;
const int maxrejectedtransactions = 100;

const int roledonor = 1, rolebloodbank = 2, rolehospital = 3;
const int transactioncollection = 1, transactiontransfer = 2,
          transactioncoinbase = 3;
const int statuspending = 0, statusconfirmed = 1, statusrejected = 2;

const string bloodnames[bloodtypecount] = {
    "O+", "O-", "A+", "A-", "B+", "B-", "AB+", "AB-"
};
const string rolenames[4] = {"", "Donor", "Blood Bank", "Hospital"};
const string transactiontypenames[4] = {
    "", "Collection", "Transfer", "Coinbase"
};
const string statusnames[3] = {"Pending", "Confirmed", "Rejected"};

// ==================== DATA STRUCTURES ====================
struct wallet {
    string ownername;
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
    string previoushash;
    string merkleroot;
    long long nonce;
    int difficulty;
    int mineraddress;
    int miningreward;
    string note;
    string blockhash;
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

// ==================== HASH (HematoChain custom, seeded by roll numbers) ====================
int hexcharvalue(char character) {
    if (character >= '0' && character <= '9') return character - '0';
    if (character >= 'a' && character <= 'f') return character - 'a' + 10;
    if (character >= 'A' && character <= 'F') return character - 'A' + 10;
    return 0;
}

unsigned long long rotateleft(unsigned long long value, int amount) {
    amount &= 63;
    if (amount == 0) return value;
    return (value << amount) | (value >> (64 - amount));
}

unsigned long long computeteamseed() {
    unsigned long long seed = seedstartvalue;
    for (int i = 0; i < membercount; i++)
        seed = seed * seedmultiplier + rollnumbers[i];
    return seed;
}

string myhash(const string& input) {
    unsigned long long seed = computeteamseed();
    unsigned long long lane[4];
    unsigned long long primes[4] = {
        11400714785074694791ULL, 14029467366897019727ULL,
        1609587929392839161ULL, 9650029242287828579ULL
    };
    unsigned long long goldenstep = 0x9E3779B97F4A7C15ULL;
    string hexdigits = "0123456789abcdef";
    string result = "";
    for (int i = 0; i < 4; i++)
        lane[i] = seed + (unsigned long long)(i + 1) * goldenstep;
    for (size_t position = 0; position < input.size(); position++) {
        unsigned long long charactervalue = (unsigned char)input[position];
        for (int i = 0; i < 4; i++) {
            lane[i] = lane[i] * primes[i];
            lane[i] = lane[i] + charactervalue + position;
            lane[i] = lane[i] ^ (lane[i] >> 29);
            lane[i] = rotateleft(lane[i], 17 + 7 * i);
            lane[i] = lane[i] + lane[(i + 3) % 4];
        }
    }
    lane[0] = lane[0] ^ ((unsigned long long)input.size() * primes[1]);
    for (int round = 0; round < hashfinalrounds; round++) {
        for (int i = 0; i < 4; i++) {
            lane[i] = lane[i] ^ lane[(i + 1) % 4];
            lane[i] = lane[i] * primes[(i + round) % 4];
            lane[i] = lane[i] ^ (lane[i] >> 32);
            lane[i] = rotateleft(lane[i], 11 + round);
        }
    }
    for (int i = 0; i < 4; i++)
        for (int shift = 60; shift >= 0; shift -= 4)
            result += hexdigits[(lane[i] >> shift) & 0xF];
    return result;
}

// ==================== TOY RSA CRYPTOGRAPHY ====================
long long powermod(long long base, long long exponent, long long modulus) {
    long long result = 1;
    base = base % modulus;
    while (exponent > 0) {
        if (exponent % 2 == 1) result = (result * base) % modulus;
        base = (base * base) % modulus;
        exponent = exponent / 2;
    }
    return result;
}

void generatekeypair(wallet& walletitem, int number) {
    // 11 primes give 55 different pairs, enough for all 50 wallets
    const int primecount = 11;
    long long primes[primecount] = {
        10007, 10009, 10037, 10039, 10061,
        10067, 10069, 10079, 10091, 10093, 10103
    };
    long long firstprime = 0, secondprime = 0;
    int pair = 0;
    for (int i = 0; i < primecount; i++) {
        for (int j = i + 1; j < primecount; j++) {
            if (pair == number) { firstprime = primes[i]; secondprime = primes[j]; }
            pair++;
        }
    }
    long long totient = (firstprime - 1) * (secondprime - 1);
    walletitem.modulus = firstprime * secondprime;
    walletitem.publicexponent = 17;
    for (long long k = 1; k < 17; k++) {
        if ((k * totient + 1) % 17 == 0)
            walletitem.privateexponent = (k * totient + 1) / 17;
    }
    walletitem.address = (int)((walletitem.modulus * 31 + 17) % 900000 + 100000);
}

string transactiondata(const transaction& transactionitem) {
    return to_string(transactionitem.id) + "|" +
           to_string(transactionitem.sender) + "|" +
           to_string(transactionitem.receiver) + "|" +
           to_string(transactionitem.transactiontype) + "|" +
           to_string(transactionitem.bloodtype) + "|" +
           to_string(transactionitem.units) + "|" +
           to_string(transactionitem.fee) + "|" +
           to_string(transactionitem.coinbasereward) + "|" +
           to_string(transactionitem.timestamp);
}

long long messagenumber(const transaction& transactionitem, long long modulus) {
    string hashvalue = myhash(transactiondata(transactionitem));
    long long result = 0;
    for (size_t i = 0; i < hashvalue.length(); i++)
        result = (result * 31 + (unsigned char)hashvalue[i]) % modulus;
    if (result < 2) result = 2;
    return result;
}

long long signtransaction(const transaction& transactionitem, const wallet& walletitem) {
    return powermod(messagenumber(transactionitem, walletitem.modulus),
                    walletitem.privateexponent, walletitem.modulus);
}

bool verifysignature(const transaction& transactionitem, const wallet& walletitem) {
    if (transactionitem.signature < 0 ||
        transactionitem.signature >= walletitem.modulus) return false;
    return powermod(transactionitem.signature, walletitem.publicexponent,
                    walletitem.modulus) ==
           messagenumber(transactionitem, walletitem.modulus);
}

// ==================== BLOCK HASH, MERKLE, POW, REWARD ====================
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

// ==================== WALLET HELPERS ====================
int findwalletindex(wallet wallets[], int walletcount, int address) {
    for (int i = 0; i < walletcount; i++)
        if (wallets[i].address == address) return i;
    return -1;
}

// ==================== BALANCE RECALCULATION ====================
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

// ==================== MEMPOOL ====================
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

// ==================== BLOCK CHAIN OPERATIONS ====================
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

// ==================== CHAIN VERIFICATION ====================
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

// ==================== PERSISTENCE ====================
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

// ==================== GLOBALS ====================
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

// ==================== INPUT ====================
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

// ==================== USER INTERFACE ====================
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

// ==================== MAIN ====================
int main() {
    chain.genesisblock = creategenesisblock();
    chain.latestblock = chain.genesisblock;
    chain.length = 1;
    cout << "=== HematoChain ===" << endl
         << "Every unit counts, every record is true." << endl
         << "Team: " << teamname << " (" << membernames[0] << ", "
         << membernames[1] << ", " << membernames[2] << ")" << endl;
    while (true) {
        cout << "\nWallet " << walletcount << "  Blocks " << chain.length - 1
             << "  Mempool " << pool.transactioncount << endl;
        cout << "1. Create wallet   2. Show wallets   3. Create transaction\n"
             << "4. Mine block      5. Explorer        6. Verify chain\n"
             << "7. Tamper demo     8. Save            9. Load\n"
             << "10. Statistics     0. Exit\n";
        int choice = getnumber("Choice: ", 0, 10);
        if (choice == 0) { freechain(chain); return 0; }
        else if (choice == 1) createwallet();
        else if (choice == 2) showwallets();
        else if (choice == 3) createtransaction();
        else if (choice == 4) mine();
        else if (choice == 5) explorer();
        else if (choice == 6) verifyandprint();
        else if (choice == 7) tamperdemo();
        else if (choice == 8) savechain();
        else if (choice == 9) loadchain();
        else if (choice == 10) printstatistics();
    }
}