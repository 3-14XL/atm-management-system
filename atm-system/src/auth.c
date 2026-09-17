#include <termios.h>
#include <unistd.h>
#include "header.h"

static const char *USERS = "./data/users.txt";

void loginMenu(char name[50], char pass[50])
{
    struct termios old_flags, new_flags;
    int has_terminal = isatty(fileno(stdin));
    system("clear");
    printf("\n\n\t\t======= ATM =======\n\nUsername: ");
    if (scanf("%49s", name) != 1) exit(EXIT_FAILURE);
    if (has_terminal && tcgetattr(fileno(stdin), &old_flags) == 0) {
        new_flags = old_flags;
        new_flags.c_lflag &= (tcflag_t)~ECHO;
        new_flags.c_lflag |= ECHONL;
        tcsetattr(fileno(stdin), TCSANOW, &new_flags);
    }
    printf("Password: ");
    if (scanf("%49s", pass) != 1) exit(EXIT_FAILURE);
    if (has_terminal) tcsetattr(fileno(stdin), TCSANOW, &old_flags);
}

int authenticateUser(struct User *u)
{
    FILE *fp = fopen(USERS, "r");
    struct User candidate;
    if (!fp) { perror("Unable to open users file"); return 0; }
    while (fscanf(fp, "%d %49s %49s", &candidate.id, candidate.name,
                  candidate.password) == 3)
        if (strcmp(candidate.name, u->name) == 0 && strcmp(candidate.password, u->password) == 0) {
            *u = candidate; fclose(fp); return 1;
        }
    fclose(fp);
    return 0;
}

int registerUser(struct User *u)
{
    FILE *fp = fopen(USERS, "a+");
    struct User candidate;
    int max_id = -1;
    if (!fp) { perror("Unable to open users file"); return 0; }
    printf("Choose a username: ");
    if (scanf("%49s", u->name) != 1) { fclose(fp); return 0; }
    printf("Choose a password: ");
    if (scanf("%49s", u->password) != 1) { fclose(fp); return 0; }
    rewind(fp);
    while (fscanf(fp, "%d %49s %49s", &candidate.id, candidate.name, candidate.password) == 3) {
        if (candidate.id > max_id) max_id = candidate.id;
        if (strcmp(candidate.name, u->name) == 0) { fclose(fp); printf("That username is already in use.\n"); return 0; }
    }
    u->id = max_id + 1;
    fprintf(fp, "%d %s %s\n", u->id, u->name, u->password);
    fclose(fp);
    return 1;
}

const char *getPassword(struct User u)
{
    static char password[50];
    FILE *fp = fopen(USERS, "r");
    struct User candidate;
    if (!fp) return "";
    while (fscanf(fp, "%d %49s %49s", &candidate.id, candidate.name, candidate.password) == 3)
        if (strcmp(candidate.name, u.name) == 0) { strcpy(password, candidate.password); fclose(fp); return password; }
    fclose(fp);
    return "";
}
