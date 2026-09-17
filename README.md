# ATM management system

A small, file-backed C ATM demo. Build and run it from the `atm-system`
directory:

```sh
make
./atm
```

The included data files provide example users (`Alice` and `Michel`), both with
password `q1w2e3r4t5y6`. It supports registration, account creation and lookup,
updates, deposits/withdrawals, removal, and ownership transfer.

This is an educational program: its file-based, plain-text passwords are not
appropriate for a real banking system.
