// main.cpp - starts the chain and runs the main menu
#include <iostream>
#include "config.h"
#include "block.h"
#include "state.h"
#include "ui.h"

using namespace std;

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
