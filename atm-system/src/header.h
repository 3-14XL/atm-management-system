#ifndef ATM_HEADER_H
#define ATM_HEADER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct Date { int month, day, year; };
struct Record {
    int id, userId;
    char name[100], country[100];
    int phone;
    char accountType[10];
    int accountNbr;
    double amount;
    struct Date deposit, withdraw;
};
struct User { int id; char name[50], password[50]; };

void initMenu(struct User *u);
void mainMenu(struct User u);
void loginMenu(char name[50], char pass[50]);
int authenticateUser(struct User *u);
int registerUser(struct User *u);
const char *getPassword(struct User u);
void createNewAcc(struct User u);
void updateAccount(struct User u);
void checkAccount(struct User u);
void checkAllAccounts(struct User u);
void makeTransaction(struct User u);
void removeAccount(struct User u);
void transferOwnership(struct User u);

#endif
