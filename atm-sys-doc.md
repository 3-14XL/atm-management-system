# ATM SYSTEM DOCUMENTATION

## How it works

The system is a small file-based ATM program. It authenticates a user from users.txt, then lets that user create and view account records in records.txt.

```text
Makefile
└─ builds atm from main.c + auth.c + system.c

main.c
├─ starts program
├─ calls auth.c for login
└─ calls system.c for account actions

auth.c
└─ reads data/users.txt to validate a username/password

system.c
├─ writes new accounts to data/records.txt
└─ reads records.txt to show accounts owned by the logged-in user

header.h
└─ shared structs and function declarations used by all .c files
```

### 1. Building the program

The atm-system/Makefile combines:

- atm-system/src/main.c
- atm-system/src/auth.c
- atm-system/src/system.c

into an executable called atm.

It should be run from the atm-system directory because both source files use relative paths such as ./data/users.txt.

### 2. Shared definitions

atm-system/src/header.h is included by every source file.

It ensures they all agree on the same data layouts:

```C
struct User
```

holds the current user’s ID, username, and password.

```C
struct Record
```

holds one bank-account record: account number, balance, country, account type, dates, and related fields.

It also declares functions that one source file calls from another, such as loginMenu, createNewAcc, and checkAllAccounts.

### 3. Program startup and login

Execution begins in main() in main.c.

```text
main()
├─ creates struct User u
├─ initMenu(&u)
└─ mainMenu(u)
```

initMenu shows:

1. Login
2. Register
3. Exit

Only login is actually implemented.

When the user chooses login, main.c calls this function from auth.c:

```C
loginMenu(u->name, u->password);
```

That function:

1. Clears the terminal.
2. Reads the username into u.name.
3. Disables terminal echo.
4. Reads the password into u.password without displaying it.
5. Restores normal terminal behavior.

Next, main.c calls:

```C
getPassword(*u)
```

from auth.c.

getPassword opens atm-system/data/users.txt, searches it line by line for the entered username, and attempts to return that user’s stored password. main.c compares the stored
password against the typed one using strcmp.

If they match, the user reaches the main ATM menu. Otherwise, the program displays an error and exits.

### 4. Main ATM menu

After authentication, mainMenu(u) in main.c displays eight choices.

Currently, only these work:

- 1- Create a new account
- 4- Check list of owned account
- 8- Exit

The update, account-details, transaction, removal, ownership-transfer, and registration actions are placeholders and do not yet have implementations.

### 5. Creating an account

Selecting option 1 calls this system.c function:

```C
createNewAcc(u);
```

Its intended flow is:

```text
Open records.txt
↓
Ask for date and account number
↓
Read every stored record
↓
Reject a duplicate account number for this user
↓
Ask for country, phone, deposit amount, and account type
↓
Append the new account to records.txt
↓
Show success prompt
```

The current user u is passed into the function so the new record can be associated with that username and user ID.

getAccountFromFile is the helper that parses one record at a time from records.txt.

saveAccountToFile is meant to write a completed record to records.txt.

### 6. Viewing owned accounts

Selecting option 4 calls:

```C
checkAllAccounts(u);
```

This function:

1. Opens atm-system/data/records.txt.
2. Reads each account record using getAccountFromFile.
3. Compares the record’s owner username against u.name.
4. Prints only the accounts belonging to the authenticated user.
5. Closes the file and offers to return to the main menu or exit.

So account ownership is currently determined by a username stored alongside each record.

### 7. Returning or exiting

system.c provides two navigation helpers:

- success(u) displays a success message, then lets the user return to the main menu or exit.
- stayOrReturn(...) is intended for failed lookups, allowing retry, return to menu, or exit. It is not called by the currently implemented features.

### Current state versus intended state

The intended design is clear, but the current code is incomplete and has defects:

- saveAccountToFile contains compile errors, preventing a successful build.
- Login’s getPassword returns a pointer to a local variable, making the password comparison unreliable.
- Registration and five ATM operations are unimplemented.
- The account ID is not assigned when creating an account.
- The main menu normally handles one action only unless a called function explicitly returns to it.
- Passwords are stored as plain text in users.txt, which is unsuitable for a real banking application.

**In short:** the program is designed around two text files—one for credentials and one for account records—with main.c coordinating the menu, auth.c handling authentication, and
system.c handling account data.

## auth.c

It implements the login prompt and password lookup.

1. #include <termios.h>
     Imports terminal-control functions, used to hide the password while it is typed.

2. #include "header.h"
     Imports standard library headers plus struct User:
      - name[50]
      - password[50]

