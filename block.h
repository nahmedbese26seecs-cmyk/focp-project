// block.h - Block and chain basics: Merkle root, block hash, proof check, reward, linked list.
#ifndef BLOCK_H
#define BLOCK_H

#include <string>
#include "types.h"

std::string merkleroot(block* blockitem);
std::string computeblockhash(block* blockitem);
bool goodproof(const std::string& hashvalue, int difficulty);
int rewardfor(int height);
block* creategenesisblock();
void appendblock(blockchain& chain, block* blockitem);
void freechain(blockchain& chain);

#endif
