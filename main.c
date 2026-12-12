#include <stdio.h>
#include <stdlib.h>
#include <string.h> // For string operations (strcmp, strcpy, strtok, etc.)
#include <time.h>   // For automatic time/date functions
#include <ctype.h>  // For character checks

#ifdef _WIN32
#include <direct.h>  // _mkdir on Windows
#define MAKE_DIR(path) _mkdir(path)
#else
#include <strings.h> // strcasecmp on Linux/macOS
#include <sys/stat.h>
#include <sys/types.h>
#define MAKE_DIR(path) mkdir(path, 0755)
#endif

// ------------------------------------------------------------
//                          DATABASE
// ------------------------------------------------------------
#define DATA_DIR "data/" // Base folder for all data files
//-------------------------------------------------------------
#define ACCOUNTS_FILE DATA_DIR "accounts.txt" // Stores all user accounts
#define BILLTYPES_FILE DATA_DIR "billtypes.txt" // Stores bill type
#define COMPANIES_FILE DATA_DIR "companies.txt" // Stores list of companies
#define RATES_FILE DATA_DIR "rates.txt" // Stores company billing rates
#define ADMIN_REQ_FILE DATA_DIR "admin_requests.txt" // Stores admin access requests
#define NOTIF_FILE DATA_DIR "notification.txt" // Stores system notifications
#define BILLS_FILE DATA_DIR "bills.txt" // Stores user bills and payment data
#define PREF_COMP_FILE DATA_DIR "preferred_companies.txt" // Stores preferred companies per user
#define SALARY_FILE DATA_DIR "salary.txt" // Stores salary info (if used)
#define USAGE_FILE DATA_DIR "usage.txt" // Stores usage (kWh / m3) entered by users
#define TEMP_FILE DATA_DIR "temp_del.txt" // Temporary file used when deleting lines

// -----------------------------------------------------------------
// SYSTEM LIMITS / MAXIMUM ALLOWABLE RECORD COUNTS - to avoid errors
// ------------------------------------------------------------------
#define MAX_LINE 500 // Maximum characters per line when reading files
#define MAX_TYPES 500 // Maximum number of bill types
#define MAX_COMPANIES 500 // Maximum number of companies
#define MAX_BILLS 500 // Maximum number of bills stored
#define MAX_USERS 500 // Maximum number of user accounts

// ------------------------------------------------------ Utilities --------------------------------------------------------------
//=====================================
//  Clear the screen (works on Windows, Linux and macOS)
//=====================================
void clear_screen()
{
    // If the keyboard input was closed (Ctrl+Z / Ctrl+D), stop instead of looping forever
    if (feof(stdin)) {printf("\nInput closed. Goodbye!\n"); exit(0);}
#ifdef _WIN32
    system("cls");
#else
    printf("\033[H\033[2J\033[3J"); // ANSI: move cursor home and clear the screen
    fflush(stdout);
#endif
}

//=====================================
//  Check a date written as YYYY-MM-DD (also checks real month/day, leap years)
//=====================================
int valid_date(const char *d)
{
    int y, m, day;
    char extra;
    if (strlen(d) != 10 || d[4] != '-' || d[7] != '-') {return 0;}
    if (sscanf(d, "%4d-%2d-%2d%c", &y, &m, &day, &extra) != 3) {return 0;}
    if (y < 2000 || y > 2100 || m < 1 || m > 12 || day < 1) {return 0;}
    int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0) {days[1] = 29;}
    return day <= days[m - 1];
}

//=====================================
//  Open a data file safely.
//  - Reading a file that does not exist yet creates an empty one first,
//    so the program never crashes on a missing file.
//  - If the file really cannot be opened, show a clear message and stop.
//=====================================
FILE *safe_fopen(const char *path, const char *mode)
{
    FILE *f = fopen(path, mode);
    if (!f && mode[0] == 'r')
    {
        MAKE_DIR(DATA_DIR);        // make sure the data folder exists
        f = fopen(path, "a");      // create an empty file
        if (f) {fclose(f); f = fopen(path, mode);}
    }
    if (!f)
    {
        printf("\nERROR: cannot open '%s'.\n", path);
        printf("Make sure the 'data' folder exists next to the program and is writable.\n");
        exit(1);
    }
    return f;
}

//=====================================
//  Create the data folder and files on first run
//=====================================
void init_data_files()
{
    const char *files[] = {ACCOUNTS_FILE, BILLTYPES_FILE, COMPANIES_FILE, RATES_FILE, ADMIN_REQ_FILE,
                           NOTIF_FILE, BILLS_FILE, PREF_COMP_FILE, SALARY_FILE, USAGE_FILE};
    MAKE_DIR(DATA_DIR);
    for (int i = 0; i < (int)(sizeof(files) / sizeof(files[0])); i++)
    {
        FILE *f = fopen(files[i], "a"); // "a" creates the file if missing, keeps it if it exists
        if (f) {fclose(f);}
    }

    // If these two files are empty (first run without the sample data), fill in the basics
    FILE *f = fopen(BILLTYPES_FILE, "r");
    if (f)
    {
        int empty = (fgetc(f) == EOF);
        fclose(f);
        if (empty)
        {
            f = fopen(BILLTYPES_FILE, "w");
            if (f)
            {
                fputs("GLOBAL,Electric,YES\nGLOBAL,Water,YES\nGLOBAL,Internet,YES\nGLOBAL,Telecommunications,YES\n"
                      "GLOBAL,Food/Groceries,NO\nGLOBAL,Rent,NO\nGLOBAL,Others,NO\n", f);
                fclose(f);
            }
        }
    }
    f = fopen(ACCOUNTS_FILE, "r");
    if (f)
    {
        int empty = (fgetc(f) == EOF);
        fclose(f);
        if (empty)
        {
            f = fopen(ACCOUNTS_FILE, "w");
            if (f) {fputs("programmer,programmer123,PROGRAMMER,\n", f); fclose(f);} // default programmer account
        }
    }
}
//=====================================
//  ENTER to continue
//=====================================
void wait_enter()
{
    printf("Press ENTER to continue...");
    while (getchar() != '\n' && !feof(stdin)) {} //Keep reading keys until we see ENTER (\n)
}

void wait_enter_2()
{
    int c;
    // flush any leftover characters
    while ((c = getchar()) != '\n' && c != EOF) {}

    printf("Press ENTER to continue...");
    while (getchar() != '\n' && !feof(stdin)) {} //Keep reading keys until we see ENTER (\n)
}
//=============================================================================================
//Trim newline and carriage characters from a string. (\n - new line, \r first line)
//=============================================================================================
void trimnl(char *s)
{
    if (!s) {return;}// If string is NULL, do nothing
    s[strcspn(s, "\r\n")] = 0;// Overwrite the first newline/carriage with '\0' (end of a string)
}

//=====================================
// To not include spaces
//=====================================
int has_space(const char *s)
{
    while (*s) // Loop through each character
    {
        if (*s == ' '){return 1;}// Found a space -> return true
        s++; // Move to next character
    }
    return 0;// No spaces found
}