3. char *USERS = "./data/users.txt";
     Declares the users-file path, but this variable is currently unused—getPassword writes the same path directly.

### loginMenu

1. void loginMenu(char a[50], char pass[50])
     Receives two character buffers from the caller. It stores the entered username in a and password in pass.

2. struct termios oflags, nflags;
     Creates:
      - oflags: the terminal’s original configuration.
      - nflags: a modified copy used while entering the password.

3. system("clear");
     Clears the terminal screen.

4. printf(...) and scanf("%s", a);
     Shows the application title and reads a username into a.

5. tcgetattr(fileno(stdin), &oflags);
     Reads the current settings for standard input—the terminal—and saves them in oflags.

6. nflags = oflags;
     Copies the normal terminal settings so they can be adjusted without losing the original version.

7. nflags.c_lflag &= ~ECHO;
     Turns off terminal echo. Keystrokes typed for the password will not appear on screen.

8. nflags.c_lflag |= ECHONL;
     Keeps the newline visible when the user presses Enter, so the terminal moves to the next line.

9. tcsetattr(..., &nflags)
     Applies those changed terminal settings immediately (TCSANOW).

10. The error block using perror and exit(1)
     If password hiding cannot be enabled, it prints the system error and terminates the program.

11. scanf("%s", pass);
     Prompts for and reads the hidden password into pass.

12. tcsetattr(..., &oflags)
     Restores the original terminal settings, ensuring later input behaves normally.

### getPassword

1. const char *getPassword(struct User u)
     Accepts a User value containing the username and returns the matching stored password, or "no user found".

2. FILE *fp;
     Declares a pointer used to access the users text file.

3. struct User userChecker;
     Temporary storage for one username/password record read from the file.

4. fopen("./data/users.txt", "r")
     Opens the users file in read-only mode. If it fails, the program prints an error and exits.

5. while (fscanf(fp, "%s %s", userChecker.name, userChecker.password) != EOF)
     Reads records containing two whitespace-separated values: username and password. It continues until the file ends.

6. strcmp(userChecker.name, u.name) == 0
     Compares the username just read from the file with the username supplied by the caller. 0 means they match.

7. fclose(fp);
     Closes the file as soon as the matching user is found.

8. char *buff = userChecker.password; return buff;
     Intends to return that user’s password. However, this is a bug: userChecker is a local variable, so its password array becomes invalid once the function returns. The caller’s
     strcmp may appear to work sometimes, but this is undefined behavior.

9. If no match is found, fclose(fp); return "no user found";
     Closes the file and returns a fixed string indicating the username was absent.

Important safety issues:

- Every scanf("%s", ...) and fscanf("%s %s", ...) can overflow its 50-character buffer. Use width limits such as %49s.
- Passwords are stored and compared as plain text, which is unsafe for a real banking system.
- getPassword should not return a pointer to userChecker.password; it should copy into caller-owned memory, return a User, or authenticate inside the function.

## header.h

It defines shared types and function declarations for other source files.

1. #include <stdio.h>
   Makes input/output features available, such as printf, scanf, FILE, fopen, and fclose.

2. #include <stdlib.h>
   Provides utilities such as exit() and system().

3. #include <string.h>
   Provides string functions such as strcmp().

4. struct Date { int month, day, year; };
   Defines a custom Date type containing three integers:
   - month
   - day
   - year

   Example: struct Date d = {9, 16, 2026};

5. struct Record { ... };
   Defines the data stored for a bank-account record:
   - id: unique record ID.
   - userId: ID of the user who owns the account.
   - name: account holder’s name.
   - country: account holder’s country.
   - phone: phone number.
   - accountType: account category, such as savings or current.
   - accountNbr: bank account number.
   - amount: money currently in the account.
   - deposit: a Date representing deposit-related date information.
   - withdraw: a Date representing withdrawal-related date information.

6. struct User { ... };
   Defines a system user:
   - id: user identifier.
   - name[50]: username, with space for up to 49 characters plus the terminating '\0'.
   - password[50]: password buffer with the same capacity.

7. Authentication function declarations:
   - void loginMenu(char a[50], char pass[50]);
   Declares the login prompt function from auth.c. It fills the two supplied arrays with the username and password.

   - void registerMenu(char a[50], char pass[50]);
   Declares a registration prompt function, likely implemented elsewhere.

   - const char *getPassword(struct User u);
   Declares the function that looks up a user’s stored password.

8. System function declarations:
   - void createNewAcc(struct User u);
   Creates an account for the supplied user.

   - void mainMenu(struct User u);
   Displays the main menu for the logged-in user.

   - void checkAllAccounts(struct User u);
   Shows the user’s accounts.

