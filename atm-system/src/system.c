#include "header.h"

static const char *RECORDS = "./data/records.txt";

static int read_record(FILE *fp, struct Record *r)
{
    return fscanf(fp, "%d %d %99s %d %d/%d/%d %99s %d %lf %9s",
                  &r->id, &r->userId, r->name, &r->accountNbr,
                  &r->deposit.month, &r->deposit.day, &r->deposit.year,
                  r->country, &r->phone, &r->amount, r->accountType) == 11;
}

static void write_record(FILE *fp, const struct Record *r)
{
    fprintf(fp, "%d %d %s %d %d/%d/%d %s %d %.2f %s\n\n", r->id, r->userId,
            r->name, r->accountNbr, r->deposit.month, r->deposit.day,
            r->deposit.year, r->country, r->phone, r->amount, r->accountType);
}

static void pause_screen(void)
{
    int c;
    printf("\nPress Enter to return to the menu...");
    while ((c = getchar()) != '\n' && c != EOF) {}
    if (c != EOF) getchar();
}

static void show_record(const struct Record *r)
{
    printf("\nAccount number: %d\nOpened: %02d/%02d/%d\nCountry: %s\nPhone: %d\nBalance: $%.2f\nType: %s\n",
           r->accountNbr, r->deposit.month, r->deposit.day, r->deposit.year,
           r->country, r->phone, r->amount, r->accountType);
}

static int account_belongs(const struct Record *r, struct User u, int number)
{
    return r->userId == u.id && r->accountNbr == number;
}

static FILE *open_records(const char *mode)
{
    FILE *fp = fopen(RECORDS, mode);
    if (!fp) perror("Unable to open records file");
    return fp;
}

void createNewAcc(struct User u)
{
    FILE *fp = open_records("a+");
    struct Record r = {0}, existing;
    int max_id = -1;
    if (!fp) { pause_screen(); return; }
    printf("\n===== New account =====\nDate (mm/dd/yyyy): ");
    if (scanf("%d/%d/%d", &r.deposit.month, &r.deposit.day, &r.deposit.year) != 3) goto invalid;
    printf("Account number: ");
    if (scanf("%d", &r.accountNbr) != 1) goto invalid;
    rewind(fp);
    while (read_record(fp, &existing)) {
        if (existing.id > max_id) max_id = existing.id;
        if (account_belongs(&existing, u, r.accountNbr)) { printf("This account number already exists for you.\n"); fclose(fp); pause_screen(); return; }
    }
    r.id = max_id + 1; r.userId = u.id; strcpy(r.name, u.name);
    printf("Country: "); if (scanf("%99s", r.country) != 1) goto invalid;
    printf("Phone number: "); if (scanf("%d", &r.phone) != 1) goto invalid;
    printf("Initial deposit: $"); if (scanf("%lf", &r.amount) != 1 || r.amount < 0) goto invalid;
    printf("Type (saving/current/fixed01/fixed02/fixed03): ");
    if (scanf("%9s", r.accountType) != 1) goto invalid;
    fseek(fp, 0, SEEK_END); write_record(fp, &r); fclose(fp);
    printf("Account created successfully.\n"); pause_screen(); return;
invalid:
    printf("Invalid input; account was not created.\n"); fclose(fp); pause_screen();
}

void checkAllAccounts(struct User u)
{
    FILE *fp = open_records("r"); struct Record r; int found = 0;
    if (!fp) { pause_screen(); return; }
    printf("\n===== Accounts owned by %s =====\n", u.name);
    while (read_record(fp, &r)) if (r.userId == u.id) { show_record(&r); found = 1; }
    if (!found) printf("No accounts found.\n");
    fclose(fp); pause_screen();
}

void checkAccount(struct User u)
{
    FILE *fp; struct Record r; int number, found = 0;
    printf("Account number: ");
    if (scanf("%d", &number) != 1) { printf("Invalid account number.\n"); pause_screen(); return; }
    fp = open_records("r"); if (!fp) { pause_screen(); return; }
    while (read_record(fp, &r)) if (account_belongs(&r, u, number)) { show_record(&r); found = 1; break; }
    if (!found) printf("Account not found or not owned by you.\n");
    fclose(fp); pause_screen();
}