//=====================================
// Safe prompt read (no spaces)
//=====================================
void read_token(char *out, int n)
{
    char fmt[16];
    snprintf(fmt, sizeof(fmt), "%%%ds", n - 1); // read at most n-1 characters (no buffer overflow)
    if (scanf(fmt, out) != 1) // Read a word (no spaces)
    {
        out[0] = '\0';// If reading fails, return an empty string
    }
    // Consume the rest of the line so next input isn't affected
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

//=====================================
// Read a line including spaces
//=====================================
void read_line(char *out, int n)
{
    if (!fgets(out, n, stdin)) // Try reading a whole line
    {
        out[0] = 0; // If it fails, make it empty
        return;
    }
    trimnl(out); // Remove the ENTER
}

//=====================================
// Set current date in YYYY-MM-DD
//=====================================
void current_date(char *out, int n)
{
    time_t t = time(NULL); // Get the current time
    struct tm *tm = localtime(&t); // Break it into year/month/day

    // Put it into the text like "2025-12-05"
    snprintf(out, n, "%04d-%02d-%02d",tm->tm_year + 1900,tm->tm_mon + 1,tm->tm_mday);
    //tm->tm_year + 1900,             // Computer counts years from 1900
    // tm->tm_mon + 1,                 // Months start at 0, so add 1
    // tm->tm_mday);                   // The day of the month
}

//================================================================
// This compares two dates that look like: "2025-12" and "2024-03"
//================================================================
int cmp_yyyymm(const char *a, const char *b) {
    return strcmp(a, b);                     // Compare the two date strings
}


// ----------------------------------------------- Account helpers --------------------------------------------------------------
//=====================================
// Checks if a username already exists
//=====================================
int username_exists(const char *username)
{
    FILE *f = safe_fopen(ACCOUNTS_FILE, "r");   // Open the account list so we can read it
    char line[MAX_LINE], u[128], p[128], r[64], c[128];

    // Read the file line by line (each line = one account)
    while (fgets(line, sizeof(line), f))
    {
        trimnl(line);// Clean the line (remove ENTER)

        if (sscanf(line, "%127[^,],%127[^,],%63[^,],%127[^\n]", u,p,r,c) >= 3) //read it in pattern in the file,
        {
            if (strcmp(u, username) == 0) //check if it exist
            {
                fclose(f);
                return 1;                  // Username found!
            }
        }
    }
    fclose(f);
    return 0;                              // No matching username found
}
//=====================================
//  Add a new account to the list
//=====================================
int append_account(const char *username, const char *password, const char *role, const char *company)
{
    FILE *f = safe_fopen(ACCOUNTS_FILE, "a"); //Open file
    fprintf(f, "%s,%s,%s,%s\n", username, password, role, company ? company : ""); //Write it in pattern, if no company write empty (company ? company : "" )
    fclose(f);
    return 1; //Succes
}

//=====================================
// Rewrite the accounts file using a new set of lines.
//=====================================
int rewrite_accounts(char newlines[][MAX_LINE], int count)
{
    FILE *f = safe_fopen(ACCOUNTS_FILE, "w"); //Open file
    for (int i=0;i<count;i++) {fprintf(f, "%s\n", newlines[i]);} //Rewrite
    fclose(f); //Close
    return 1; //Succes
}

//=====================================
// Get a user's role and company.
//=====================================
int get_account_role_company(const char *username, char *outRole, char *outCompany)
{
    FILE *f = safe_fopen(ACCOUNTS_FILE, "r");
    char line[MAX_LINE], u[128], p[128], r[64], c[128];
    while (fgets(line, sizeof(line), f))
    {
        trimnl(line);
        if (sscanf(line, "%127[^,],%127[^,],%63[^,],%127[^\n]", u,p,r,c) >= 3)
        {
            if (strcmp(u, username) == 0)
            {
                strcpy(outRole, r); // Tell what the role is
                if (outCompany) {strcpy(outCompany, c);}    // If they want the company too
                fclose(f);
                return 1;// Found!
            }
        }
    }
    fclose(f);
    return 0;// !Found!
}

//=====================================================================
// Change an account's role/company (used when approving admin requests)
//=====================================================================
int set_account_role_company(const char *username, const char *newRole, const char *newCompany)
{
    FILE *f = safe_fopen(ACCOUNTS_FILE, "r");
    char lines[MAX_USERS][MAX_LINE];
    int count = 0;
    char line[MAX_LINE], u[128], p[128], r[64], c[128];

    /* First, load ALL lines into memory (copy notebook pages). */
    while (fgets(line, sizeof(line), f))
    {
        trimnl(line);
        strcpy(lines[count++], line);
    }
    fclose(f);

    int changed = 0;
    /* Find the line with this username */
    for (int i=0;i<count;i++)
    {
        /* Break it into username,password,role,company again */
        if (sscanf(lines[i], "%127[^,],%127[^,],%63[^,],%127[^\n]", u,p,r,c) >= 3)
        {
            /* If this is the kid we want to modify */
            if (strcmp(u, username) == 0)
            {
                /* Make a new line with updated role and company */
                char newline[MAX_LINE];
                snprintf(newline, sizeof(newline),"%s,%s,%s,%s", u, p, newRole,newCompany ? newCompany : "");
                strcpy(lines[i], newline);   // Replace old line with new one
                changed = 1;
                break;
            }
        }
    }
    // If we changed something, rewrite the whole accounts file
    if (changed){return rewrite_accounts(lines, count);}
    return 0; // Nothing changed
}

//===============================================
// Delete ALL occurrences of username from a file
//===============================================
void delete_user_entries_in_file(const char *filename, const char *username, int fieldIndex)
{
    FILE *fp = safe_fopen(filename, "r");     // Open the file to READ it
    FILE *temp = safe_fopen(TEMP_FILE, "w");  // Make a NEW empty file to write into

    char line[MAX_LINE];// This holds each line we read
    while (fgets(line, sizeof(line), fp))
    {
        // Copy the line first, then split it into comma-separated fields
        char copy[MAX_LINE];
        snprintf(copy, sizeof(copy), "%s", line);
        trimnl(copy);

        // Walk to the wanted field (0 = first, 1 = second, ...)
        char *field = copy;
        for (int i = 0; i < fieldIndex && field; i++)
        {
            field = strchr(field, ',');
            if (field) {field++;}
        }

        int match = 0;
        if (field)
        {
            char *end = strchr(field, ',');
            if (end) {*end = '\0';}
            match = (strcmp(field, username) == 0); // EXACT match only (not "contains")
        }

        if (!match) {fputs(line, temp);} // Keep every line that is NOT this user's
    }

    fclose(fp);// Close old file
    fclose(temp);// Close new file

    remove(filename);              // Throw away the old file
    rename(TEMP_FILE, filename);   // Replace it with the cleaned file
}

//===============================================
// Delete ALL data of a user from ALL the files
//===============================================
void delete_all_user_data(const char *username)
{
    delete_user_entries_in_file(BILLS_FILE, username, 0);      // bills:      username,type,company,...
    delete_user_entries_in_file(SALARY_FILE, username, 0);     // salary:     username,amount
    delete_user_entries_in_file(USAGE_FILE, username, 0);      // usage:      username,type,company,usage
    delete_user_entries_in_file(PREF_COMP_FILE, username, 0);  // preferred:  username,type,company
    delete_user_entries_in_file(BILLTYPES_FILE, username, 1);  // custom types: USER,username,type,needs (GLOBAL lines are never touched)
    // Notifications are shared by everyone (rate updates), so they are not deleted here.
    // The admin request is NOT deleted: its status (APPROVED / REJECTED) is kept as a record.
}

// ----------------------------------------------- Bill types functions --------------------------------------------------------------
//===============================================
// Load global bill types into arrays
//===============================================

int load_global_billtypes(char types[][64], int needsCompany[], int *count)
{
    *count = 0;
    FILE *f = safe_fopen(BILLTYPES_FILE, "r");
    char line[MAX_LINE];
    while (fgets(line, sizeof(line), f) && *count < MAX_TYPES)
    {
        trimnl(line);
        if (strncmp(line, "GLOBAL,", 7) == 0)
        {
            char tmp[512];
            strcpy(tmp, line+7);
            char *p = strtok(tmp, ",");
            char *q = strtok(NULL, ",");
            if (p)
            {
                strncpy(types[*count], p, 64);
                if (q && (strcmp(q,"YES")==0)) {needsCompany[*count] = 1;}
                else {needsCompany[*count] = 0;}
                (*count)++;
            }
        }
    }
    fclose(f);

    //ensure "Others" is last
    for (int i=0;i<*count;i++)
    {
        if (strcasecmp(types[i], "Others")==0)
        {
            char t[64]; int nc = needsCompany[i];
            strcpy(t, types[i]);

            // shift left
            for (int j=i;j<*count-1;j++) { strcpy(types[j], types[j+1]); needsCompany[j]=needsCompany[j+1]; }
            strcpy(types[*count-1], t); needsCompany[*count-1]=nc;
            break;
        }
    }
    return 1;
}

//===============================================
// Add global bill types
//===============================================
int add_global_billtype(const char *type, int needsCompanyFlag)
{
    FILE *f = safe_fopen(BILLTYPES_FILE, "a");
    fprintf(f, "GLOBAL,%s,%s\n", type, needsCompanyFlag ? "YES":"NO");
    fclose(f);
    return 1;
}

//===============================================
// Put user bill types into arrays
//===============================================
int load_user_types(const char *username, char types[][64], int *count)
{
    *count = 0;
    FILE *f = safe_fopen(BILLTYPES_FILE, "r");
    char line[MAX_LINE];
    while (fgets(line, sizeof(line), f) && *count < MAX_TYPES)
    {
        trimnl(line);
        if (strncmp(line, "USER,", 5) == 0)
        {
            char copy[MAX_LINE]; strcpy(copy, line+5);
            char *user = strtok(copy, ",");
            char *type = strtok(NULL, ",");
            if (user && type && strcmp(user, username) == 0)
            {
                strncpy(types[*count], type, 64);
                (*count)++;
            }
        }
    }
    fclose(f);
    return 1;
}

//===============================================
// Load user bill and Global types into arrays
//===============================================
void show_billtypes_for_user(const char *username, char typesOut[][64], int needsCompanyOut[], int *countOut)
{
    int gcount = 0; // Number of global bill types
    char gtypes[MAX_TYPES][64]; int gneeds[MAX_TYPES]; // Temporary arrays to hold global types and their needs
    load_global_billtypes(gtypes, gneeds, &gcount);    // Load global bill types into gtypes and gneeds

    // Copy global types to output arrays
    int idx = 0;                                       // Index for output arrays
    for (int i = 0; i < gcount; i++) {
        strcpy(typesOut[idx], gtypes[i]);             // Copy global type name
        needsCompanyOut[idx] = gneeds[i];             // Copy whether it needs company info
        idx++;                                        // Move to next output index
    }

    // Load user-specific types
    int ucount = 0;                                    // Number of user-specific types
    char utypes[MAX_TYPES][64];                        // Temporary array to hold user types
    load_user_types(username, utypes, &ucount);        // Load user's types into utypes
    for (int i = 0; i < ucount; i++)
    {
        strcpy(typesOut[idx], utypes[i]);             // Copy user type name
        needsCompanyOut[idx] = 0;                     // User types do not require company by default
        idx++;                                        // Move to next output index
    }

    /* Ensure "Others" type appears last */
    for (int i = 0; i < idx; i++)
    {
        if (strcasecmp(typesOut[i], "Others") == 0 || strcasecmp(typesOut[i], "Other") == 0)
        {
            char tmp[64]; int needt = needsCompanyOut[i]; // Temporarily save the "Others" entry
            strcpy(tmp, typesOut[i]);
            // Shift all following entries one position up
            for (int j = i; j < idx - 1; j++) {
                strcpy(typesOut[j], typesOut[j + 1]);
                needsCompanyOut[j] = needsCompanyOut[j + 1];
            }
            strcpy(typesOut[idx - 1], tmp); // Place "Others" at the end
            needsCompanyOut[idx - 1] = needt;
            break; // Only move the first "Others" found
        }
    }

    *countOut = idx; // Return total number of types
}

//===============================================
// ADd USER bill types
//===============================================
void add_billtype_user(const char *username, const char *type, const char *needs)
{
    FILE *f = safe_fopen(BILLTYPES_FILE, "a");              // Open the bill types file in append mode
    fprintf(f, "USER,%s,%s,%s\n", username, type, needs); // Write new user-specific bill type entry
    fclose(f);                                         // Close file to save changes
}

// ----------------------------------------------- Companies functions --------------------------------------------------------------
//===============================================
// Load companies
//===============================================

int load_companies_for(const char *billtype, const char *username, char comps[][128], int *count)
{
    *count = 0;// Initialize count of companies to 0
    FILE *f = safe_fopen(COMPANIES_FILE, "r");  // Open the companies file in read mode
    char line[MAX_LINE];                // Buffer to store each line
    // Read the file line by line until end-of-file or max companies reached
    while (fgets(line, sizeof(line), f) && *count < MAX_COMPANIES)
    {
        trimnl(line);                   // Remove newline character at end of line, if any
        char bt[128], cname[128], vis[128]; // Temporary buffers to parse bill type, company name, visibility
        // Parse line: billtype, company name, visibility/user info
        if (sscanf(line, "%127[^,],%127[^,],%127[^\n]", bt, cname, vis) >= 2)
        {
            if (strcmp(bt, billtype) == 0)  // Check if bill type matches
            {
                if (strcmp(vis, "PUBLIC") == 0)
                {
                    // PUBLIC company: available to all users
                    strncpy(comps[(*count)++], cname, 128);
                }
                else if (strncmp(vis, "USER,", 5) == 0)
                {
                    // Private company: available to a specific user
                    char *u = vis + 5;// Skip "USER," prefix
                    if (username && strcmp(u, username) == 0)
                    {
                        strncpy(comps[(*count)++], cname, 128); // Add if matches current user
                    }
                }
            }
        }
    }
    fclose(f);  // Close the companies file
    // Ensure "Others" appears last in the list
    for (int i = 0; i < *count; i++)
    {
        if (strcasecmp(comps[i], "Others") == 0 || strcasecmp(comps[i], "Other") == 0)
        {
            char tmp[128]; strcpy(tmp, comps[i]);       // Temporarily save "Others"
            for (int j = i; j < *count - 1; j++)       // Shift other companies up
                strcpy(comps[j], comps[j + 1]);
            strcpy(comps[*count - 1], tmp);            // Place "Others" at the end
            break;                                     // Only move the first occurrence
        }
    }
    return 1;// Return success
}

//===============================================
// Add companies
//===============================================
int add_company(const char *billtype, const char *companyName, const char *visibility)
{
    // Do not add the same company twice (same bill type, name and visibility)
    {
        char wanted[512], line[MAX_LINE];
        snprintf(wanted, sizeof(wanted), "%s,%s,%s", billtype, companyName, visibility);
        FILE *chk = safe_fopen(COMPANIES_FILE, "r");
        while (fgets(line, sizeof(line), chk))
        {
            trimnl(line);
            if (strcasecmp(line, wanted) == 0) {fclose(chk); return 1;} // already there
        }
        fclose(chk);
    }

    FILE *f = safe_fopen(COMPANIES_FILE, "a"); // Open the companies file in append mode
    fprintf(f, "%s,%s,%s\n", billtype, companyName, visibility); // Write new company entry
    fclose(f); // Close file to save changes
    return 1; // Return success
}

//===============================================
// Choose companies
//===============================================

void choose_company_for_type(const char *username, const char *billtype, char *companyOut)
{
    char comps[MAX_COMPANIES][128];  // Array to hold company names
    int ccount = 0;                  // Number of companies loaded
    load_companies_for(billtype, username, comps, &ccount); // Load available companies for this bill type
    clear_screen();                   // Clear the console screen
    printf("\n=============================\n");
    printf("      Choose Company\n");
    printf("=============================\n");

    // List available companies
    for (int i = 0; i < ccount; i++) {printf("%2d) %s\n", i + 1, comps[i]);}

    // Add options for custom company or cancel
    printf("%2d) Enter custom company\n", ccount + 1);
    printf(" 0) Cancel\n-----------------------------\nChoice: ");

    int c; // User choice
    if (scanf("%d", &c) != 1) { // Validate input
        int cc;
        while ((cc = getchar()) != '\n' && cc != EOF) {} // Clear input buffer
        return; // Exit if invalid input
    }
    if (c == 0) {return; }// Cancel option
    if (c == ccount + 1)                // User chooses to enter a custom company
    {
        char cname[128];
        while (getchar() != '\n' && !feof(stdin)) {}   // Clear leftover newline from previous input
        printf("Enter company name: ");
        read_line(cname, sizeof(cname)); // Read full line for company name
        strcpy(companyOut, cname);      // Save entered company
        char vis[160];
        snprintf(vis, sizeof(vis), "USER,%s", username ? username : "");
        add_company(billtype, cname, vis); // Add it to company list as user-specific
    }
    else if (c >= 1 && c <= ccount)    // User chooses from the list
    {
        strcpy(companyOut, comps[c - 1]); // Save selected company
    }
}

// ------------------------------------------------------ Rates -----------------------------------------------------------------------
//===============================================
// Load all rates for a company into arrays
//===============================================
int load_rates_for(const char *billtype, const char *company, char comps[][128], double vals[], int *count)
{
    *count = 0;// Initialize component count to 0
    FILE *f = safe_fopen(RATES_FILE, "r");  // Open the rates file in read mode
    char line[MAX_LINE];// Buffer to store each line from the file

    // Read the file line by line until end-of-file or max of 200 components
    while (fgets(line, sizeof(line), f) && *count < 200)
    {
        trimnl(line);// Remove newline character at the end of the line, if any
        char bt[128], cname[128], comp[128], valstr[128]; // Temporary buffers for parsing
        // Parse line: billtype, company, component name, value
        if (sscanf(line, "%127[^,],%127[^,],%127[^,],%127[^\n]", bt, cname, comp, valstr) >= 4)
        {
            // Check if this line matches the requested bill type and company
            if (strcmp(bt, billtype) == 0 && strcmp(cname, company) == 0)
            {
                strncpy(comps[*count], comp, 128);  // Copy component name to output
                vals[*count] = atof(valstr);        // Convert value string to double and store
                (*count)++;                         // Increase count of components found
            }
        }
    }
    fclose(f);   // Close the rates file
    return 1;    // Return success
}

//===============================================
// Update rate for a particular component
//===============================================
int set_rate_component(const char *billtype, const char *company, const char *component, double value)
{
    FILE *f = safe_fopen(RATES_FILE, "r");
    char lines[500][MAX_LINE];
    int n=0;
    char line[MAX_LINE], bt[128], cname[128], comp[128], valstr[128];
    while (fgets(line, sizeof(line), f))
    {
        trimnl(line);
        strcpy(lines[n++], line);
    }
    fclose(f);
    int updated = 0;
    for (int i=0;i<n;i++)
    {
        if (sscanf(lines[i], "%127[^,],%127[^,],%127[^,],%127[^\n]", bt, cname, comp, valstr) >= 4)
        {
            if (strcmp(bt, billtype)==0 && strcmp(cname, company)==0 && strcmp(comp, component)==0)
            {
                snprintf(lines[i], sizeof(lines[i]), "%s,%s,%s,%.2f", billtype, company, component, value);
                updated = 1;
            }
        }
    }
    if (!updated)
    {
        snprintf(lines[n++], MAX_LINE, "%s,%s,%s,%.2f", billtype, company, component, value);
    }
    FILE *out = safe_fopen(RATES_FILE, "w");
    for (int i=0;i<n;i++) fprintf(out, "%s\n", lines[i]);
    fclose(out);
    return 1;
}

// ----------------------------------------------- Admin Requests --------------------------------------------------------------
//===============================================
// Check Pending
//===============================================
int is_admin_request_pending(const char *username)
{
    FILE *f = safe_fopen(ADMIN_REQ_FILE, "r");
    char line[512];
    char uname[64], contact[64], notes[256], status[16];
    while (fgets(line, sizeof(line), f))
    {
        trimnl(line);
        if (sscanf(line, "%63[^,],%63[^,],%255[^,],%15s", uname, contact, notes, status) >= 4)
        {
            if (strcmp(uname, username) == 0 && strcasecmp(status, "PENDING") == 0)
            {
                fclose(f);
                return 1;
            }
        }
    }
    fclose(f);
    return 0;
}

//===============================================
// Check Rejected
//===============================================
int is_admin_request_rejected(const char *username)
{
    FILE *f = safe_fopen(ADMIN_REQ_FILE, "r");
    char line[512];
    char uname[64], contact[64], notes[256], status[16];
    while (fgets(line, sizeof(line), f))
        {
        trimnl(line);
        if (sscanf(line, "%63[^,],%63[^,],%255[^,],%15s", uname, contact, notes, status) >= 4)
        {
            if (strcmp(uname, username) == 0 && strcasecmp(status, "REJECTED") == 0)
            {
                fclose(f);
                return 1;
            }
        }
    }
    fclose(f);
    return 0;
}

//===============================================
// Add request
//===============================================
int add_admin_request(const char *username, const char *contact, const char *notes)
{
    FILE *f = safe_fopen(ADMIN_REQ_FILE, "a"); // Open the admin request file in append mode
    fprintf(f, "%s,%s,%s,PENDING\n", username, contact, notes); // Status is set to "PENDING" by default
    fclose(f); // Close the file to save changes
    return 1; // Return 1 to indicate the request was successfully added
}

//===============================================
// Load admin requests into arrays
//===============================================
int load_admin_requests(char users[][64], char contact[][64], char notes[][256], char status[][32]) {
    int c = 0;
    FILE *f = safe_fopen(ADMIN_REQ_FILE, "r");
    char line[MAX_LINE];
    while (fgets(line, sizeof(line), f) && c < MAX_USERS)
    {
        trimnl(line);
        char u[64], con[64], n[256], s[32];
        if (sscanf(line, "%63[^,],%63[^,],%255[^,],%31[^\n]", u, con, n, s) >= 4)
        {
            if (strcmp(s, "PENDING") == 0)
            {
                strcpy(users[c], u); strcpy(contact[c], con); strcpy(notes[c], n); strcpy(status[c], s);
                c++;
            }
        }
    }
    fclose(f);
    return c;
}

//===============================================
// Update admin requests
//===============================================
// Changes the PENDING request of this user. (Using the username fixes a bug where the
// position in the "pending" list was used as a position in the whole file.)
int update_admin_request_status(const char *username, const char *newStatus)
{
    FILE *fp = safe_fopen(ADMIN_REQ_FILE, "r");
    char lines[MAX_USERS][512];
    int count = 0;
    // Load all lines
    while (fgets(lines[count], sizeof(lines[count]), fp))
    {
        if (lines[count][0] == '\n' || lines[count][0] == '\r') {continue;}  // skip blank line
        count++;
        if (count >= MAX_USERS) {break;}
    }
    fclose(fp);

    // Find the PENDING request that belongs to this user
    int index = -1;
    char u[64], c[64], n[256], s[64];
    for (int i = 0; i < count; i++)
    {
        if (sscanf(lines[i], "%63[^,],%63[^,],%255[^,],%63[^\n]", u, c, n, s) == 4 &&
            strcmp(u, username) == 0 && strcasecmp(s, "PENDING") == 0)
        {
            index = i;
            break;
        }
    }
    if (index < 0) {return 0;}

    // Replace status
    snprintf(lines[index], sizeof(lines[index]),"%s,%s,%s,%s\n", u, c, n, newStatus);

    // Rewrite file
    fp = safe_fopen(ADMIN_REQ_FILE, "w");

    for (int i = 0; i < count; i++) {fputs(lines[i], fp);}

    fclose(fp);
    return 1;
}

// ----------------------------------------------- Preferred companies --------------------------------------------------------------
//===============================================
// give company, so automatic
//===============================================
int get_preferred_company(const char *username, const char *billtype, char *outCompany)
{
    FILE *f = safe_fopen(PREF_COMP_FILE, "r");    // Open the preferred companies file in read mode
    char line[MAX_LINE], u[64], bt[64], comp[128]; // Buffers for line parsing: username, bill type, company

    // Read the file line by line
    while (fgets(line, sizeof(line), f))
    {
        trimnl(line);  // Remove newline character from the end of the line
        if (sscanf(line, "%63[^,],%63[^,],%127[^\n]", u, bt, comp) >= 3)  // Parse line into username, bill type, and company
        {
            // Check if both username and bill type match
            if (strcmp(u, username) == 0 && strcmp(bt, billtype) == 0)
            {
                strcpy(outCompany, comp); // Copy the preferred company to output buffer
                fclose(f);                // Close the file
                return 1;                 // Found preferred company
            }
        }
    }
    fclose(f);   // Close file if no match found
    return 0;    // No preferred company found
}

//===============================================
// set company, so automatic
//===============================================
int set_preferred_company(const char *username, const char *billtype, const char *company)
{
    FILE *f = safe_fopen(PREF_COMP_FILE, "r");  // Open the preferred companies file in read mode
    char lines[500][MAX_LINE]; // Array to hold all existing lines
    int n = 0; // Count of lines read

    if (f)
    {
        char line[MAX_LINE];               // Buffer for each line
        while (fgets(line, sizeof(line), f)) {
            trimnl(line);                 // Remove newline character
            strcpy(lines[n++], line);// Copy line into array
        }
        fclose(f);// Close the file after reading
    }

    int found = 0;// Flag to track if entry exists

    // Search for existing entry for this user and bill type
    for (int i = 0; i < n; i++)
    {
        char u[64], bt[64], comp[128];     // Buffers for parsing
        if (sscanf(lines[i], "%63[^,],%63[^,],%127[^\n]", u, bt, comp) >= 3)
        {
            if (strcmp(u, username) == 0 && strcmp(bt, billtype) == 0)
            {
                // Update existing entry with new preferred company
                snprintf(lines[i], MAX_LINE, "%s,%s,%s", username, billtype, company);
                found = 1;
                break;// Stop after updating
            }
        }
    }

    // If no existing entry found, append new entry
    if (!found)
    {
        snprintf(lines[n++], MAX_LINE, "%s,%s,%s", username, billtype, company);
    }

    // Write all lines back to the file (overwrite)
    FILE *out = safe_fopen(PREF_COMP_FILE, "w");
    for (int i = 0; i < n; i++)
    {
        fprintf(out, "%s\n", lines[i]);
    }
    fclose(out);                            // Close file
    return 1;// Return success
}

// ----------------------------------------------- Bills functions --------------------------------------------------------------
//===============================================
// STRUCT the elements of Bills for ease
//===============================================
typedef struct
{
    char username[64];
    char billtype[64];
    char company[128];
    double amount;
    char issued[16];
    char due[16];
    char status[16];
    double usage;
} Bill;

//===============================================
//  Load all bills into array
//===============================================
int load_all_bills(Bill arr[], int *count)
{
    *count = 0;  // Initialize the count of loaded bills to 0
    FILE *f = safe_fopen(BILLS_FILE, "r");  // Open the bills file in read mode
    char line[MAX_LINE]; // Buffer to store each line read from the file
    while (fgets(line, sizeof(line), f) && *count < MAX_BILLS)
    {
        trimnl(line); // Remove newline character at the end of the line, if any
        // Temporary buffers to hold data parsed from the line
        char uname[64], bt[64], comp[128], amtstr[64], issued[16], due[16], st[16], usagestr[64];
        int parts = sscanf(line, "%63[^,],%63[^,],%127[^,],%63[^,],%15[^,],%15[^,],%15[^,],%63[^,]", uname, bt, comp, amtstr, issued, due, st, usagestr); // %[^,] reads until a comma or string limit
        if (parts >= 7)
        {
            strcpy(arr[*count].username, uname);    // Copy username
            strcpy(arr[*count].billtype, bt);       // Copy bill type
            strcpy(arr[*count].company, comp);      // Copy company name
            arr[*count].amount = atof(amtstr);      // Convert amount string to float
            strcpy(arr[*count].issued, issued);     // Copy issued date
            strcpy(arr[*count].due, due);           // Copy due date
            strcpy(arr[*count].status, st);         // Copy status
            // If usage field exists and is not empty, convert to float
            if (parts == 8 && strlen(usagestr) > 0) {arr[*count].usage = atof(usagestr);}
            else {arr[*count].usage = -1.0;}
            (*count)++;// Increase the count of loaded bills
        }
    }
    fclose(f); // Close the file
    return 1; // Return success
}

//===============================================
//  Save all bills from array to file
//===============================================
int save_all_bills(Bill arr[], int count)
{
    FILE *f = safe_fopen(BILLS_FILE, "w");  // Open the bills file in write mode (overwrite existing data)
    for (int i = 0; i < count; i++) // Loop through each bill in the array
    {
        if (arr[i].usage >= 0.0)
        {
            // If usage is valid, include it in the file
            fprintf(f, "%s,%s,%s,%.2f,%s,%s,%s,%.2f\n", arr[i].username, arr[i].billtype, arr[i].company, arr[i].amount, arr[i].issued, arr[i].due, arr[i].status, arr[i].usage);
        }
        else
        {
            // If usage is not set (negative), leave the usage field empty
            fprintf(f, "%s,%s,%s,%.2f,%s,%s,%s,\n", arr[i].username, arr[i].billtype, arr[i].company, arr[i].amount, arr[i].issued, arr[i].due, arr[i].status);
        }
    }

    fclose(f);  // Close the file to save changes
    return 1;   // Return success
}

// ----------------------------------------------- Notification helpers --------------------------------------------------------------
//===============================================
// Add Notification
//===============================================
int add_notification(const char *msg)
{
    FILE *f = safe_fopen(NOTIF_FILE, "a");
    fprintf(f, "%s\n", msg);
    fclose(f);
    return 1;
}

//===============================================
// Count NOTIF in User MENU
//===============================================
void compute_user_notifs(const char *username, int *unpaidCount, int *dueSoonCount, int *rateUpdateCount, int *overdueCount)
{
    // Initialize all counts to 0
    *unpaidCount = *dueSoonCount = *rateUpdateCount = *overdueCount = 0;

    Bill arr[MAX_BILLS];    // Array to hold all bills
    int n = 0;              // Number of bills loaded
    load_all_bills(arr, &n); // Load all bills into arr

    // Get today's date and date 7 days ahead as strings
    time_t t = time(NULL);                 // Current time in seconds
    struct tm tm = *localtime(&t);         // Convert to local time structure
    char today[32];
    snprintf(today, sizeof(today), "%04d-%02d-%02d", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday); // Format YYYY-MM-DD

    time_t week = t + 7*24*3600;// Time 7 days from now
    struct tm tm2 = *localtime(&week);     // Convert to local time
    char weekDate[32];
    snprintf(weekDate, sizeof(weekDate), "%04d-%02d-%02d", tm2.tm_year + 1900, tm2.tm_mon + 1, tm2.tm_mday); // Format YYYY-MM-DD

    // Loop through all bills
    for (int i = 0; i < n; i++)
    {
        if (strcmp(arr[i].username, username) == 0)// Only consider bills of this user
        {
            if (strcmp(arr[i].status, "UNPAID") == 0) // Only unpaid bills
            {
                (*unpaidCount)++;// Increment unpaid count

                if (arr[i].due[0] != '\0')// If due date is set
                {
                    if (strcmp(arr[i].due, today) < 0) {
                        (*overdueCount)++;             // Bill is overdue
                    }
                    else if (strcmp(arr[i].due, today) >= 0 && strcmp(arr[i].due, weekDate) <= 0) {
                        (*dueSoonCount)++;            // Bill is due soon (within 7 days)
                    }
                }
            }
        }
    }

    // Count rate update notifications from NOTIF_FILE
    FILE *nf = safe_fopen(NOTIF_FILE, "r");// Open notifications file
    if (nf)
    {
        char l[MAX_LINE];// Buffer for each line
        while (fgets(l, sizeof(l), nf))         // Read each line
        {
            // If line contains any rate update message, increment count
            if (strstr(l, "Rate updated") || strstr(l,"rate update") || strstr(l,"Rate changed")) {
                (*rateUpdateCount)++;
            }
        }
        fclose(nf);// Close notifications file
    }
}

// ----------------------------------------------- Forecast & Trend helpers --------------------------------------------------------------
//===============================================
// WMA , at least 2
//===============================================
double forecast_wma(double vals[], int vcount)
{
    double total = 0.0, wsum = 0.0;  // total = sum of weighted values, wsum = sum of weights
    if (vcount <= 0) {return -1.0;}  // Return -1 if array is empty or invalid count

    for (int i=0;i<vcount;i++)
    {
        double w = (double)(i + 1);         // Assign weight: oldest value = 1, newest value = vcount
        total += vals[i] * w;               // Add weighted value to total
        wsum += w;                          // Add weight to sum of weights
    }
    return (wsum > 0.0) ? total / wsum : -1.0; // Return weighted average if weights exist, else -1
}

//===============================================
// For reading VAT, to ignore case sensitivity
//===============================================
char *strcasestr_local(const char *h, const char *n) //haystack and needle sample kay lisod sabton
{
    size_t len = strlen(n);              // Get the length of the needle string 'n'
    if (!h || !n) {return NULL;}         // Return NULL if either haystack or needle is NULL
    if (len == 0) {return (char*)h;}     // If needle is empty, return the start of haystack

    while (*h)                            // Loop through each character in the haystack
    {
        if (strncasecmp(h, n, len) == 0) {return (char*)h;} // Compare substring ignoring case; if match, return pointer to match
        h++;                              // Move to next character in haystack
    }
    return NULL;                          // No match found; return NULL
}

//===============================================
// Sum rates for a company, exclude VAT
//===============================================
double sum_rate_components(char comps[][128], double vals[], int n, double *outVAT)
{
    double sum = 0.0;         // Initialize sum of non-VAT components
    *outVAT = 0.0;// Initialize VAT to 0 (to exclude from sum)

    for (int i = 0; i < n; i++)
    {
        // Check if the component name contains "VAT" (case-insensitive)
        if (strcasestr_local(comps[i], "VAT") != NULL)
        {
            *outVAT = vals[i];    // Store the VAT value separately
        }
        else { sum += vals[i];}       // Add non-VAT component to total sum
    }

    return sum;// Return sum of components excluding VAT
}

//------------------------------------------------------ Analytics helpers -------------------------------------------------------

//====================================================================
//Count how many bills a company has, and how many are still not paid.
//====================================================================
void compute_company_stats(const char *billtype, const char *company, int *totalCount, int *unpaidCount, double *unpaidAmount)
{
    *totalCount = 0;
    *unpaidCount = 0;
    *unpaidAmount = 0.0;
    //initialize
    Bill arr[MAX_BILLS];
    int n=0;
    load_all_bills(arr, &n);// Put all bills into arr[], and get how many in n
    for (int i=0;i<n;i++)
    {
        if (strcmp(arr[i].billtype, billtype)==0 && strcmp(arr[i].company, company)==0) // Check if the bill belongs to the company and billtype we want.
        {
            (*totalCount)++;
            if (strcmp(arr[i].status, "UNPAID")==0) // Add 1 unpaid bill then add its money
            {
                (*unpaidCount)++;
                *unpaidAmount += arr[i].amount;
            }
        }
    }
}

//-------------------------------------------------MENU---------------------------------------------------------------------------------
//================================================================================================================================
//                                              LOG-IN
//================================================================================================================================

//=====================================
//   Create user account
//=====================================
void create_user_account()
{
    char username[64], password[64];

        printf("\n=============================\n");
        printf("       Create Account\n");
        printf("   (no spaces, 0 to cancel)\n");
        printf("=============================\n");

    while (1)
    {
        printf("Enter username: ");
        read_token(username, sizeof(username));
        if (strcmp(username, "0")==0) return;

        if (has_space(username)) { printf("Enter username: ERROR (username cannot contain spaces)\n"); continue; }
        if (username_exists(username)) { printf("Enter username: ERROR (username already exists)\n"); continue; }
        break;
    }
    while (1)
    {
        printf("Enter password: ");
        read_token(password, sizeof(password));
        if (strcmp(password, "0")==0) return;
        if (has_space(password)) { printf("Enter username: ERROR: password cannot contain spaces.\n"); continue; }
        break;
    }
    printf("----------------------------\n");
    append_account(username, password, "USER", "");
    printf("\n----------------------------\n");
    printf("Account created successfully!\n");
    printf("----------------------------\n");
}

//=========================================================
//Login function returns 1 on success and sets role/username
//=========================================================
int login_prompt(char *outRole, char *outUsername)
{
    char username[64], password[64];
    printf("\n=============================\n");
    printf("          Log In\n");
    printf("=============================\n");
    printf("Username: "); read_token(username, sizeof(username));
    printf("Password: "); read_token(password, sizeof(password));
    printf("-----------------------------\n");
    /* search accounts file */
    FILE *f = safe_fopen(ACCOUNTS_FILE, "r");
    char line[MAX_LINE], u[128], p[128], r[64], c[128];
    while (fgets(line, sizeof(line), f))
    {
        trimnl(line);
        if (sscanf(line, "%127[^,],%127[^,],%63[^,],%127[^\n]", u,p,r,c) >= 3)
        {
            if (strcmp(u, username)==0 && strcmp(p, password)==0)
            {
                strcpy(outRole, r);
                strcpy(outUsername, u);
                fclose(f);
                return 1;
            }
        }
    }
    fclose(f);
    return 0;
}
//================================================================================================================================
//                                              PROGRAMMER MENU
//================================================================================================================================
void manage_billtypes_programmer()
{
    while (1)
    {
        clear_screen();
        printf("\n=============================\n");
        printf("     Manage Bill Types\n");
        printf("=============================\n");
        printf("1) View Bill types\n2) Add GLOBAL type\n3) Remove GLOBAL type\n0) Back\n");
        printf("-----------------------------\nChoice: ");

        int ch;
        if (scanf("%d", &ch)!=1)
        {
            int c;
            while ((c=getchar()) != '\n' && c!=EOF){}
            continue;
        }
        clear_screen();

        int count=0;
        char types[MAX_TYPES][64];
        int needsCompany[MAX_TYPES];

        load_global_billtypes(types, needsCompany, &count);

        if (ch==1)
        {
            clear_screen();
            printf("\n=============================\n");
            printf("        View Bill Types\n");
            printf("=============================\n");
            for (int i=0;i<count;i++) printf("%d) %s\n", i+1, types[i]);
            printf("-----------------------------\n");
            wait_enter_2();
        }
        else if (ch==2)
        {
            char newt[64]; char yn[8];
            printf("\n=============================\n");
            printf("        Add Bill Types\n");
            printf("=============================\n");
            printf("Enter new GLOBAL type name: ");
            while (getchar() != '\n' && !feof(stdin)) {}
            read_line(newt, sizeof(newt));
            if (strlen(newt)==0) {continue;}
            printf("Does this type require a company? (y/n): ");
            read_token(yn, sizeof(yn));
            int needs = (yn[0]=='y' || yn[0]=='Y');
            add_global_billtype(newt, needs);

            clear_screen();
            printf("\n-----------------------------\n");
            printf("       Succesfully Added.\n");
            printf("-----------------------------\n");
            wait_enter();
        }
        else if (ch==3)
        {
            printf("\n=============================\n");
            printf("        Remove Bill Types\n");
            printf("=============================\n");
            printf("\"Select a GLOBAL type to remove by number.\"\n");
            for (int i=0;i<count;i++) printf("%d) %s\n", i+1, types[i]);
            printf("0) Cancel\n");
            printf("-----------------------------\nChoice: ");
            int idx;
            if (scanf("%d", &idx)!=1) { int c; while ((c=getchar())!='\n' && c!=EOF) {} continue; }
            if (idx<=0 || idx>count) { printf("Cancelled.\n"); continue; }
            /* Rewrite billtypes excluding that global */
            FILE *fin = safe_fopen(BILLTYPES_FILE, "r");
            char lines[500][MAX_LINE]; int n=0; char line[MAX_LINE];
            while (fgets(line, sizeof(line), fin))
            {
                trimnl(line);
                if (strncmp(line,"GLOBAL,",7)==0)
                {
                    char tmp[512];
                    strcpy(tmp, line+7); char *p = strtok(tmp, ",");
                    if (p && strcmp(p, types[idx-1])==0) {}
                    else { strcpy(lines[n++], line); }
                }
                else { strcpy(lines[n++], line); }
            }
            fclose(fin);

            FILE *out = safe_fopen(BILLTYPES_FILE, "w");
            for (int i=0;i<n;i++) {fprintf(out, "%s\n", lines[i]);}
            fclose(out);

            clear_screen();
            printf("\n-----------------------------\n");
            printf("       Succesfully Removed.\n");
            printf("-----------------------------\n");
            wait_enter_2();
        }
        else if (ch==0) {break;}
        else {printf("Invalid.\n");}
    }
}

void manage_companies_programmer()
{
    while (1)
    {
        clear_screen();
        printf("\n=============================\n");
        printf("     Manage Companies\n");
        printf("=============================\n");
        printf("1) View companies\n2) Add company\n3) Remove company\n0) Back\n");
        printf("-----------------------------\nChoice: ");

        int ch;
        if (scanf("%d", &ch)!=1) { int c; while ((c=getchar())!='\n' && c!=EOF) {} continue; }
        clear_screen();
        if (ch==1)
        {
            printf("\n=======================================================\n");
            printf("                 Companies\n");
            printf("=======================================================\n");

            FILE *f = safe_fopen(COMPANIES_FILE, "r");
            char line[MAX_LINE];
            int idx=1;
            while (fgets(line, sizeof(line), f)) { trimnl(line); printf("%d) %s\n", idx++, line); }
            fclose(f);
            printf("------------------------------------------------------\n");
            wait_enter_2();
        }
        else if (ch==2)
        {
            /* add: choose billtype from GLOBAL list */
            char types[MAX_TYPES][64]; int needs[MAX_TYPES]; int tcount=0;
            printf("\n====================================\n");
            printf("     Manage Companies\n");
            printf("=====================================\n");
            printf("\"Choose billtype to add company under.\"\n");

            load_global_billtypes(types, needs, &tcount);
            for (int i=0;i<tcount;i++) printf("%d) %s\n", i+1, types[i]);
            printf("0) Cancel\n");
            printf("-------------------------------------\nChoice: ");
            int idx;
            if (scanf("%d", &idx)!=1) { int c; while ((c=getchar())!='\n' && c!=EOF) {} continue; }

            if (idx<=0 || idx>tcount)
            {
                clear_screen();
                printf("\n-----------------------------\n");
                printf("        Cancelled.");
                printf("\n-----------------------------\n");
                wait_enter_2();
                continue;
            }
            char company[128];
            printf("Enter company name: ");
            while (getchar() != '\n' && !feof(stdin)) {}
            read_line(company, sizeof(company));
            add_company(types[idx-1], company, "PUBLIC");

            clear_screen();
            printf("\n-----------------------------\n");
            printf("Company added under %s.\n", types[idx-1]);
            printf("-----------------------------\n");
            wait_enter();

        }
        else if (ch==3)
        {
            /* Show companies with numbers and remove by number */
            printf("\n=======================================================\n");
            printf("                  Remove Companies\n");
            printf("                (Enter 0 to cancel)\n");
            printf("=======================================================\n");

            FILE *f = safe_fopen(COMPANIES_FILE, "r");
            char lines[500][MAX_LINE]; int n=0;
            char line[MAX_LINE];
            while (fgets(line, sizeof(line), f)) { trimnl(line); strcpy(lines[n++], line); }
            fclose(f);
            for (int i=0;i<n;i++) {printf("%d) %s\n", i+1, lines[i]);}
            printf("------------------------------------------------------\n");
            printf("Enter number to remove: ");
            int r;
            if (scanf("%d", &r)!=1) { int c; while ((c=getchar())!='\n' && c!=EOF) {} continue; }
            if (r<=0 || r>n)
            {
                clear_screen();
                printf("\n-----------------------------\n");
                printf("        Cancelled.");
                printf("\n-----------------------------\n");
                wait_enter_2();
                continue;
            }
            /* rewrite excluding r-1 */
            FILE *out = safe_fopen(COMPANIES_FILE, "w");
            for (int i=0;i<n;i++) { if (i==r-1) continue; fprintf(out, "%s\n", lines[i]); }
            fclose(out);

            clear_screen();
            printf("-----------------------------\n");
            printf("     Succesfully Removed.");
            printf("\n-----------------------------\n");
            wait_enter_2();
        }
        else if (ch==0) {break;}
        else {printf("Invalid.\n");}
    }
}

void view_admin_requests_programmer()
{
    char users[MAX_USERS][64], contacts[MAX_USERS][64], notes[MAX_USERS][256], status[MAX_USERS][32];
    int count = load_admin_requests(users, contacts, notes, status);
    if (count == 0)
    {
        printf("\n=============================\n");
        printf("     Admin Requests\n");
        printf("=============================\n");
        printf("        No requests.\n");
        printf("-----------------------------\n");
        wait_enter_2();
        return;
    }

    printf("\n=============================\n");
    printf("     Admin Requests\n");
    printf("    (Enter 0 to back)\n");
    printf("=============================\n");
    printf("\"Choose what to Reject/Approve.\"\n");

    for (int i=0;i<count;i++) {printf("%2d) %s|%s|%s|%s\n", i+1, users[i], contacts[i], notes[i], status[i]);}
    printf("-----------------------------\nChoice: ");
    int choice;
    if (scanf("%d", &choice)!=1) { int c; while ((c=getchar())!='\n' && c!=EOF) {} return; }
    if (choice == 0) {return;}
    if (choice <1 || choice>count) { printf("Invalid.\n"); return; }
    int idx = choice-1;

    clear_screen();
    printf("\n=============================\n");
    printf("     Admin Requests\n");
    printf("=============================\n");
    printf("Selected: %s|%s|%s|%s\n", users[idx], contacts[idx], notes[idx], status[idx]);
    printf("-----------------------------\n");
    printf("1) Approve\n2) Reject\n0) Cancel\n ");
    printf("-----------------------------\nChoice: ");

    int a;
    if (scanf("%d", &a)!=1) { int c; while ((c=getchar())!='\n' && c!=EOF) {} return; }
    if (a==0) {return;}
    if (a==2)
    {
        update_admin_request_status(users[idx], "REJECTED");
        clear_screen();
        printf("-----------------------------\n");
        printf("Request rejected.\n"); return;
        printf("-----------------------------\n");
        wait_enter_2();
    }
    if (a==1)
    {
        /* Approve -> assign billtype first then company */
        char types[MAX_TYPES][64];
        int needs[MAX_TYPES];
        int tcount=0;
        load_global_billtypes(types, needs, &tcount);
        clear_screen();
        printf("\n=============================\n");
        printf("        Assign Admin\n");
        printf("=============================\n");
        printf("\"Select BillType to assign admin to\"\n");
        for (int i=0;i<tcount;i++) printf("%d) %s\n", i+1, types[i]);
        printf("0) Cancel\n");
        printf("-----------------------------\nChoice: ");
        int tchoice;
        if (scanf("%d",&tchoice)!=1) { int c; while ((c=getchar())!='\n' && c!=EOF) {} return; }
        if (tchoice==0) {return;}
        if (tchoice<1||tchoice>tcount) { printf("Invalid.\n"); return; }
        char *chosenType = types[tchoice-1];
        /* show companies for that type */
        char comps[MAX_COMPANIES][128];
        int ccount=0;
        load_companies_for(chosenType, NULL, comps, &ccount); // show all public
        if (ccount==0)
        {
            printf("-----------------------------\n");
            printf("No companies for this billtype.\n");
            printf("-----------------------------\n");
            wait_enter_2();
            return;
        }
        clear_screen();
        printf("\n=============================\n");
        printf("        Assign Admin\n");
        printf("=============================\n");
        printf("\"Select Company to assign admin.\"\n");
        for (int i=0;i<ccount;i++) {printf("%d) %s\n", i+1, comps[i]);}

        printf("%d) Other\n", ccount+1);
        printf("0) Cancel\n");
        printf("-----------------------------\nChoice: ");
        int cchoice;
        if (scanf("%d",&cchoice)!=1) { int c; while ((c=getchar())!='\n' && c!=EOF) {} return; }
        if (cchoice==0) {return;}
        char assignedCompany[128];
        if (cchoice==ccount+1)
        {
            clear_screen();
            printf("\n=============================\n");
            printf("        Assign Admin\n");
            printf("=============================\n");
            printf("Enter custom company name: ");
            while (getchar() != '\n' && !feof(stdin)) {}
            read_line(assignedCompany, sizeof(assignedCompany));
            add_company(chosenType, assignedCompany, "PUBLIC");
            /* delete old data BEFORE upgrading them */
            delete_all_user_data(users[idx]);

            /* update account role/company */
            update_admin_request_status(users[idx], "APPROVED");
            /* update account role/company */
            set_account_role_company(users[idx], "COMPANY_ADMIN", assignedCompany);
            clear_screen();
            printf("=========================================\n");
            printf("Approved and assigned %s as admin of %s.\n", users[idx], assignedCompany);
            printf("=========================================\n");
            wait_enter_2();
        }
        else if (cchoice>=1 && cchoice<=ccount)
        {
            strcpy(assignedCompany, comps[cchoice-1]);
             add_company(chosenType, assignedCompany, "PUBLIC");
            /* delete old data BEFORE upgrading them */
            delete_all_user_data(users[idx]);

            /* update account role/company */
            update_admin_request_status(users[idx], "APPROVED");
            /* update account role/company */
            set_account_role_company(users[idx], "COMPANY_ADMIN", assignedCompany);
            clear_screen();
            printf("=========================================\n");
            printf("Approved and assigned %s as admin of %s.\n", users[idx], assignedCompany);
            printf("=========================================\n");
            wait_enter_2();
        }
        else { printf("Invalid.\n"); return; }
    }
}

void programmer_menu(const char *username)
{
    (void)username;
    while (1)
    {
        clear_screen();
        printf("\n=============================\n");
        printf("     Programmer Menu\n");
        printf("=============================\n");
        printf("1) Manage Bill Types\n2) Manage Companies\n3) View Admin Accounts\n4) View Admin Requests\n0) Logout\n");
        printf("-----------------------------\nChoice: ");

        int ch;
        if (scanf("%d",&ch)!=1) { int c; while ((c=getchar())!='\n' && c!=EOF) {} continue; }
        clear_screen();
        if (ch==1) {manage_billtypes_programmer();}
        else if (ch==2) {manage_companies_programmer();}
        else if (ch==3)
        {
            clear_screen();
            //list admin accounts
            printf("\n=============================\n");
            printf("     List of Admins\n");
            printf("=============================\n");
            printf("List of admins is listed here: \n");
            FILE *f = safe_fopen(ACCOUNTS_FILE,"r");
            char line[MAX_LINE]; int idx=1;
            while (fgets(line, sizeof(line), f))
            {
                trimnl(line); char u[128], p[128], r[64], c[128];
                if (sscanf(line,"%127[^,],%127[^,],%63[^,],%127[^\n]", u,p,r,c)>=3)
                {
                    if (strcmp(r,"COMPANY_ADMIN")==0) printf("%d) %s - %s\n", idx++, u, c);
                }
            }
            fclose(f);
            printf("-----------------------------\n");
            wait_enter_2();
        }
        else if (ch==4) {view_admin_requests_programmer();}
        else if (ch==0) {break;}
        else {printf("Invalid.\n");}
    }
}

//================================================================================================================================
//                                              Company ADMIN Mneu
//================================================================================================================================

void company_rates_menu(const char *company, const char *billtype)
{
    while (1)
    {
        clear_screen();
        printf("\n=============================\n");
        printf("        Rates\n");
        printf("=============================\n");
        char comps[200][128]; double vals[200];
        int cnt=0;
        load_rates_for(billtype, company, comps, vals, &cnt);
        for (int i=0;i<cnt;i++) printf("%d) %s : %.2f\n", i+1, comps[i], vals[i]);

        printf("-----------------------------\n");
        printf("1) Edit rate\n0) Return\n");
        printf("-----------------------------\nChoice: ");
        int ch;
        if (scanf("%d",&ch)!=1) { int c; while ((c=getchar())!='\n'&&c!=EOF) {} continue; }
        if (ch==0) {break;}
        if (ch==1)
        {
            printf("-----------------------------\n");
            printf("Enter the number or exact name of the rate to edit: ");
            while (getchar() != '\n' && !feof(stdin)) {}
            char compname[128];
            read_line(compname, sizeof(compname));

            // Find which rate was chosen (by list number or by name)
            int found = -1;
            int num = atoi(compname);
            if (num >= 1 && num <= cnt) {found = num - 1;}
            else
            {
                for (int i = 0; i < cnt; i++)
                {
                    if (strcasecmp(comps[i], compname) == 0) {found = i; break;}
                }
            }
            if (found < 0)
            {
                printf("-----------------------------\n");
                printf("Rate not found. Nothing was changed.\n");
                wait_enter_2();
                continue;
            }

            printf("Enter new value: ");
            double nv;
            if (scanf("%lf",&nv) != 1 || nv < 0) { int c; while ((c=getchar())!='\n'&&c!=EOF) {} printf("Invalid value. Nothing was changed.\n"); wait_enter_2(); continue; }
            set_rate_component(billtype, company, comps[found], nv);
            char notif[256];
            snprintf(notif, sizeof(notif), "Rate updated: %s - %s changed to %.2f", company, comps[found], nv);
            add_notification(notif);

            clear_screen();
            printf("-----------------------------\n");
            printf("        Updated.\n");
            printf("-----------------------------\n");
            wait_enter_2();
        }
        else {printf("Invalid.\n");}
    }
}

void company_analytics_menu(const char *company, const char *billtype)
{
    while (1)
    {
        clear_screen();
        printf("\n=============================\n");
        printf("        SEE ANALYTICS\n");
        printf("=============================\n");
        printf("1) General Analytics (all companies for this billtype)\n2) Your Analytics\n0) Back\n");
        printf("-----------------------------\nChoice: ");
        int ch; if (scanf("%d",&ch)!=1) { int c; while ((c=getchar())!='\n'&&c!=EOF) {} continue; }
        if (ch==0) {break;}
        if (ch==1) {
            /* Show counts per company under this billtype */
            FILE *f = safe_fopen(COMPANIES_FILE, "r");
            char line[MAX_LINE], bt[128], cname[128], vis[128];
            clear_screen();
            printf("\n=============================\n");
            printf("        SEE ANALYTICS\n");
            printf("General analytics for %s:\n", billtype);
            printf("=============================\n");

            while (fgets(line, sizeof(line), f))
            {
                trimnl(line);
                if (sscanf(line, "%127[^,],%127[^,],%127[^\n]", bt, cname, vis) >= 2)
                {
                    if (strcmp(bt, billtype)==0)
                    {
                        int total, unpaid;
                        double unpaidAmt;
                        compute_company_stats(bt, cname, &total, &unpaid, &unpaidAmt);
                        printf("%s - Bill: %d , Unpaid: %d (PHP%.2f)\n", cname, total, unpaid, unpaidAmt);
                    }
                }
            }
            fclose(f);
            printf("-----------------------------\n");
            wait_enter_2();
        }
        else if (ch==2)
        {
            int total, unpaid; double unpaidAmt;
            compute_company_stats(billtype, company, &total, &unpaid, &unpaidAmt);
            clear_screen();
            printf("\n=============================\n");
            printf("        SEE ANALYTICS\n");
            printf("Your Company analytics for %s:\n", billtype);
            printf("=============================\n");

            printf("Your company %s stats: \nTotal Bills: %d \nUnpaid: %d (PHP%.2f)\n", company, total, unpaid, unpaidAmt);
            printf("-----------------------------\n");
            wait_enter_2();
        }
        else {printf("Invalid.\n");}
    }
}

void company_manage_account(const char *username)
{
    while (1)
    {
        clear_screen();
        printf("\n=============================\n");
        printf("        Manage Account\n");
        printf("=============================\n");
        printf("1)Change password\n0) Back\n");
        printf("-----------------------------\nChoice: ");
        int ch;
        if (scanf("%d",&ch)!=1) { int c; while ((c=getchar())!='\n'&&c!=EOF) {} continue; }
        if (ch==0) {break;}
        if (ch==1)
        {
            char cur[64], neu[64];
            printf("Enter current password: "); read_token(cur, sizeof(cur));
            printf("Enter new password: "); read_token(neu, sizeof(neu));
            FILE *f = safe_fopen(ACCOUNTS_FILE, "r");
            char lines[MAX_USERS][MAX_LINE]; int n=0;
            char line[MAX_LINE], u[128], p[128], r[64], c[128];
            while (fgets(line, sizeof(line), f)) { trimnl(line); strcpy(lines[n++], line); }
            fclose(f);
            int updated=0;
            for (int i=0;i<n;i++)
            {
                if (sscanf(lines[i], "%127[^,],%127[^,],%63[^,],%127[^\n]", u,p,r,c) >=3)
                {
                    if (strcmp(u, username)==0 && strcmp(p, cur)==0)
                    {
                        snprintf(lines[i], MAX_LINE, "%s,%s,%s,%s", u, neu, r, c);
                        updated=1; break;
                    }
                }
            }
            if (updated)
            {
                FILE *out=safe_fopen(ACCOUNTS_FILE,"w");
                for (int i=0;i<n;i++) {fprintf(out, "%s\n", lines[i]);}
                fclose(out);
                clear_screen();
                printf("-----------------------------\n");
                printf("Password updated.\n");
                printf("-----------------------------\n");
                wait_enter();
            }
            else
            {
                clear_screen();
                printf("-----------------------------\n");
                printf("Current password incorrect.\n");
                printf("-----------------------------\n");
                wait_enter();
            }
        }
        else{printf("Invalid Input!!");}
    }
}

void company_admin_menu(const char *username, const char *company)
{
    /* Determine billtype of the company (lookup companies.txt) */
    char line[MAX_LINE], bt[128], cname[128], vis[128]; char billtype[128]="";
    FILE *f = safe_fopen(COMPANIES_FILE, "r");
    if (f)
    {
        while (fgets(line, sizeof(line), f))
        {
            trimnl(line);
            if (sscanf(line, "%127[^,],%127[^,],%127[^\n]", bt, cname, vis) >= 2)
            {
                if (strcmp(cname, company)==0) { strcpy(billtype, bt); break; }
            }
        }
        fclose(f);
    }
    while (1)
    {
        clear_screen();
        printf("\n=============================\n");
        printf("     COMPANY ADMIN (%s)\n", company);
        printf("=============================\n");
        printf("1) Company Rates\n2) See Analytics\n3) Manage Account\n0) Logout\n");
        printf("-----------------------------\nChoice: ");
        int ch;
        if (scanf("%d",&ch)!=1) { int c; while ((c=getchar())!='\n'&&c!=EOF) {} continue; }
        clear_screen();
        if (ch==0) {break;}
        if (ch==1) {company_rates_menu(company, billtype);}
        else if (ch==2) {company_analytics_menu(company, billtype);}
        else if (ch==3) {company_manage_account(username);}
        else {printf("Invalid.\n");}
    }
}

//================================================================================================================================
//                                              USER MENU
//================================================================================================================================
void add_bill_user(const char *username)
{
    char types[MAX_TYPES][64];   // list of bill types available for this user
    int needs[MAX_TYPES];        // whether each billtype needs a company (1=yes, 0=no)
    int tcount = 0;              // number of billtypes

    // Load bill types that the user can choose
    show_billtypes_for_user(username, types, needs, &tcount);

    while (1)
    {
        clear_screen();
        printf("\n=============================\n");
        printf("        Add Bill\n");
        printf("=============================\n");

        // Show billtype list
        for (int i = 0; i < tcount; i++)
        {
            printf("%2d) %s\n", i + 1, types[i]);
        }

        printf(" 0) Cancel\n");
        printf("-----------------------------\nEnter choice: ");

        int ch;
        // Input validation for billtype number
        if (scanf("%d", &ch) != 1)
        {
            int c;
            while ((c = getchar()) != '\n' && c != EOF) {} // clear buffer
            continue;
        }

        if (ch == 0) {return;}         // user canceled
        if (ch < 1 || ch > tcount)
        {  // out of range
            printf("Invalid.\n");
            continue;
        }

        char *chosenType = types[ch - 1];    // selected billtype
        int needsComp = needs[ch - 1];       // does it need a company?
        char company[128] = "";

        // -------------------------------------------
        // IF BILLTYPE REQUIRES COMPANY (ex: Electric, Water)
        // -------------------------------------------
        if (needsComp)
        {
            // First check if user has a preferred company for this billtype
            if (get_preferred_company(username, chosenType, company))
            {
                clear_screen();
                printf("\n=============================\n");
                printf("        Add Bill\n");
                printf("=============================\n");
            }

            // No preferred company → must choose one
            if (strlen(company) == 0)
            {
                char comps[MAX_COMPANIES][128];
                int ccount = 0;

                // Load list of companies allowed for this billtype
                load_companies_for(chosenType, username, comps, &ccount);

                if (ccount == 0)
                {
                    // No company found → user must manually type one
                    printf("No companies available!\n");
                    char cname[128];
                    while (getchar() != '\n' && !feof(stdin)) {}
                    read_line(cname, sizeof(cname));
                    strcpy(company, cname);

                    // Save custom company for this billtype
                    char vis[64];
                    snprintf(vis, sizeof(vis), "USER,%s", username);
                    add_company(chosenType, company, vis);
                }
                else
                {
                    // Show company list for the billtype
                    clear_screen();
                    printf("\n=============================\n");
                    printf("        Add Bill\n");
                    printf("=============================\n");

                    for (int i = 0; i < ccount; i++)
                    {
                        printf("%2d) %s\n", i + 1, comps[i]);
                    }

                    printf("%2d) Enter custom company\n 0) Cancel\n-----------------------------\nChoice: ", ccount + 1);

                    int c;
                    if (scanf("%d", &c) != 1)
                    {
                        int cc;
                        while ((cc = getchar()) != '\n' && cc != EOF) {}
                        continue;
                    }

                    if (c == 0) return;
                    if (c == ccount + 1)
                    {
                        // Custom company input
                        char cname[128];
                        while (getchar() != '\n' && !feof(stdin)) {}
                        printf("-----------------------------\n");
                        printf("Enter company name: ");
                        read_line(cname, sizeof(cname));
                        strcpy(company, cname);
                        char vis[160];
                        snprintf(vis, sizeof(vis), "USER,%s", username);
                        add_company(chosenType, company, vis);
                    }
                    else if (c >= 1 && c <= ccount)
                    {
                        strcpy(company, comps[c - 1]); // use selected company
                    }
                    else
                    {
                        printf("Invalid.\n");
                        continue;
                    }
                }
            }
        }
        else
        {
            // -------------------------------------------
            // BILLTYPE DOES NOT REQUIRE COMPANY
            // Also handles custom "Others"
            // -------------------------------------------

            if (strcmp(chosenType, "Others") == 0)
            {
                char customType[64];
                printf("-----------------------------\n");
                printf("Enter custom bill type name: ");

                while (getchar() != '\n');   // clear buffer
                read_line(customType, sizeof(customType));

                if (strlen(customType) == 0) {return;}

                // Save this user’s custom billtype
                add_billtype_user(username, customType, "NO");

                // Replace chosen type with custom one
                strcpy(chosenType, customType);
                printf("-----------------------------\n");
                printf("Custom billtype added: %s\n", customType);
            }
            else
            {
                printf("This billtype does not require a company.\n");
            }

            wait_enter();
        }

        // -------------------------------------------
        // INPUT AMOUNT AND DUE DATE
        // -------------------------------------------
        double amount;
        char issued[16], due[16];

        clear_screen();
        printf("\n=============================\n");
        printf("        Add Bill\n");
        printf("=============================\n");

        printf("Amount (PHP): ");
        if (scanf("%lf", &amount) != 1)
        {
            int c;
            while ((c = getchar()) != '\n' && c != EOF) {}
            printf("Invalid.\n");
            continue;
        }

        {int c; while ((c = getchar()) != '\n' && c != EOF) {}} // throw away anything typed after the amount
        printf("Enter due date (YYYY-MM-DD): ");
        read_token(due, sizeof(due));
        if (!valid_date(due))
        {
            printf("Invalid date. Use the format YYYY-MM-DD (example: 2026-12-31).\n");
            continue;
        }

        double usage = -1.0;

        // Ask for usage ONLY for Electric or Water
        if (strcasecmp(chosenType, "Electric") == 0 || strcasecmp(chosenType, "Water") == 0)
        {
            printf("Enter usage (kWh or cu.m): ");
            if (scanf("%lf", &usage) != 1)
            {
                int c;
                while ((c = getchar()) != '\n' && c != EOF) {}
                printf("Invalid usage.\n");
                continue;
            }

            // Save to the usage file
            FILE *fu = safe_fopen(USAGE_FILE, "a");
            if (fu)
            {
                fprintf(fu, "%s,%s,%s,%.2f\n", username, chosenType, company, usage);
                fclose(fu);
            }
        }

        printf("\n-----------------------------\n");

        if (strcmp(due, "0") == 0) {strcpy(due, "");}

        // auto-fill issued date = today
        current_date(issued, sizeof(issued));




        // ----------------------------------------------------
        // CONFIRMATION SCREEN
        // ----------------------------------------------------
        int cf = -1;
        while (cf != 1)
        {
            clear_screen();
            printf("\n=============================\n");
            printf("        Add Bill\n");
            printf("=============================\n");

            printf("Type: %s\nCompany: %s\nAmount: %.2f\nIssued: %s\nDue: %s\n",
                   chosenType,
                   needsComp ? company : "(none)",
                   amount, issued, due[0] ? due : "(none)");

            printf("-----------------------------\n");

            if (!needsComp)      // <==== DOES NOT NEED COMPANY → Hide Edit Company
            {
                printf("1) Confirm\n");
                printf("0) Cancel\n");
            }
            else                 // <===== NEEDS COMPANY → show Edit Company
            {
                printf("1) Confirm\n");
                printf("2) Edit company\n");
                printf("0) Cancel\n");
            }

            printf("-----------------------------\nChoice: ");

            if (scanf("%d", &cf) != 1)
            {
                int c;
                while ((c = getchar()) != '\n' && c != EOF) {}
                continue;
            }

            if (cf == 0) return;

            // Allow user to change company ONLY if needsComp is true
            if (cf == 2 && needsComp)
            {
                choose_company_for_type(username, chosenType, company);
                set_preferred_company(username, chosenType, company);
                continue;
            }
        }
        // -------------------------------
        // FINALLY SAVE BILL
        // -------------------------------
        Bill arr[MAX_BILLS];
        int n = 0;
        load_all_bills(arr, &n);

        Bill b;
        strcpy(b.username, username);
        strcpy(b.billtype, chosenType);
        strcpy(b.company, needsComp ? company : "(N/A)");
        b.amount = amount;
        strcpy(b.issued, issued);
        strcpy(b.due, due[0] ? due : "");
        strcpy(b.status, "UNPAID");
        b.usage = usage;

        arr[n++] = b;      // append new bill
        save_all_bills(arr, n);

        // store preferred company for next time
        if (needsComp && strlen(company) > 0) {set_preferred_company(username, chosenType, company);}

        clear_screen();
        printf("-----------------------------\n");
        printf("        Bill saved.\n");
        printf("-----------------------------\n");

        wait_enter_2();
        return;
    }
}

void user_view_bills(const char *username)
{
    Bill arr[MAX_BILLS];     // Array to store ALL bills from file
    int n = 0;               // Number of bills loaded
    load_all_bills(arr, &n); // Load all bills into arr[], update 'n'

    int user_idx[MAX_BILLS]; // Stores INDEXES of bills that belong to this user
    int ucount = 0;          // How many bills this user has

    // FOR FILTER BILLS OF THIS USER
    for (int i=0;i<n;i++)
    {
        if (strcmp(arr[i].username, username)==0) //If bill belongs to this username, remember its index
        {
            user_idx[ucount++]=i; //If bill belongs to this username, remember its index
        }
    }

    while (1)
    {
        clear_screen();
        printf("\n=============================\n");
        printf("        Your Bills\n");
        printf("=============================\n");
        if (ucount==0)// If user has no bills
        {
            printf("       No bills.\n");
            wait_enter_2();
            printf("-----------------------------\n");
            return;
        }


        for (int i=0;i<ucount;i++) // DISPLAY USER'S BILLS
        {
            Bill *b = &arr[user_idx[i]];// Pointer to the bill
            printf("%d) %s | %s | %.2f | Issued: %s | Due: %s | %s\n", i+1, b->billtype, b->company, b->amount, b->issued, b->due[0]?b->due:"(none)", b->status);
        }

        printf("-----------------------------\n");
        printf("1) Mark as Paid\n2) Delete bill\n3) Edit bill\n0) Back\n");
        printf("-----------------------------\nChoice: ");
        int ch;
        if (scanf("%d", &ch) != 1)
        {
            // Invalid input → clear buffer
            int c; while ((c=getchar()) != '\n' && c != EOF) {}
            continue;
        }

        if (ch==0) {break;}
        if (ch==1)
        {
            printf("Enter number to mark paid: ");
            int idx;

            if (scanf("%d", &idx) != 1)
            {
                int c; while ((c=getchar())!='\n'&&c!=EOF) {}
                continue;
            }

            if (idx < 1 || idx > ucount)
            {
                printf("Invalid.\n");
                continue;
            }

            // Update status to PAID
            strcpy(arr[user_idx[idx-1]].status, "PAID");
            save_all_bills(arr, n);
            printf("Marked as PAID.\n");
        }
        else if (ch==2)
        {
            printf("Enter number to delete: ");

            int idx;
            if (scanf("%d", &idx) != 1)
            {
                int c; while ((c=getchar())!='\n'&&c!=EOF) {}
                continue;
            }

            if (idx < 1 || idx > ucount)
            {
                printf("Invalid.\n");
                continue;
            }

            int rem = user_idx[idx-1];  // The real index of bill inside arr[]

            for (int k = rem; k < n-1; k++)
            {
                arr[k] = arr[k+1];// Shift everything after removed bill to fill the gap
            }

            save_all_bills(arr, --n);
            printf("Deleted.\n");

            ucount=0;
            for (int i=0;i<n;i++)// REBUILD the list of user-owned bills
            {
                if (strcmp(arr[i].username, username)==0)
                {
                    user_idx[ucount++]=i;
                }
            }
        }
        else if (ch==3)
        {
            printf("-----------------------------\n");
            printf("Enter number to edit: ");
            int idx;

            if (scanf("%d",&idx) != 1)
            {
                int c; while ((c=getchar())!='\n'&&c!=EOF) {}
                continue;
            }

            if (idx < 1 || idx > ucount)
            {
                printf("Invalid.\n");
                continue;
            }

            Bill *b = &arr[user_idx[idx-1]];

            printf("-----------------------------\n");
            printf("Which to edit:\n1) Amount \n2) Issued \n3) Due \n0) Cancel\n");
            printf("-----------------------------\nChoice: ");

            int e;
            if (scanf("%d", &e) != 1)
            {
                int c; while ((c=getchar())!='\n'&&c!=EOF) {}
                continue;
            }

            if (e == 0)
                continue;

            else if (e == 1)
            {
                double a;
                printf("Enter new amount: ");
                if (scanf("%lf", &a) == 1)
                    b->amount = a;
            }

            else if (e == 2)
            {
                while (getchar() != '\n' && !feof(stdin)) {};
                char d[16];
                printf("Enter issued date YYYY-MM-DD: ");
                read_line(d, sizeof(d));
                strcpy(b->issued, d);
            }

            else if (e == 3)
            {
                while (getchar() != '\n' && !feof(stdin)) {};
                char d[16];
                printf("Enter due date YYYY-MM-DD: ");
                read_line(d, sizeof(d));
                if (valid_date(d)) {strcpy(b->due, d);}
                else {printf("Invalid date. Nothing was changed.\n");}
            }

            else {printf("Invalid.\n");}

            save_all_bills(arr, n);
            printf("Saved.\n");
        }
        else {printf("Invalid.\n");}
        wait_enter_2();
    }
}

void user_notifications(const char *username)
{
    int unpaid, dueSoon, rateUpd, overdue; // These variables will store notification counts
    compute_user_notifs(username, &unpaid, &dueSoon, &rateUpd, &overdue); // (&variable means we pass the address so the function can CHANGE its value)

    printf("\n=============================\n");
    printf("\n  Notifications for %s    \n", username);
    printf("=============================\n");

    printf("Unpaid bills: %d\nDue within this week 7 : %d\nRate updates: %d \nOverdue: %d\n", unpaid, dueSoon, rateUpd, overdue); // Show summary counts
    printf("-----------------------------\n");
    printf("Due this week:\n");

    Bill arr[MAX_BILLS];
    int n=0; // 'n' will store how many bills were loaded
    load_all_bills(arr, &n);   // Filling arr[] and updating n

    // Get today's date and the date 7 days from now
    time_t t = time(NULL); // current time
    time_t week = t + 7*24*3600;   // add 7 days worth of seconds

    // Convert timestamps to struct tm (readable date parts)
    struct tm tm = *localtime(&t);
    struct tm tm2 = *localtime(&week);

    // Convert date to YYYY-MM-DD string format
    char today[32], weekDate[32];
    snprintf(today, sizeof(today), "%04d-%02d-%02d", tm.tm_year+1900, tm.tm_mon+1, tm.tm_mday);
    snprintf(weekDate, sizeof(weekDate), "%04d-%02d-%02d", tm2.tm_year+1900, tm2.tm_mon+1, tm2.tm_mday);

    for (int i=0;i<n;i++) // Loop through all bills
    {
        if (strcmp(arr[i].username, username)==0 && strcmp(arr[i].status,"UNPAID")==0 && arr[i].due[0] && strcmp(arr[i].due, today) >=0 && strcmp(arr[i].due, weekDate) <=0) //see if billis for USER, UNPAID, DUE DATE EXIST, greater thatn today, and less than 7 days
        {
            printf("%s | %s | %.2f | Issued: %s | Due: %s\n", arr[i].billtype, arr[i].company, arr[i].amount, arr[i].issued, arr[i].due); // Print bills if conditions fulfilled
        }
    }
    printf("-----------------------------\n");

    // Display overdue bills
    printf("Overdue bills:\n");
    for (int i = 0; i < n; i++)
    {
        if (strcmp(arr[i].username, username) == 0 && strcmp(arr[i].status, "UNPAID") == 0 && arr[i].due[0] && strcmp(arr[i].due, today) < 0) // due date before today
        {
            printf("%s | %s | %.2f | Issued: %s | Due: %s\n", arr[i].billtype, arr[i].company, arr[i].amount, arr[i].issued, arr[i].due);
        }
    }
    printf("-----------------------------\n");
    printf("Rate updates (recent):\n");

    FILE *nf = safe_fopen(NOTIF_FILE, "r");  // open rate update file
    if (nf)
    {
        char l[MAX_LINE];
        // Read each line
        while (fgets(l, sizeof(l), nf))
        {
            // If the line contains the phrase "Rate updated"
            // strstr() checks if a substring exists inside a string
            if (strstr(l, "Rate updated") || strstr(l, "rate update")) {printf("- %s", l);}
        }
        fclose(nf);
    }
    printf("-----------------------------\n");
    wait_enter_2();
}

void user_forecast(const char *username)
{
    // Show header/menu for forecasting
    printf("\n=============================\n");
    printf("      FORECAST NEXT BILL\n");
    printf("=============================\n");
    printf("1) Specific Bill Type\n2) All Bills\n0) Back\n");
    printf("-----------------------------\nEnter choice: ");

    int ch;
    // Read user choice; handle invalid input
    if (scanf("%d",&ch)!=1)
    {
        int c; while ((c=getchar())!='\n'&&c!=EOF) {}
        return;
    }
    if (ch==0) {return;} // Back option

    char types[MAX_TYPES][64];
    int needs[MAX_TYPES];
    clear_screen();

    printf("\n=============================\n");
    printf("   Choose A Type of Bill\n");
    printf("=============================\n");

    int tcount=0;

    // Load available bill types for this user
    show_billtypes_for_user(username, types, needs, &tcount);

    //===========================================================
     // OPTION 1: FORECAST ONLY ONE SPECIFIC BILL TYPE
    //============================================================
    if (ch==1)
    {
        // Show available bill types
        for (int i=0;i<tcount;i++) printf("%d) %s\n", i+1, types[i]);
        printf("0) Back\n");
        printf("-----------------------------\nEnter choice: ");

        int sel;
        // Read selected bill type
        if (scanf("%d",&sel)!=1)
        {
            int c; while ((c=getchar())!='\n'&&c!=EOF) {}
            return;
        }

        clear_screen();
        if (sel==0) {return;}
        if (sel<1||sel>tcount) { printf("Invalid.\n"); return; }

        char *type = types[sel-1];

        //-----------------------------------------------------------
        //  If bill type is ELECTRIC or WATER → use RATE-BASED forecast
        // Otherwise → use Weighted Moving Average (WMA)
        //-----------------------------------------------------------
        if (strcasecmp(type,"Electric")==0 || strcasecmp(type,"Water")==0)
        {

            // Load companies available for this bill type
            char comps[MAX_COMPANIES][128];
            int ccount=0;

            printf("\n=============================\n");
            printf("      Choose A company\n");
            printf("=============================\n");

            load_companies_for(type, username, comps, &ccount);

            if (ccount==0)
            {
                printf("No companies available for this type.\n");
                return;
            }

            // Display companies
            for (int i=0;i<ccount;i++) {printf("%d) %s\n", i+1, comps[i]);}
            printf("0) Back\n");
            printf("-----------------------------\nEnter choice: ");

            int csel;
            if (scanf("%d",&csel)!=1)
            {
                int cc; while ((cc=getchar())!='\n'&&cc!=EOF) {}
                return;
            }
            clear_screen();

            if (csel==0) return;
            if (csel<1||csel>ccount) { printf("Invalid.\n"); return; }

            char *company = comps[csel-1];

            // Ask for usage input (kWh for electric, cu.m for water)
            printf("\n=============================\n");
            printf("      FORECAST NEXT BILL\n");
            printf("=============================\n");

            // Load average usage from the usage file
            double usage = 0;
            int count = 0;
            FILE *fu = safe_fopen(USAGE_FILE, "r");
            if (fu)
            {
                char line[256], uuser[64], utype[64], ucomp[128];
                double uval;

                while (fgets(line, sizeof(line), fu))
                {
                    if (sscanf(line, "%[^,],%[^,],%[^,],%lf", uuser, utype, ucomp, &uval) == 4)
                    {
                        if (strcmp(uuser, username) == 0 && strcasecmp(utype, type) == 0)
                        {
                            usage += uval;
                            count++;
                        }
                    }
                }
                fclose(fu);
            }

            if (count == 0)
            {
                printf("No usage history found. Add bills first.\n");
                wait_enter_2();
                return;
            }

            usage /= count; // Average usage
            printf("Average usage detected: %.2f (kWp/cu.m)\n", usage);

            // Load rate components and VAT for this company
            char comps2[200][128];
            double vals[200];
            int rc=0;

            load_rates_for(type, company, comps2, vals, &rc);
            if (rc==0)
            {
                printf("No rates for this company.\n");
                printf("-----------------------------\n");
                wait_enter_2();
                return;
            }

            // Compute per-unit cost + VAT
            double VAT=0.0;
            double sumComp = sum_rate_components(comps2, vals, rc, &VAT);
            double subtotal = usage * sumComp;
            double total = subtotal + subtotal * (VAT/100.0);

            // Output forecast result
            printf("-----------------------------\n");
            printf("Components total per unit: %.2f ; VAT: %.2f%%\n", sumComp, VAT);
            printf("Forecasted next bill using rates: PHP%.2f\n", total);
            printf("-----------------------------\n");
            wait_enter_2();
        }
        else
        {
            //-----------------------------------------------------
             // FORECAST NON-RATE BASED BILL USING WMA (Weighted MA)
           // ------------------------------------------------------
            Bill arr[MAX_BILLS]; int n=0;
            load_all_bills(arr, &n);

            double vals[100];
            int v=0;

            // Collect up to 5 past bills (most recent first)
            for (int i=n-1;i>=0 && v<5;i--)
            {
                if (strcmp(arr[i].username, username)==0 && strcmp(arr[i].billtype, type)==0)
                {
                    vals[v++] = arr[i].amount;
                }
            }

            // Need at least 2 bills to forecast
            if (v < 2)
            {
                printf("Data isn't enough: need at least 2 bills of this type to forecast.\n");
                printf("-----------------------------\n");
                wait_enter_2();
                return;
            }
            // Convert values oldest -> newest for WMA
            double ordered[100];
            for (int i=0;i<v;i++) ordered[i]=vals[v-1-i];

            // Perform Weighted Moving Average forecast
            double est = forecast_wma(ordered, v);

            printf("-----------------------------\n");
            printf("Forecasted next bill via WMA: PHP%.2f (based on %d past bills)\n", est, v);
            printf("-----------------------------\n");
        }
    }

    //===========================================================
     /// OPTION 2: FORECAST ALL BILLS (Monthly total)
    //============================================================
    else if (ch==2)
    {
        clear_screen();

        printf("\n=============================\n");
        printf("  FORECAST for all bill types\n");
        printf("=============================\n");

        Bill arr[MAX_BILLS]; int n=0;
        load_all_bills(arr, &n);

        // Structure for storing monthly totals
        typedef struct
        {
            char month[8];     // YYYY-MM
            double total;      // sum of bills for that month
        } Month;

        Month months[200];
        int mcount=0;

        // Build monthly totals for the user
        for (int i=0;i<n;i++)
        {
            if (strcmp(arr[i].username, username)!=0) {continue;}

            char mon[8];
            strncpy(mon, arr[i].issued, 7);
            mon[7]=0;

            int found=-1;
            for (int j=0;j<mcount;j++)
            {
                if (strcmp(months[j].month, mon)==0)
                {
                    found=j;
                }
            }

            if (found==-1)
            {
                strcpy(months[mcount].month, mon);
                months[mcount].total = arr[i].amount;
                mcount++;
            }
            else {
                months[found].total += arr[i].amount;
            }
        }

        if (mcount < 2)
        {
            printf("Not enough data.\n");
            printf("-----------------------------\n");
            wait_enter_2();
            return;
        }

        // Sort by month (ascending)
        for (int i=0;i<mcount;i++)
        {
            for (int j=i+1;j<mcount;j++)
            {
                if (strcmp(months[i].month, months[j].month) > 0)
                {
                    Month t = months[i];
                    months[i]=months[j];
                    months[j]=t;
                }
            }
        }

        // Convert totals into array
        double vals[100];
        int v=0;
        for (int i=0;i<mcount;i++) { vals[v++] = months[i].total;}

        // Use last up to 6 months for forecast
        int use = v<6? v : 6;

        double arrvals[100];
        for (int i=0;i<use;i++)
            arrvals[i] = vals[v-use+i];

        // Forecast next month's total
        double est = forecast_wma(arrvals, use);

        printf("Forecast total next month: PHP%.2f (based on last %d months)\n", est, use);
        printf("-----------------------------\n");
        wait_enter_2();
    }
}

void user_trend_analysis(const char *username)
{
    // Print header
    printf("\n=============================\n");
    printf("      Trend & Analysis\n");
    printf("=============================\n");
    printf("1) Specific Bill Type\n2) All Bills\n0) Back\n");
    printf("-----------------------------\nEnter choice: ");

    int ch; // User choice
    if (scanf("%d",&ch)!=1) // Read choice
    {
        int c; while ((c=getchar())!='\n' && c!=EOF) {} // Clear invalid input
        return;
    }

    char types[MAX_TYPES][64]; // Bill types array
    int needs[MAX_TYPES];      // Flags if type needs company
    int tcount=0;              // Count of bill types

    show_billtypes_for_user(username, types, needs, &tcount); // Get bill types for user

    if (ch==0) { return; } // Exit if 0
    clear_screen();          // Clear screen
    char chosenType[64] = ""; // Selected type

    if (ch==1) // Specific bill type
    {
        // Print header again
        printf("\n=============================\n");
        printf("      Trend & Analysis\n");
        printf("=============================\n");

        // Show all bill types
        for (int i=0;i<tcount;i++)
        {
            printf("%d) %s\n", i+1, types[i]);
        }

        printf("0) Back\n");
        printf("-----------------------------\nEnter choice: ");
        int sel;
        if (scanf("%d",&sel)!=1) { int c; while ((c=getchar())!='\n' && c!=EOF) {} return; }
        if (sel==0) { return; } // Back option
        if (sel<1 || sel>tcount) { printf("Invalid.\n"); return; } // Check valid input

        strcpy(chosenType, types[sel-1]); // Save selected type
    }

    // Load all bills
    Bill arr[MAX_BILLS];
    int n=0;
    load_all_bills(arr, &n);

    // Struct for monthly totals
    typedef struct
    {
        char month[8];
        double total;
    } M;

    M months[200]; // Array for monthly totals
    int mcount=0;  // Count of months

    // Build monthly totals
    for (int i=0;i<n;i++)
    {
        if (strcmp(arr[i].username, username)!=0){continue;} // Skip other users
        if (ch==1 && strcmp(arr[i].billtype, chosenType)!=0) {continue;} // Skip other types

        char mon[8];
        strncpy(mon, arr[i].issued, 7); // Get YYYY-MM
        mon[7] = 0;

        int found = -1; // Check if month already exists
        for (int j=0;j<mcount;j++)
        {
            if (strcmp(mon, months[j].month)==0)
            {
                found = j;
                break;
            }
        }

        if (found == -1) // New month
        {
            strcpy(months[mcount].month, mon);
            months[mcount].total = arr[i].amount;
            mcount++;
        }
        else // Existing month, add amount
        {
            months[found].total += arr[i].amount;
        }
    }

    if (mcount == 0) // No data
    {
        clear_screen();
        printf("-----------------------------\n");
        printf("        No data.\n");
        printf("-----------------------------\n");
        wait_enter_2();
        return;
    }

    // Sort months by date
    for (int i=0;i<mcount;i++)
    {
        for (int j=i+1;j<mcount;j++)
        {
            if (strcmp(months[i].month, months[j].month) > 0)
            {
                M t = months[i];
                months[i] = months[j];
                months[j] = t;
            }
        }
    }

    // Only use last 12 months
    int start = (mcount>12) ? mcount-12 : 0;

    double maxv = 0.0, sum = 0.0;
    int idxMax = start, idxMin = start;

    // Calculate max, min, and sum
    for (int i=start;i<mcount;i++)
    {
        if (months[i].total > maxv) { maxv = months[i].total; idxMax = i; }
        if (months[i].total < months[idxMin].total) { idxMin = i; }
        sum += months[i].total;
    }

    double avg = sum / (mcount - start); // Average
    clear_screen();          // Clear screen
    // Draw visual chart
    printf("\n------------------------------ VISUAL CHART ------------------------------\n");
    for (int i=start; i<mcount; i++)  // Loop through the months we want to display (last 12 or fewer)
    {
        printf("%s | ", months[i].month); // Print month label (e.g., "2025-01") followed by a separator

        // Calculate the length of the chart bar
        // Scale the bar proportionally to the maximum value (maxv)
        // Multiply by 30 so the largest bar is 30 characters long
        // Add 0.5 to round to nearest integer
        int len = (maxv>0) ? (int)((months[i].total / maxv) * 30 + 0.5) : 0;

        // If the amount is small but greater than 0, make sure at least one '#' is printed
        if (len < 1 && months[i].total > 0) { len = 1; }

        // Print the '#' characters for the bar
        for (int k=0; k<len; k++)
        {
            putchar('#'); // Print one '#' per iteration
        }

        // Print the numeric total after the bar (formatted as currency)
        printf(" (PHP%.2f)\n", months[i].total);
    }
    printf("-----------------------------------------------------------------------\n");

    // Print stats
    printf("Average Monthly Amount: PHP%.2f\nHighest: PHP%.2f (%s)\nLowest: PHP%.2f (%s)\n", avg, months[idxMax].total, months[idxMax].month, months[idxMin].total, months[idxMin].month);
    printf("-----------------------------\n");

    // Compute trend (last 3 months vs previous 3)
    int N = 3;
    double lastSum = 0, prevSum = 0;
    int lc = 0, pc = 0;

    for (int i=mcount-1;i>=0 && lc<N;i--) { lastSum += months[i].total; lc++; } // Last N months
    for (int i=mcount-1-lc;i>=0 && pc<N;i--) { prevSum += months[i].total; pc++; } // Previous N months

    if (lc>0 && pc>0 && prevSum>0)
    {
        double lastAvg = lastSum/lc;
        double prevAvg = prevSum/pc;
        double pct = (lastAvg - prevAvg) / prevAvg * 100.0; // Percent change
        printf("Usage Trend: %s (%.2f%%)\n", pct>0 ? "Increasing" : (pct<0 ? "Decreasing" : "Stable"), pct );
    }
    else
    {
        printf("Not enough data to compute trend.\n"); // Not enough data
    }

    printf("-----------------------------\n");

    // Insights
    printf("INSIGHTS:\n");
    if (avg > 0)
    {
        printf("- Average amount PHP%.2f. Keep track of months exceeding average.\n", avg);
    }

    printf("-----------------------------\n");
    wait_enter_2(); // Wait for user
}

void user_view_ranking()
{
    printf("\n=============================\n");
    printf("     View Ranking of Rates\n");
    printf("=============================\n");

    // Open rates file with format(contains: billtype, company, component, value)
    FILE *f = safe_fopen(RATES_FILE, "r");

    char line[MAX_LINE];
    char bt[128], cname[128], comp[128], valstr[64];

    // To collect all unique billtypes found in the file
    char btypes[100][64];
    int bcount = 0;

    // ---------------------------------------------------------
    // FIRST PASS: Extract list of unique bill types
    // ---------------------------------------------------------
    while (fgets(line, sizeof(line), f))
    {
        trimnl(line);

        // Read: billtype, company, component, value
        if (sscanf(line, "%127[^,],%127[^,],%127[^,],%63[^\n]",
                   bt, cname, comp, valstr) >= 4)
        {
            int found = 0;

            // Check if billtype already in the list
            for (int i = 0; i < bcount; i++)
            {
                if (strcmp(btypes[i], bt) == 0)
                {
                    found = 1;
                    break;
                }
            }

            // Add to list if not found
            if (!found) { strcpy(btypes[bcount++], bt); }
        }
    }
    fclose(f);

    // If no bill types exist -> nothing to rank
    if (bcount == 0)
    {
        printf("No billtypes with rates.\n");
        printf("-----------------------------\n");
        wait_enter_2();
        return;
    }

    // ---------------------------------------------------------
    // Show billtype choices
    // ---------------------------------------------------------
    for (int i = 0; i < bcount; i++) {printf("%d) %s\n", i + 1, btypes[i]);}

    printf("0) Back\n");
    printf("-----------------------------\nChoice: ");

    int ch;
    // Validate user input
    if (scanf("%d", &ch) != 1)
    {
        int c;
        while ((c = getchar()) != '\n' && c != EOF) {} // clear input buffer
        return;
    }

    clear_screen();

    if (ch == 0) return;
    if (ch < 1 || ch > bcount)
    {
        printf("Invalid.\n");
        return;
    }

    // Selected billtype
    char *chosen = btypes[ch - 1];

    // ---------------------------------------------------------
    // SECOND PASS: Compute per-company total cost
    // sum = sum of all non-VAT components
    // vat = VAT percentage (if exists)
    // ---------------------------------------------------------
    FILE *rf = safe_fopen(RATES_FILE, "r");

    typedef struct
    {
        char company[128];
        double sum;   // total non-VAT components
        double vat;   // VAT %, if found
    } Cmp;

    Cmp list[200];
    int lcount = 0;

    // Read rates file again and accumulate values
    while (fgets(line, sizeof(line), rf))
    {
        trimnl(line);

        if (sscanf(line, "%127[^,],%127[^,],%127[^,],%63[^\n]",
                   bt, cname, comp, valstr) >= 4)
        {
            // Only process rows that match the chosen billtype
            if (strcmp(bt, chosen) == 0)
            {
                // Find whether company already exists in result list
                int idx = -1;
                for (int i = 0; i < lcount; i++)
                {
                    if (strcmp(list[i].company, cname) == 0) {
                        idx = i;
                        break;
                    }
                }

                // If not found → create new entry
                if (idx == -1)
                {
                    idx = lcount++;
                    strcpy(list[idx].company, cname);
                    list[idx].sum = 0.0;
                    list[idx].vat = 0.0;
                }

                // Check if component is VAT or part of base cost
                if (strcasestr_local(comp, "VAT") != NULL)
                {
                    // VAT component
                    list[idx].vat = atof(valstr);
                }
                else
                {
                    // Regular cost component (add to total)
                    list[idx].sum += atof(valstr);
                }
            }
        }
    }
    fclose(rf);

    // ---------------------------------------------------------
    // Sort companies based on sum (ascending = cheaper first)
    // ---------------------------------------------------------
    for (int i = 0; i < lcount; i++)
    {
        for (int j = i + 1; j < lcount; j++)
        {
            if (list[i].sum > list[j].sum)
            {
                Cmp t = list[i];
                list[i] = list[j];
                list[j] = t;
            }
        }
    }

    // ---------------------------------------------------------
    // DISPLAY RESULT
    // ---------------------------------------------------------
    printf("\n==========================================================\n");
    printf("                         Ranking for %s\n                  (cheapest -> expensive)\n", chosen);
    printf("==========================================================\n");
    printf("\"Shows which company offers the lowest per-unit cost for the selected bill type.\"\n");

    // Print sorted list
    for (int i = 0; i < lcount; i++)
    {
        printf("%d) %s : per-unit=%.2f | VAT=%.2f%%\n", i + 1, list[i].company, list[i].sum, list[i].vat);
    }

    printf("----------------------------------------------------------\n");
    wait_enter_2();
}

void user_smart_budgeting(const char *username)
{
    // Print header
    printf("\n===========================================\n");
    printf("             Smart Budgeting\n");
    printf("            (Enter 0 to cancel)\n");
    printf("===========================================\n");
    printf("\"Input an amount to see if \nyou can pay your unpaid bills \"\n");
    printf("-------------------------------------------\n");

    double salary = -1.0; // Variable to store user's salary

    // Try to load existing salary from file
    FILE *sf = safe_fopen(SALARY_FILE,"r"); // Open salary file
    if (sf)
    {
        char line[MAX_LINE], u[64], v[64]; // Temporary strings for reading
        while (fgets(line, sizeof(line), sf)) // Read each line
        {
            trimnl(line); // Remove newline character
            if (sscanf(line, "%63[^,],%63[^\n]", u, v) >= 2) // Split line into username and value
            {
                if (strcmp(u, username)==0) { salary = atof(v); break; } // Found user's salary
            }
        }
        fclose(sf); // Close file
    }

    // If salary not found, ask user to enter it
    if (salary < 0.0)
    {
        printf("Enter your monthly salary (PHP): ");
        if (scanf("%lf", &salary) != 1 || salary <= 0.0) { printf("Cancelled.\n"); return; } // Cancel if invalid

        // Load existing salary file to update or add new
        FILE *f = safe_fopen(SALARY_FILE,"r");
        char lines[500][MAX_LINE]; int n=0; // Array to hold all lines
        if (f)
        {
            char line[MAX_LINE];
            while (fgets(line, sizeof(line), f))
            {
                trimnl(line); // Remove newline
                strcpy(lines[n++], line); // Copy to array
            }
            fclose(f); // Close file
        }

        int found=0; // Flag to check if user already exists
        for (int i=0;i<n;i++)
        {
            char u[64], v[64]; // Temp variables for parsing
            if (sscanf(lines[i], "%63[^,],%63[^\n]", u, v) >= 2)
            {
                if (strcmp(u, username)==0)
                {
                    snprintf(lines[i], MAX_LINE, "%s,%.2f", username, salary); // Update salary
                    found=1; // Mark as found
                    break;
                }
            }
        }
        if (!found) snprintf(lines[n++], MAX_LINE, "%s,%.2f", username, salary); // Add new user if not found

        // Save all salaries back to file
        FILE *out = safe_fopen(SALARY_FILE, "w");
        for (int i=0;i<n;i++) { fprintf(out, "%s\n", lines[i]); }
        fclose(out);
    }
    else
    {
        // Show existing salary
        printf("Existing salary: PHP %.2f\n", salary);
        printf("Do you want to update it? (y/n): ");
        char yn[8];
        read_token(yn, sizeof(yn)); // Read input
        if (yn[0]=='y' || yn[0]=='Y') // Update if yes
        {
            printf("Enter new salary: ");
            if (scanf("%lf",&salary) == 1) // Read new salary
            {
                // Load file to update salary
                FILE *f = safe_fopen(SALARY_FILE,"r");
                char lines[500][MAX_LINE]; int n=0;
                if (f)
                {
                    char line[MAX_LINE];
                    while (fgets(line, sizeof(line), f))
                    {
                        trimnl(line);
                        strcpy(lines[n++], line); // Copy to array
                    }
                    fclose(f);
                }

                int found=0; // SETTER for update
                for (int i=0;i<n;i++)
                {
                    char u[64], v[64];
                    if (sscanf(lines[i], "%63[^,],%63[^\n]", u, v) >= 2)
                    {
                        if (strcmp(u, username)==0)
                        {
                            snprintf(lines[i], MAX_LINE, "%s,%.2f", username, salary); // Update salary
                            found=1;
                            break;
                        }
                    }
                }
                if (!found) snprintf(lines[n++], MAX_LINE, "%s,%.2f", username, salary); // Add new if missing

                FILE *out = safe_fopen(SALARY_FILE,"w"); // Save back
                for (int i=0;i<n;i++) { fprintf(out, "%s\n", lines[i]); }
                fclose(out);
            }
        }
    }

    // Load all bills
    Bill arr[MAX_BILLS];
    int n=0;
    load_all_bills(arr, &n); // Get all bills from file

    // Prepare array for unpaid bills
    typedef struct
    {
        int idx; // Index in bills array
        char due[16]; // Due date
        double amount; // Amount
    } Unpaid;

    Unpaid ulist[200]; // Array for user's unpaid bills
    int ucount=0; // Counter

    // Collect unpaid bills
    for (int i=0;i<n;i++)
    {
        if (strcmp(arr[i].username, username)==0 && strcmp(arr[i].status,"UNPAID")==0)
        {
            ulist[ucount].idx = i; // Store index
            strcpy(ulist[ucount].due, arr[i].due); // Store due date
            ulist[ucount].amount = arr[i].amount; // Store amount
            ucount++; // Increment counter
        }
    }

    // If no unpaid bills
    if (ucount==0)
    {
        printf("No unpaid bills.\n");
        printf("----------------------------------------------\n");
        wait_enter_2(); // Wait for user
        return;
    }

    // Sort unpaid bills by due date (earliest first)
    for (int i=0;i<ucount;i++)
    {
        for (int j=i+1;j<ucount;j++)
        {
            if (strlen(ulist[i].due)==0) {continue;} // Skip empty dates
            if (strlen(ulist[j].due)==0) {continue;}
            if (strcmp(ulist[i].due, ulist[j].due) > 0)
            {
                Unpaid t=ulist[i]; // Swap
                ulist[i]=ulist[j];
                ulist[j]=t;
            }
        }
    }

    double remain = salary; // Money available
    double totalUnpaid = 0; // Total unpaid bills

    for (int i=0; i<ucount; i++) totalUnpaid += ulist[i].amount; // Sum unpaid

    // Show results
    clear_screen(); // Clear screen
    printf("\n===========================================\n");
    printf("            SMART BUDGETING RESULT\n");
    printf("===========================================\n");
    printf("Your Salary: PHP%.2f\n", salary);
    printf("Total Unpaid Bills: PHP%.2f\n", totalUnpaid);
    printf("----------------------------------------------\n");

    // Check if salary can cover bills
    if (salary >= totalUnpaid)
    {
        printf("ANALYSIS: You CAN pay all unpaid bills with your salary.\n");
        printf("Remaining money after payments: PHP%.2f\n", salary - totalUnpaid);
    }
    else
    {
        printf("ANALYSIS: You CANNOT pay all unpaid bills.\n");
        printf("Money lacking: PHP%.2f\n", totalUnpaid - salary);
        printf("----------------------------------------------\n");
        printf("Bills you can pay with priority (earliest due first):\n");
        remain = salary;

        // Go through bills and check what can be paid
        for (int i=0; i<ucount; i++)
        {
            if (remain >= ulist[i].amount)
            {
                printf("%s - Can Pay (PHP%.2f)\n", ulist[i].due, ulist[i].amount);
                remain -= ulist[i].amount; // Deduct payment
            }
            else
            {
                printf("%s - Cannot Pay (PHP%.2f)\n", ulist[i].due, ulist[i].amount);
            }
        }
    }

    if (remain < 0) { printf("Insufficient funds.\n");}
    printf("----------------------------------------------\n");
    wait_enter_2(); // Wait for user before returning

}

void user_become_admin(const char *username)
{
    printf("\n===============================================\n");
    printf("   Become Admin (request)\n");
    printf("===============================================\n");
    printf("Becoming a company admin gives you:\n - Access to your company's analytics\n - Ability to change company rates (affecting users)\n - View unpaid bills and reports\n");
    printf("-----------------------------------------------\n");

    if (is_admin_request_rejected(username))// Check if a previous request for admin access was rejected
    {
        printf("Status: Rejected\n");
        printf("-----------------------------------------------\n");
    }
    // Check if a request already exists
    if (is_admin_request_pending(username))// Check if a previous request for admin access was pending
    {
        printf("Status: Pending review. You cannot submit another request.\n");
        printf("-----------------------------------------------\n");
        wait_enter_2();
        return; // set to pending
    }

    printf("Do you want to request admin access? (1=Request, 0=Back): "); // Ask user if they want to submit a request
    int ch;
    // Read user input safely
    if (scanf("%d", &ch) != 1)
        {
        // If input is invalid, clear buffer and exit function
        int c;
        while ((c = getchar()) != '\n' && c != EOF) {}
        return;
    }
    if (ch==0) {return;}
    if (ch==1)
    {
        char contact[64], notes[256];// Variables to store contact info and company name

        while (getchar() != '\n' && !feof(stdin)) {} // Clear any leftover newline from previous input
        printf("Enter contact (phone/email): ");
        read_line(contact, sizeof(contact));// Safely read input line

        printf("Enter Company Name: ");
        read_line(notes, sizeof(notes)); // Safely read input line

        // Commas would break the comma-separated file, so replace them with spaces
        for (char *p = contact; *p; p++) {if (*p == ',') {*p = ' ';}}
        for (char *p = notes; *p; p++) {if (*p == ',') {*p = ' ';}}

        if (strlen(contact) == 0 || strlen(notes) == 0)
        {
            printf("-----------------------------------------------\n");
            printf("Contact and company name cannot be empty. Request not sent.\n");
            printf("-----------------------------------------------\n");
            wait_enter();
            return;
        }

        add_admin_request(username, contact, notes);  // Add the admin request to the file with status PENDING
        printf("-----------------------------------------------\n");
        printf("Request submitted. Programmer will review!\n");
        printf("-----------------------------------------------\n");
        wait_enter();
    }
}

void user_manage_account(const char *username)
{
    while (1)
    {
        clear_screen();  // Clear the screen
        printf("\n=============================\n");
        printf("        Manage Account\n");
        printf("=============================\n");
        printf("1) Change password\n0) Back\n");
        printf("-----------------------------\nChoice: ");

        // Read user's menu choice safely
        int ch;
        if (scanf("%d", &ch) != 1) {
            // If input is not a number, clear input buffer
            int c;
            while ((c = getchar()) != '\n' && c != EOF) {}
            continue; // go back to start of loop
        }

        clear_screen(); // Clear the screen
        if (ch==0) {break;}
        if (ch==1)
        {
            char cur[64], neu[64];  // Arrays to store current and new password
            printf("\n=============================\n");
            printf("        Change Password\n");
            printf("          (no spaces)\n");
            printf("=============================\n");
            printf("Enter current password: ");
            read_token(cur, sizeof(cur));

            printf("Enter new password: ");
            read_token(neu, sizeof(neu));
            printf("\n-----------------------------\n");
            //rewrite
            FILE *f = safe_fopen(ACCOUNTS_FILE,"r");
            char lines[MAX_USERS][MAX_LINE];    // Store all lines from file
            int n=0; // Number of lines read
            char line[MAX_LINE], u[128], p[128], r[64], c[128];

            while (fgets(line, sizeof(line), f)) // Read each line of the file into the array 'lines'
            {
                trimnl(line); // Remove newline at the end
                strcpy(lines[n++], line); // Copy line into array
            }
            fclose(f); // Close file

            int updated=0; // Tell to check if password is updated
            for (int i=0;i<n;i++)
            {
                if (sscanf(lines[i], "%127[^,],%127[^,],%63[^,],%127[^\n]", u,p,r,c) >= 3) // read line into username, password, role, contact
                {
                    if (strcmp(u, username)==0 && strcmp(p, cur)==0)  // check correct usr and pass
                    {
                        snprintf(lines[i], MAX_LINE, "%s,%s,%s,%s", u, neu, r, c);   // Update password in memory
                        updated=1; // Mark as updated
                        break; // Stop loooping
                    }
                }
            }

            if (updated)
            {
                FILE *out=safe_fopen(ACCOUNTS_FILE,"w");
                for (int i=0;i<n;i++) { fprintf(out,"%s\n",lines[i]); } // Write each line

                fclose(out); // Close file
                clear_screen();  // Clear the screen
                printf("-----------------------------\n");
                printf("    Password updated.\n");
                printf("-----------------------------\n");
                wait_enter();
            }
            else
            {
                clear_screen();  // Clear the screen
                printf("-----------------------------\n");
                printf("Current password incorrect.\n");
                printf("-----------------------------\n");
                wait_enter();
            }
        }
    }
}

void user_menu(const char *username)
{
    while (1)
    {
        int unpaid, dueSoon, rateUpd, overdue; // Variables to store notification counts

        compute_user_notifs(username, &unpaid, &dueSoon, &rateUpd, &overdue); // We pass the addresses using & so the function can change these variables directly

        clear_screen();    // Clear the screen
        if (unpaid || dueSoon || rateUpd || overdue) // Show if there are any notifications
        {
            printf("\n=============================\n");
            printf("        USER MENU\n");
            printf("=============================\n");
            printf("Notif: Unpaid(%d)   DueSoon(%d) \n       RateUpdate(%d) Overdue(%d)\n", unpaid, dueSoon, rateUpd, overdue);
            printf("-----------------------------\n");
        }
        else // If no notifications, just show the menu header
        {
            printf("\n=============================\n");
            printf("        USER MENU\n");
            printf("=============================\n");
        }

        printf("1. Add Bill\n2. View Bills\n3. Notifications (%d)\n4. Forecast Next Bill\n5. Trend & Analysis\n6. View Ranking of Rates\n7. Smart Budgeting\n8. Become Admin (request)\n9. Manage Account\n0. Logout\n", unpaid+dueSoon+rateUpd+overdue);   // Show the menu options. Sum of all notifications is shown for option 3
        printf("-----------------------------\nEnter choice: ");

        // Variable to store the user's menu choice
        int ch;

        // Read user's input safely. If input is not a number, clear input buffer and repeat loop
        if (scanf("%d", &ch) != 1)
        {
            int c;
            while ((c = getchar()) != '\n' && c != EOF) {} // clear input buffer
            continue; // go back to start of loop
        }

        clear_screen();// Clear the screen again before executing choice
        if (ch==0) {break;} // Logout
        if (ch==1) {add_bill_user(username);}               // Add a new bill
        else if (ch==2) {user_view_bills(username);}        // View existing bills
        else if (ch==3) {user_notifications(username);}     // View notifications
        else if (ch==4) {user_forecast(username);}          // Forecast next bill
        else if (ch==5) {user_trend_analysis(username);}    // Show trends and analysis
        else if (ch==6) {user_view_ranking();}              // View ranking of rates
        else if (ch==7) {user_smart_budgeting(username);}   // Smart budgeting feature
        else if (ch==8) {user_become_admin(username);}      // Request to become admin
        else if (ch==9) {user_manage_account(username);}    // Manage account details
        else {printf("Invalid.\n");}
    }
}

//================================================================================================================================
//                                              MAIN MENU
//================================================================================================================================
int main()
{
        init_data_files(); // create the data folder/files on first run
        printf("======================================================\n");
        printf("                    BillEASE\n");
        printf("======================================================\n");
        printf("- Track your bills easily\n");
        printf("- Get alerts before due dates\n");
        printf("- See which company has the cheapest rates\n");
        printf("- Forecast your next electric/water bill\n");
        printf("- Use smart budgeting to check if you can pay bills\n");
        printf("- Request admin access for your company to gain data\n");
        printf("======================================================\n");
        wait_enter();
    while (1)
    {
        clear_screen();
        printf("==================================\n");
        printf("          BillEASE\n");
        printf("     manage bills with ease\n");
        printf("===================================\n");
        printf("1. Login\n2. Create User Account\n3. Exit\n");
        printf("----------------------------------\nEnter choice: ");
        int choice;
        if (scanf("%d", &choice) != 1) { int c; while ((c=getchar())!='\n' && c!=EOF) {} continue; }
        clear_screen();
        if (choice == 1)
        {
            char role[64], username[64];
            if (login_prompt(role, username))
            {
                clear_screen();
                printf("\n------------------------------\n");
                printf("  WELCOME %s(%s)!!!\n", username, role);
                printf("------------------------------\n");
                wait_enter();
                clear_screen();

                if (strcmp(role, "PROGRAMMER")==0) {programmer_menu(username);}
                else if (strcmp(role, "COMPANY_ADMIN")==0)
                {
                    char company[128] = "";
                    get_account_role_company(username, role, company);
                    company_admin_menu(username, company);
                }
                else {user_menu(username);}

            }
            else
            {
                clear_screen();
                printf("\n--------------------------------\n");
                printf("!!Incorrect username or password!!\n");
                printf("--------------------------------\n");
                wait_enter();
            }
        }
        else if (choice == 2) {create_user_account();}
        else if (choice == 3) {printf("Leaving....\n"); break;}
        else {printf("Invalid.\n");}
    }
return 0;
}