The main purpose of this file is to give every .c file the same definition of User, Record, and Date, while also letting files call functions implemented in other source files.

## main.c

It controls the application’s overall flow: start screen → login/register → main ATM menu.

### mainMenu

1. void mainMenu(struct User u)
   Receives the currently logged-in user. The whole User struct is copied into u.

2. int option;
   Stores the number chosen from the ATM menu.

3. system("clear");
   Clears the terminal before displaying the main menu.

4. Lines 7–16: printf(...)
   Prints the eight available actions:
   - Create account
   - Update account
   - Check account details
   - List owned accounts
   - Transaction
   - Remove account
   - Transfer ownership
   - Exit

5. scanf("%d", &option);
   Reads the user’s numeric menu choice into option.

6. switch (option)
   Selects the appropriate action based on that number.
   - case 1: createNewAcc(u);
   Calls the account-creation function for the logged-in user.

   - case 2
   Not implemented yet. The comments are placeholders for an update-account function.

   - case 3
   Not implemented yet. Intended for viewing details of an existing account.

   - case 4: checkAllAccounts(u);
   Calls the function that lists the logged-in user’s accounts.

   - case 5
   Not implemented yet. Intended for transactions.

   - case 6
   Not implemented yet. Intended for account deletion.

   - case 7
   Not implemented yet. Intended for transferring account ownership.

   - case 8: exit(1);
   Immediately ends the program. Conventionally, a normal exit uses exit(0); 1 usually signals an error.

   - default
   Runs if the user enters a number outside 1–8, printing Invalid operation!.

7. break;
   Stops execution from falling into the next case.

One important behavior: after a valid action finishes, mainMenu returns and the program ends. It does not automatically redisplay the menu unless the called function itself returns to it.

### initMenu

1. void initMenu(struct User *u)
   Receives a pointer to a User struct. This allows the function to fill in the actual u created in main.

2. int r = 0;
   A flag controlling the loop:
   - 0: keep showing/processing startup choices.
   - 1: stop the startup loop.

3. int option;
   Holds the user’s login/register/exit menu selection.

4. Lines 59–64
   Clears the screen and prints the startup choices:
   - Login
   - Register
   - Exit

5. while (!r)
   Repeats while r is zero. Since !0 is true, the menu loop starts immediately.

6. scanf("%d", &option);
   Reads the startup menu choice.

7. case 1: login
   loginMenu(u->name, u->password); calls the login function from auth.c. It fills:
   - u->name with the entered username.
   - u->password with the entered password.

8. strcmp(u->password, getPassword(*u)) == 0
   Looks up the password stored for that username, then compares it to the password entered by the user:
   - strcmp(...) == 0: passwords match.
   - Any other value: passwords differ.

9. If the passwords match, it prints Password Match!.
10. Otherwise, it prints an error and uses exit(1) to terminate the entire application.
11. r = 1;
   Ends the startup loop after a successful login.

12. case 2: register
   Registration is not implemented. It still sets r = 1, meaning the program proceeds to mainMenu even though no user has been registered or logged in. That means u may contain uninitialized data.

13. case 3: exit
   Ends the program immediately with exit(1).

14. default
   Runs if the user enters a number other than 1, 2, or 3, then leaves r as zero so the loop asks again.

### main

1. int main()
   This is where program execution begins.

2. struct User u;
   Creates a variable to hold the active user’s ID, username, and password. Its fields are initially uninitialized.

3. initMenu(&u);
   Passes the address of u to the startup menu so login can write the entered username and password into it.

4. mainMenu(u);
   After initMenu finishes, passes the user data to the main ATM menu.

5. return 0;
   Indicates normal completion if execution reaches this point.

Important issues:

- getPassword(*u) currently returns a pointer to local memory in auth.c, so this password comparison has undefined behavior.
- scanf("%d", ...) does not handle non-numeric input safely.
- The registration path enters the main menu without initializing a real user.
- mainMenu only processes one selected action, then normally exits instead of looping back to the menu.

## system.c

It contains the account-record helpers, account creation flow, and account-listing flow.

One important note first: as written, saveAccountToFile has syntax/type errors on lines 24–26, so this file will not compile until those are corrected.

### Shared file path

1. const char *RECORDS = "./data/records.txt";
   Stores the location of the text file containing account records.

### getAccountFromFile

