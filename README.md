# Bill Management System (C)

A console program written in C that helps people track, forecast, and budget their monthly bills (electric, water, internet, and more). It also has roles for company admins who manage billing rates, and a programmer account that controls the system. All data is stored in plain text files, so no database is needed.

## Features

**For users**
- Add bills by type and company (Electric, Water, Internet, Telecommunications, Food/Groceries, Rent, Others), or enter your own custom company
- View, edit, delete, and mark bills as paid
- Notifications for unpaid, due-soon, overdue bills and company rate updates
- **Forecast next bill** (weighted moving average; for Electric and Water it can use your usage and the company's rates)
- **Trend and analysis** with a simple ASCII chart of the last 12 months
- **Ranking of rates** to find the cheapest company
- **Smart budgeting**: enter your salary and get a suggestion of which bills to pay first when funds are not enough
- Request to become a company admin

**For company admins**
- Edit the company's billing rates (users get a notification)
- See analytics for their company and for all companies of the same bill type

**For the programmer (system admin)**
- Approve or reject admin requests and assign a bill type and company
- Add or remove global bill types and companies
- View admin accounts

## Roles

| Role | How you get it |
|---|---|
| `USER` | Create an account from the main menu |
| `COMPANY_ADMIN` | A user sends a request, and the programmer approves it |
| `PROGRAMMER` | Defined in `data/accounts.txt` |

**Default programmer login:** `programmer` / `programmer123`. Change it in `data/accounts.txt` before you share the program.

## How to Build and Run

You need a C compiler (GCC).

**Windows** (MinGW / MSYS2 / Code::Blocks) and **Linux / macOS**:
```bash
gcc -Wall -Wextra -O2 -o billmanager main.c
./billmanager          # on Windows: billmanager.exe
```
Or, if you have `make`: `make` then `./billmanager`.

Run the program from the project folder, because it looks for the `data/` folder next to where you start it. If the data files are missing, they are created automatically on first run.

## Project Structure

```
├── main.c                 The whole program
├── Makefile               Optional build shortcut
└── data/                  Text files used as the database
    ├── accounts.txt           username,password,role,company
    ├── billtypes.txt          GLOBAL,type,needs_usage   or   USER,username,type,needs_usage
    ├── companies.txt          type,company,PUBLIC   or   type,company,USER,username
    ├── rates.txt              type,company,component,value
    ├── bills.txt              username,type,company,amount,issued,due,status,usage   (created at run time)
    ├── admin_requests.txt     username,contact,company,status   (created at run time)
    ├── notification.txt       rate update messages   (created at run time)
    ├── preferred_companies.txt, salary.txt, usage.txt   (created at run time)
```

Only `accounts.txt`, `billtypes.txt`, `companies.txt`, and `rates.txt` come with the project as starting data. The other files are created when you use the program and are ignored by git, so personal data is not uploaded.

You can edit the files by hand to add companies, bill types, or rates (one entry per line, comma separated).

## Sample Data

Included companies: Meralco, Visayan Electric (VECO), Davao Light, CEBECO, Manila Water, Maynilad Water, MCWD, Baguio Water District, Davao City Water District, PLDT, Converge ICT, Globe At Home, Smart Communications, and Globe Telecom. Sample rates are included for Meralco, VECO, Manila Water, and Maynilad.

## Notes and Limitations

- Passwords are stored as plain text. This is fine for a school project, but a real system should hash them.
- Dates must be typed as `YYYY-MM-DD`. Invalid dates are rejected.
- If a user changes their username, bills saved under the old name are not renamed automatically.
- Rate types are guessed from the component name (names containing "Charge" or "Rate" are treated as per-unit).
- Commas are not allowed inside saved text, because they separate the fields in the files.

## Author

Dane Ian Alvarez, BSIT (Software Engineering), Cebu Technological University – Main Campus

## License

For educational purposes only.
