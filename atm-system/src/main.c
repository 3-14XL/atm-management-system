#include "header.h"

static int readOption(void)
{
    int option, c;
    if (scanf("%d", &option) == 1) return option;
    while ((c = getchar()) != '\n' && c != EOF) {}
    return -1;
}

void mainMenu(struct User u)
{
    for (;;) {
        system("clear");
        printf("\n\n\t\t======= ATM =======\n\n[1] Create a new account\n[2] Update account information\n[3] Check account details\n[4] Check owned accounts\n[5] Make transaction\n[6] Remove account\n[7] Transfer ownership\n[8] Exit\n\nChoice: ");
        switch (readOption()) {
        case 1: createNewAcc(u); break; case 2: updateAccount(u); break;
        case 3: checkAccount(u); break; case 4: checkAllAccounts(u); break;
        case 5: makeTransaction(u); break; case 6: removeAccount(u); break;
        case 7: transferOwnership(u); break; case 8: return;
        default: printf("Invalid operation.\n"); break;
        }
    }
}

void initMenu(struct User *u)
{
    for (;;) {
        int option;
        system("clear");
        printf("\n\n\t\t======= ATM =======\n\n[1] Login\n[2] Register\n[3] Exit\n\nChoice: ");
        option = readOption();
        if (option == 1) { loginMenu(u->name, u->password); if (authenticateUser(u)) return; printf("Invalid username or password.\n"); }
        else if (option == 2) { if (registerUser(u)) { printf("Registration successful.\n"); return; } }
        else if (option == 3) return;
        else printf("Invalid operation.\n");
    }
}

int main(void) { struct User u = {0}; initMenu(&u); if (u.name[0]) mainMenu(u); return 0; }