1. int getAccountFromFile(FILE *ptr, char name[50], struct Record '*r)
   Reads one account record from an already-open file:
   - ptr: file to read.
   - name: destination for the account owner’s username.
   - r: destination for the account details.

2. fscanf(ptr, "%d %d %s ...", ...)
   Attempts to parse one record in this format:

   recordId userId username accountNumber month/day/year country phone amount accountType

3. &r->id, &r->userId, &r->accountNbr, etc.
   The & passes the address of each numeric field so fscanf can store the values there.

4. name, r->country, and r->accountType
   These arrays already act as memory addresses, so they are passed without &.

5. != EOF
   Returns 1 when a record is read and 0 when the file ends. This lets callers use it in a while loop.

### saveAccountToFile

1. void saveAccountToFile(FILE *ptr, struct User u, struct Record r)
   Intended to write one account record to the file.

2. fprintf(ptr, "...", ...)
   The format string is intended to write all fields, followed by two newlines.

3. Lines 24–26 are incorrect:

   &r->id,
   &u->id
   &u->name,

   Problems:
   - r and u are values, not pointers, so r->id and u->id are invalid. They should use r.id and u.id.
   - Numeric values should be passed directly to %d, not by address.
   - A comma is missing after u.id.
   - The code should pass u.name, not &u->name.

   The intended beginning likely was:

   r.id, u.id, u.name,

4. The remaining values—account number, deposit date, country, phone, amount, and type—are passed in the order expected by the format string.

### stayOrReturn

1. void stayOrReturn(int notGood, void f(struct User u), struct User u)
   A navigation helper:
   - notGood: indicates whether an operation succeeded.
   - f: a function to retry, such as an account lookup function.
   - u: current user.

2. If notGood == 0
   It clears the terminal and displays Record not found!!.

3. It asks whether to:
   - Enter 0 to retry by calling f(u).
   - Enter 1 to return to mainMenu(u).
   - Enter 2 to exit normally with exit(0).

4. invalid: and goto invalid;
   The label repeats the prompt after an invalid choice. A loop would normally be clearer than goto.

5. If notGood != 0
   It asks only whether to return to the main menu or exit.

6. The final if (option == 1)
   Sends the user back to mainMenu; any other value exits with exit(1).

### success

1. void success(struct User u)
   Displays a success message and asks whether the user wants to return to the main menu or exit.

2. If input is 1
   Calls mainMenu(u).

3. If input is 0
   Terminates the program. It uses exit(1), though exit(0) would conventionally indicate a normal exit.

4. Any other input
   Prints an error and jumps back to invalid: to ask again.

### createNewAcc

1. struct Record r;
   Holds the new account being created.

2. struct Record cr;
   Holds an existing record while checking whether the account number is already in use.

3. char userName[50];
   Holds the username read from each existing record.

4. FILE *pf = fopen(RECORDS, "a+");
   Opens records.txt for reading and appending:
   - Existing records can be read.
   - New records are always written at the end.
   - The code does not check whether opening the file failed.

5. noAccount:
   A label used to restart account creation if the account already exists.

6. It asks for:
   - Current date, stored in r.deposit.
   - Account number, stored in r.accountNbr.

7. while (getAccountFromFile(pf, userName, &cr))
   Reads every account record currently in the file.

8. strcmp(userName, u.name) == 0 && cr.accountNbr == r.accountNbr
   Checks whether both:
   - The record belongs to the current user.
   - Its account number matches the proposed new one.

9. If that match is found
   It warns the user and jumps to noAccount to re-enter the date and account number.

10. It then asks for country, phone number, amount, and account type, saving each in r.
11. saveAccountToFile(pf, u, r);
   Intended to append the new record to the file.

12. fclose(pf);
   Closes the file.

13. success(u);
   Shows the success navigation prompt.

Important problems in this function:

- r.id is never assigned before being written.
- After searching the file once, the file cursor is at end-of-file. If duplicate detection restarts through goto noAccount, it should call rewind(pf) first; otherwise the next duplicate check will not scan prior records.

- scanf("%s", r.country) and scanf("%s", r.accountType) can overflow their arrays.
- fopen is not checked for failure.
- A username containing spaces cannot be stored or read because %s stops at whitespace.

### checkAllAccounts

1. void checkAllAccounts(struct User u)
   Lists all records belonging to the logged-in user.

2. char userName[100];
   Stores the username read from a file record. Only 50 characters are required to match getAccountFromFile’s intended username size.

3. struct Record r;
   Stores each account record as it is read.

4. fopen(RECORDS, "r");
   Opens the records file for reading. This should also be checked for failure before reading.

5. It clears the screen and prints the currently logged-in username.
6. while (getAccountFromFile(pf, userName, &r))
   Reads each record until the file ends.

7. strcmp(userName, u.name) == 0
   Displays a record only when its stored username matches the logged-in user.

8. The printf block
   Shows account number, date, country, phone, deposited amount, and account type.

9. fclose(pf);
   Closes the records file.

10. success(u);
   Lets the user return to the main menu or exit.

One display inconsistency: the input date format is month/day/year, but the account-list output prints day/month/year while still labeling it as the deposit date.

## Makefile

It tells make how to build the ATM program.

1. objects = src/main.o src/system.o src/auth.o
   Defines a variable named objects containing the three object files needed for the program:
   - src/main.o from src/main.c
   - src/system.o from src/system.c
   - src/auth.o from src/auth.c

   Object files are compiled machine-code pieces that have not yet been linked into a complete executable.

2. atm : $(objects)
   Defines the default build target, named atm.

   When you run:

   ```bash
   make
   ```

   make attempts to build atm. Before doing so, it ensures every file in $(objects) exists and is current.

3. cc -o atm $(objects)
   Links the three object files into an executable named atm.
   - cc: the C compiler/linker command.
   - -o atm: names the final output file atm.
   - $(objects): expands to the three object files.

4. How the .o files are compiled
   No explicit compile rule is defined for src/main.o, src/system.o, or src/auth.o. make therefore uses its built-in implicit C rule, essentially equivalent to:

   cc -c src/main.c -o src/main.o
   cc -c src/system.c -o src/system.o
   cc -c src/auth.c -o src/auth.o

5. main.o : src/header.h
   Intended to say: rebuild main.o if src/header.h changes.

   However, the actual generated file is src/main.o, not main.o. Therefore this dependency does not apply to the object file used by the build.

6. Lines 7–13: kbd.o, command.o, display.o, etc.
   These similarly declare that several object files depend on src/header.h.

   But those source/object files do not exist in this project, and none are part of $(objects). They appear to be leftover lines from another project or an earlier Makefile template.

7. clean :
   Defines a cleanup target. It has no prerequisites.

8. rm -f $(objects)
   Removes the three generated object files without complaining if they do not exist.

   Run it with:

   make clean

**Important details:**

- make clean does not remove the compiled atm executable—only the .o files.
- Header dependencies should use src/main.o, src/system.o, and src/auth.o; otherwise changes to header.h may not trigger recompilation.
- The Makefile does not define compiler warning flags. A more diagnostic build would use flags such as -Wall -Wextra -Werror.
- Given the current system.c errors, make will fail during compilation before it can link atm.

## How it was fixed

**1. Account saving did not compile: Repaired the compile-breaking account save logic**
    **Issue:** In atm-system/src/system.c, saveAccountToFile used pointer syntax on normal structs (r->id), took addresses of values passed to fprintf, and missed a comma.
    **Fix:** Replaced it with a correct record writer that serializes IDs, owner, date, balance, and account type consistently.

**2. Most ATM menu choices were placeholders: Added registration, account update/details, transactions, removal, and ownership transfer.**
    **Issue:** Options 2, 3, 5, 6, and 7 in atm-system/src/main.c had no implementation.
    **Fix:**  Added account update, single-account details, deposits/withdrawals, deletion, and ownership transfer in atm-system/src/system.c.

**3. Authentication was unreliable: Fixed login validation and unsafe password-return behavior.**
    **Issue:** getPassword() returned a pointer to a local stack buffer, which became invalid after the function returned. Login also never loaded the authenticated user’s numeric ID.
    **Fix:** Added authenticateUser(), which validates both username and password, then copies the complete stored user record into the active session. getPassword() now uses safe persistent storage for compatibility.

**4. Unsafe input and incomplete file handling: Added safer bounded input parsing and account/file error handling.**
    **Issue:** Several %s reads had no maximum length, risking buffer overflow; records-file opens were not always checked; malformed input could leave the program in a bad state.
    **Fix:** Added field-width limits such as %49s/%99s, validates transaction amounts and insufficient funds, and checks file-open failures before operating on data.

**5. Build setup was incomplete: Improved Makefile warnings and clean target.**
    **Issue:** The atm-system/Makefile had irrelevant dependency targets, no warning flags, and clean left the executable behind.
    **Fix:** Added standard C/warning flags, made all object files depend on the shared header, and made clean remove both object files and atm.

**6. Documentation no longer described the actual project state: Updated README.**
    **Issue:** The old documentation said key features were missing and that the project did not compile.
    **Fix:** Updated README.md with current build/run instructions, supported features, and the important warning that plain-text file credentials make this unsuitable for real banking use.
