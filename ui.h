// ui.h - Console menu actions and input validation.
#ifndef UI_H
#define UI_H

#include <string>
#include "types.h"

int getnumber(std::string message, int minimum, int maximum);
void createwallet();
void showwallets();
void createtransaction();
void mine();
void printtransaction(const transaction& t);
void explorer();
void verifyandprint();
void tamperdemo();
void savechain();
void loadchain();
void printstatistics();

#endif