static int replace_account(struct User u, int number, struct Record replacement, int remove_it)
{
    FILE *in = open_records("r"), *out; struct Record r; int found = 0;
    if (!in) return 0;
    out = fopen("./data/records.tmp", "w");
    if (!out) { perror("Unable to create temporary records file"); fclose(in); return 0; }
    while (read_record(in, &r)) {
        if (account_belongs(&r, u, number)) { found = 1; if (!remove_it) write_record(out, &replacement); }
        else write_record(out, &r);
    }
    fclose(in);
    if (fclose(out) != 0 || rename("./data/records.tmp", RECORDS) != 0) { perror("Unable to save records"); return 0; }
    return found;
}

static int find_account(struct User u, int number, struct Record *result)
{
    FILE *fp = open_records("r"); struct Record r;
    if (!fp) return 0;
    while (read_record(fp, &r)) if (account_belongs(&r, u, number)) { *result = r; fclose(fp); return 1; }
    fclose(fp); return 0;
}

void updateAccount(struct User u)
{
    struct Record r; int number;
    printf("Account number: ");
    if (scanf("%d", &number) != 1 || !find_account(u, number, &r)) { printf("Account not found.\n"); pause_screen(); return; }
    printf("New country: "); if (scanf("%99s", r.country) != 1) { printf("Invalid input.\n"); pause_screen(); return; }
    printf("New phone number: "); if (scanf("%d", &r.phone) != 1) { printf("Invalid input.\n"); pause_screen(); return; }
    if (replace_account(u, number, r, 0)) printf("Account updated.\n");
    pause_screen();
}

void makeTransaction(struct User u)
{
    struct Record r; int number, choice; double amount;
    printf("Account number: ");
    if (scanf("%d", &number) != 1 || !find_account(u, number, &r)) { printf("Account not found.\n"); pause_screen(); return; }
    printf("[1] Deposit  [2] Withdraw: ");
    if (scanf("%d", &choice) != 1) { printf("Invalid transaction.\n"); pause_screen(); return; }
    printf("Amount: $");
    if (scanf("%lf", &amount) != 1 || amount <= 0 || (choice == 2 && amount > r.amount) || (choice != 1 && choice != 2)) { printf("Invalid transaction or insufficient funds.\n"); pause_screen(); return; }
    r.amount += choice == 1 ? amount : -amount;
    if (replace_account(u, number, r, 0)) printf("Transaction complete. New balance: $%.2f\n", r.amount);
    pause_screen();
}

void removeAccount(struct User u)
{
    int number;
    printf("Account number to remove: ");
    if (scanf("%d", &number) != 1) { printf("Invalid account number.\n"); pause_screen(); return; }
    if (replace_account(u, number, (struct Record){0}, 1)) printf("Account removed.\n"); else printf("Account not found.\n");
    pause_screen();
}

void transferOwnership(struct User u)
{
    struct Record r; FILE *users; struct User target; int number; char name[50];
    printf("Account number: ");
    if (scanf("%d", &number) != 1 || !find_account(u, number, &r)) { printf("Account not found.\n"); pause_screen(); return; }
    printf("New owner's username: ");
    if (scanf("%49s", name) != 1) { printf("Invalid username.\n"); pause_screen(); return; }
    users = fopen("./data/users.txt", "r");
    if (!users) { perror("Unable to open users file"); pause_screen(); return; }
    while (fscanf(users, "%d %49s %49s", &target.id, target.name, target.password) == 3 && strcmp(target.name, name) != 0) {}
    if (feof(users)) { fclose(users); printf("User not found.\n"); pause_screen(); return; }
    fclose(users); r.userId = target.id; strcpy(r.name, target.name);
    if (replace_account(u, number, r, 0)) printf("Ownership transferred to %s.\n", target.name);
    pause_screen();
}
