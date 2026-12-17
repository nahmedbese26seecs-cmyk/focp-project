// config.h - chain identity and all fixed settings
#ifndef CONFIG_H
#define CONFIG_H

#include <string>

const std::string teamname = "HematoChain";
const int membercount = 3;
const std::string membernames[membercount] = {
    "Muhammad Azhmeer", "Ukasha Khan", "Nazir Ahmed"
};
const unsigned long long rollnumbers[membercount] = {
    597446, 615360, 607029     // seed order: Azhmeer, Nazir, Ukasha (never change)
};
const std::string genesismessage = "Every unit counts, every record is true.";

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

const std::string bloodnames[bloodtypecount] = {
    "O+", "O-", "A+", "A-", "B+", "B-", "AB+", "AB-"
};
const std::string rolenames[4] = {"", "Donor", "Blood Bank", "Hospital"};
const std::string transactiontypenames[4] = {
    "", "Collection", "Transfer", "Coinbase"
};
const std::string statusnames[3] = {"Pending", "Confirmed", "Rejected"};

#endif
