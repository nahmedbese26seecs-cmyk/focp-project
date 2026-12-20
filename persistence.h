// persistence.h - Saving and loading wallets, chain and mempool.
#ifndef PERSISTENCE_H
#define PERSISTENCE_H

#include <string>
#include <fstream>
#include "types.h"

std::string makeseal(const wallet& walletitem);
void writetransaction(std::ofstream& outputfile, const transaction& t);
std::string readline(std::ifstream& inputfile);
long long readnumber(std::ifstream& inputfile);
int readint(std::ifstream& inputfile);
transaction readtransaction(std::ifstream& inputfile);
bool transactioninchain(blockchain& chain, int transactionid);
bool savefile(std::string filename, blockchain& chain, wallet wallets[],
              int walletcount, mempool& pool);
std::string readfile(std::ifstream& inputfile, blockchain& newchain, wallet newwallets[],
                int& newwalletcount, mempool& newpool);
std::string loadfile(std::string filename, blockchain& chain, wallet wallets[],
                int& walletcount, mempool& pool);

#endif
