# Bank Management System (C++)

A simple, fully-functional console-based bank management system written in C++. It supports account creation, deposit/withdrawal, transfers, balance inquiries, transaction history, and simple file-based persistence.

## Features

- Create account (savings/current)
- List/search accounts
- Deposit / Withdraw with validation
- Transfer between accounts
- View balance and transaction history
- Close account (soft-delete)
- Data persisted to `data/accounts.csv` and `data/transactions.csv`

## Build and Run (Windows, MinGW g++)

```powershell
# Build
g++ -std=c++17 -O2 -I include src/*.cpp -o build/bms.exe

# Run
./build/bms.exe
```

If you have MSVC instead, you can build with:

```powershell
cl /std:c++17 /EHsc /I include src\*.cpp /Fe:build\bms.exe
```

## Project Structure

- `include/` headers
- `src/` source files
- `data/` CSV persistence
- `build/` output binaries

## Notes

- No external dependencies
- Files are created on first run if missing
- All I/O is synchronous and safe for a single-user console app

## Next steps

- Add authentication/roles
- Add interest calculation and scheduled jobs
- Replace file store with SQLite
