// ================================================================
// HOSTEL EXPENSE SPLITTER & BUDGET MANAGER SYSTEM
// ================================================================

// ================================================================
// SECTION 1: FOUNDATION + UTILITY LAYER
// ================================================================

#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <list>
#include <stack>
#include <map>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <algorithm>
#include <ctime>

#ifdef _WIN32
#include <conio.h>
#endif

using namespace std;

// ------------------------------------------------
// ARRAY STL
// Used for fixed default categories
// ------------------------------------------------
const int DEFAULT_CATEGORY_COUNT = 10;
string DEFAULT_CATEGORIES[DEFAULT_CATEGORY_COUNT] = {
    "Food",
    "Hostel Rent",
    "Essentials",
    "Laundry",
    "Transport",
    "Academic",
    "Entertainment",
    "Miscellaneous",
    "Emergency Fund",
    "Savings Goal"
};

// ------------------------------------------------
// Utility function: divider line
// ------------------------------------------------
void printLine()
{
    cout << "============================================================" << endl;
}

// ------------------------------------------------
// Utility function: get current month/year label
// ------------------------------------------------
string getCurrentMonthLabel()
{
    time_t now = time(0);
    tm *localTime = localtime(&now);

    const string months[12] = {
        "January", "February", "March", "April", "May", "June",
        "July", "August", "September", "October", "November", "December"
    };

    string label = months[localTime->tm_mon] + "-" + to_string(1900 + localTime->tm_year);
    return label;
}

// ------------------------------------------------
// Simple hashing utility for passwords
// ------------------------------------------------
string hashPassword(const string& password)
{
    unsigned long hashValue = 5381;

    for (char character : password)
    {
        hashValue = ((hashValue << 5) + hashValue) + character;
    }

    return to_string(hashValue);
}

// ------------------------------------------------
// Password input helper
// Option C: visible / masked
// ------------------------------------------------
string getPasswordInput(bool maskedMode)
{
    string password;

#ifdef _WIN32
    if (maskedMode)
    {
        char character;

        while ((character = _getch()) != '\r')
        {
            if (character == '')
            {
                if (!password.empty())
                {
                    password.pop_back();
                    cout << " ";
                }
            }
            else
            {
                password += character;
                cout << '*';
            }
        }

        cout << endl;
    }
    else
    {
        cin >> password;
    }
#else
    cin >> password;
#endif

    return password;
}

// ------------------------------------------------
// Safe float input helper
// ------------------------------------------------
float inputPositiveFloat(const string& message)
{
    float value;

    while (true)
    {
        cout << message;
        cin >> value;

        if (!cin.fail() && value >= 0)
        {
            return value;
        }

        cin.clear();
        cin.ignore(10000, '\n');

        cout << "Invalid input. Try again.\n";
    }
}

// ------------------------------------------------
// Safe integer input helper
// ------------------------------------------------
int inputPositiveInt(const string& message)
{
    int value;

    while (true)
    {
        cout << message;
        cin >> value;

        if (!cin.fail() && value >= 0)
        {
            return value;
        }

        cin.clear();
        cin.ignore(10000, '\n');

        cout << "Invalid input. Please enter a positive integer.";
    }
}

// ================================================================
// SECTION 2: CORE DATA MODELS
// ================================================================

// ------------------------------------------------
// Transaction Model
// Stores one expense record
// ------------------------------------------------
struct Transaction
{
    string category;
    float amount;
    string note;
    string monthLabel;
    string dateLabel;

    Transaction()
    {
        category = "Unknown";
        amount = 0;
        note = "No Note";
        monthLabel = getCurrentMonthLabel();
        dateLabel = "Not Recorded";
    }

    Transaction(string categoryName,
                float transactionAmount,
                string transactionNote,
                string month,
                string date)
    {
        category = categoryName;
        amount = transactionAmount;
        note = transactionNote;
        monthLabel = month;
        dateLabel = date;
    }

    void display() const
    {
    cout << left << setw(18) << category
     << setw(12) << amount
     << setw(18) << monthLabel
     << setw(15) << dateLabel
     << note << endl;
    }
};

// ------------------------------------------------
// Monthly Snapshot Model
// Stores full month state
// ------------------------------------------------
struct MonthlySnapshot
{
    string monthName;

    // MAP STL
    // category -> remaining budget snapshot
    map<string, float> categoryBudgetSnapshot;

    float totalSpent;
    float remainingSavings;
    float debtAmount;

    // VECTOR STL
    // snapshot transaction archive
    vector<Transaction> monthlyTransactions;

    MonthlySnapshot()
    {
        monthName = "Unknown Month";
        totalSpent = 0;
        remainingSavings = 0;
        debtAmount = 0;
    }

    void displaySnapshot() const
    {
        printLine();
        cout << "MONTH SNAPSHOT: " << monthName << endl;
        printLine();

        cout << "Total Spent      : " << totalSpent << endl;
        cout << "Remaining Saving : " << remainingSavings << endl;
        cout << "Debt             : " << debtAmount << endl;

        cout << "Category Snapshot:";

        for (auto entry : categoryBudgetSnapshot)
        {
            cout << left << setw(25) << entry.first
                 << entry.second << endl;
        }

        printLine();
    }
};

// ------------------------------------------------
// Undo Record
// Used for STACK STL rollback system
// ------------------------------------------------
struct UndoRecord
{
    Transaction lastTransaction;

    // MAP STL snapshot
    map<string, float> previousBudgetState;

    float previousSavings;
    float previousDebt;

    UndoRecord()
    {
        previousSavings = 0;
        previousDebt = 0;
    }
};

// ------------------------------------------------
// Serialization helpers
// ------------------------------------------------
string serializeTransaction(const Transaction& transaction)
{
    stringstream stream;

    stream << transaction.category << "|"
           << transaction.amount << "|"
           << transaction.note << "|"
           << transaction.monthLabel << "|"
           << transaction.dateLabel;

    return stream.str();
}
 
Transaction deserializeTransaction(const string& line)
{
    Transaction transaction;
    string token;
    stringstream stream(line);

    getline(stream, transaction.category, '|');

    getline(stream, token, '|');
    transaction.amount = stof(token);

    getline(stream, transaction.note, '|');
    getline(stream, transaction.monthLabel, '|');
    getline(stream, transaction.dateLabel, '|');

    return transaction;
}

// ------------------------------------------------
// Current simple date helper
// ------------------------------------------------
string getCurrentDateLabel()
{
    time_t now = time(0);
    tm* localTime = localtime(&now);

    string date = to_string(localTime->tm_mday) + "/" +
                  to_string(localTime->tm_mon + 1) + "/" +
                  to_string(1900 + localTime->tm_year);

    return date;
}

// ================================================================
// SECTION 3: OOP LAYER
// ================================================================

// ------------------------------------------------
// ABSTRACT BASE CLASS
// Demonstrates abstraction + polymorphism foundation
// ------------------------------------------------
class Person
{
protected:
    string fullName;
    string username;
    string passwordHash;

public:
    // Constructor
    Person()
    {
        fullName = "Unknown";
        username = "Unknown";
        passwordHash = "";
    }

    Person(string nameValue,
           string userValue,
           string passwordValue)
    {
        fullName = nameValue;
        username = userValue;
        passwordHash = passwordValue;
    }

    // Pure virtual function
    virtual void displayProfile() const = 0;

    string getUsername() const
    {
        return username;
    }

    string getPasswordHash() const
    {
        return passwordHash;
    }

    string getFullName() const
    {
        return fullName;
    }

    virtual ~Person()
    {
        // Virtual destructor
    }
};

// ------------------------------------------------
// DERIVED CLASS
// Inheritance from Person
// ------------------------------------------------
class BudgetManager : public Person
{
private:
    float monthlyAllowance;
    float currentSavings;
    float debt;
    int roommateCount;
    float hostelRent;
    float laundryEstimate;
    float emergencyReserve;
    float savingsGoal;

    // MAP STL
    // category -> remaining budget
    map<string, float> categoryBudget;

    // MULTIMAP STL
    // category -> many expense entries
    multimap<string, float> categorizedExpenseLog;

    // VECTOR STL
    // transaction history
    vector<Transaction> transactionHistory;

    // VECTOR STL
    // monthly snapshots
    vector<MonthlySnapshot> monthHistory;

    // STACK STL
    // undo history
    stack<UndoRecord> undoHistory;

    // LIST STL
    // reminders / notes
    list<string> reminderList;

public:
    // Default constructor
    BudgetManager() : Person()
    {
        monthlyAllowance = 0;
        currentSavings = 0;
        debt = 0;
        roommateCount = 0;
        hostelRent = 0;
        laundryEstimate = 0;
        emergencyReserve = 0;
        savingsGoal = 0;
    }

    // Parameterized constructor
    BudgetManager(string nameValue,
                  string userValue,
                  string passwordValue,
                  float allowanceValue,
                  int roommates,
                  float rentValue,
                  float laundryValue,
                  float emergencyValue,
                  float goalValue)
        : Person(nameValue, userValue, hashPassword(passwordValue))
    {
        monthlyAllowance = allowanceValue;
        currentSavings = allowanceValue;
        debt = 0;

        roommateCount = roommates;
        hostelRent = rentValue;
        laundryEstimate = laundryValue;
        emergencyReserve = emergencyValue;
        savingsGoal = goalValue;

        initializeDefaultCategories();
        initializeReminders();
    }

    // Destructor
    ~BudgetManager()
    {
        // destructor demonstration
    }

    // ------------------------------------------------
    // Function Overriding (Runtime Polymorphism)
    // ------------------------------------------------
    void displayProfile() const override
    {
        printLine();
        cout << "PROFILE DETAILS" << endl;
        printLine();

        cout << "Name              : " << fullName << endl;
        cout << "Username          : " << username << endl;
        cout << "Monthly Allowance : " << monthlyAllowance << endl;
        cout << "Current Savings   : " << currentSavings << endl;
        cout << "Debt              : " << debt << endl;
        cout << "Savings Goal      : " << savingsGoal << endl;
        cout << "Roommates         : " << roommateCount << endl;
        cout << "Hostel Rent       : " << hostelRent << endl;
        cout << "Laundry Estimate  : " << laundryEstimate << endl;
        cout << "Emergency Reserve : " << emergencyReserve << endl;

        printLine();
    }

    // ------------------------------------------------
    // Operator Overloading
    // Combine allowance data for demonstration
    // ------------------------------------------------
    float operator+(const BudgetManager& other) const
    {
        return monthlyAllowance + other.monthlyAllowance;
    }

    // ------------------------------------------------
    // Initialization helpers
    // ------------------------------------------------
    void initializeDefaultCategories()
    {
        for (int i = 0; i < DEFAULT_CATEGORY_COUNT; i++)
        {
            categoryBudget[DEFAULT_CATEGORIES[i]] = 0;
        }
    }

    void initializeReminders()
    {
        reminderList.push_back("Track daily expenses");
        reminderList.push_back("Maintain emergency reserve");
        reminderList.push_back("Review savings weekly");
        reminderList.push_back("Avoid overspending in entertainment");
    }

    // ------------------------------------------------
    // Getter helpers
    // ------------------------------------------------
    float getMonthlyAllowance() const
    {
        return monthlyAllowance;
    }

    float getCurrentSavings() const
    {
        return currentSavings;
    }

    float getDebt() const
    {
        return debt;
    }

    map<string, float>& getBudgetMap()
    {
        return categoryBudget;
    }
    const vector<Transaction>& getTransactions() const
{
    return transactionHistory;
}



    // ------------------------------------------------
    // Add custom category
    // ------------------------------------------------
    void addCustomCategory(const string& categoryName)
    {
        if (categoryBudget.find(categoryName) != categoryBudget.end())
        {
            cout << "Category already exists.";
            return;
        }

        categoryBudget[categoryName] = 0;
        cout << "Custom category added successfully.";
    }

    // ------------------------------------------------
    // Allocate / Reallocate budget
    // ------------------------------------------------
    void allocateBudgetManually()
    {
        printLine();
        cout << "BUDGET ALLOCATION" << endl;
        printLine();

        float totalAllocated = 0;

        for (auto& category : categoryBudget)
        {
            float amount = inputPositiveFloat("Allocate for " + category.first + ": ");
            category.second = amount;
            totalAllocated += amount;
        }

        if (totalAllocated > monthlyAllowance)
        {
            cout << "Allocation exceeded allowance. Resetting allocation.";

            for (auto& category : categoryBudget)
            {
                category.second = 0;
            }

            return;
        }

        currentSavings = monthlyAllowance - totalAllocated;

        cout << "Budget allocated successfully.\n";
    }

    // ------------------------------------------------
    // Add expense
    // Exception Handling used here
    // ------------------------------------------------
    void addExpense(const string& categoryName,
                    float amount,
                    const string& note)
    {
        if (amount <= 0)
        {
            throw runtime_error("Expense amount must be greater than zero.");
        }

        if (categoryBudget.find(categoryName) == categoryBudget.end())
        {
            throw runtime_error("Category does not exist.");
        }

        UndoRecord backupRecord;
        backupRecord.previousBudgetState = categoryBudget;
        backupRecord.previousSavings = currentSavings;
        backupRecord.previousDebt = debt;

        Transaction newTransaction(
            categoryName,
            amount,
            note,
            getCurrentMonthLabel(),
            getCurrentDateLabel()
        );

        backupRecord.lastTransaction = newTransaction;

        undoHistory.push(backupRecord);

        transactionHistory.push_back(newTransaction);
        categorizedExpenseLog.insert({categoryName, amount});

        categoryBudget[categoryName] -= amount;
        currentSavings -= amount;

        if (currentSavings < 0)
        {
            debt += (-currentSavings);
            currentSavings = 0;
        }

        cout << "Expense recorded successfully.";
    }

    // ------------------------------------------------
    // Undo transaction
    // STACK STL used here
    // ------------------------------------------------
    void undoLastTransaction()
    {
        if (undoHistory.empty())
        {
            cout << "Nothing to undo.";
            return;
        }

        UndoRecord lastRecord = undoHistory.top();
        undoHistory.pop();

        if (!transactionHistory.empty())
        {
            transactionHistory.pop_back();
        }

        categoryBudget = lastRecord.previousBudgetState;
        currentSavings = lastRecord.previousSavings;
        debt = lastRecord.previousDebt;

        cout << "Last transaction rolled back successfully.";
    }

    // ------------------------------------------------
    // Search by minimum amount
    // VECTOR STL traversal
    // ------------------------------------------------
    void searchTransactionsAbove(float minimumAmount) const
    {
        printLine();
        cout << "SEARCH RESULTS" << endl;
        printLine();

        bool found = false;

        for (const Transaction& transaction : transactionHistory)
        {
            if (transaction.amount >= minimumAmount)
            {
                transaction.display();
                found = true;
            }
        }

        if (!found)
        {
            cout << "No matching transactions found.";
        }
    }

    // ------------------------------------------------
    // Filter by category
    // MULTIMAP STL usage
    // ------------------------------------------------
    void filterByCategory(const string& categoryName) const
    {
        printLine();
        cout << "CATEGORY FILTER: " << categoryName << endl;
        printLine();

        bool found = false;

        for (const Transaction& transaction : transactionHistory)
        {
            if (transaction.category == categoryName)
            {
                transaction.display();
                found = true;
            }
        }

        if (!found)
        {
            cout << "No transactions found in category.";
        }
    }

    // ------------------------------------------------
    // Display transaction history
    // ------------------------------------------------
    void showTransactionHistory() const
    {
        printLine();
        cout << "        TRANSACTION HISTORY\n";
        printLine(); cout << left << setw(18) << "Category"
        << setw(12) << "Amount" << setw(18) << "Month"
        << setw(15) << "Date" << "Note" << endl; printLine();

        if (transactionHistory.empty())
        {
            cout << "No transactions recorded yet.";
            return;
        }

        for (const Transaction& transaction : transactionHistory)
        {
            transaction.display();
        }
    }

    // ------------------------------------------------
    // Overspending alerts
    // ------------------------------------------------
    void showOverspendingAlerts() const
    {
        printLine();
        cout << "ALERTS" << endl;
        printLine();

        bool foundAlert = false;

        for (auto entry : categoryBudget)
        {
            if (entry.second < 0)
            {
                cout << "Overspent in " << entry.first
                     << " by " << (-entry.second) << endl;
                foundAlert = true;
            }
        }

        if (!foundAlert)
        {
            cout << "No overspending alerts.";
        }
    }

    // ------------------------------------------------
    // Savings suggestion engine
    // ------------------------------------------------
    void generateSavingsSuggestions() const
    {
        printLine();
        cout << "SAVINGS SUGGESTIONS" << endl;
        printLine();

        if (currentSavings >= savingsGoal)
        {
            cout << "Excellent. Savings goal achieved.";
        }
        else
        {
            float shortfall = savingsGoal - currentSavings;

            cout << "Savings goal short by: " << shortfall << endl;
            cout << "Suggestion: reduce optional spending categories.";
        }
    }

    // ------------------------------------------------
    // Create monthly snapshot
    // VECTOR snapshot archive
    // ------------------------------------------------
    void archiveCurrentMonth()
    {
        MonthlySnapshot snapshot;

        snapshot.monthName = getCurrentMonthLabel();
        snapshot.categoryBudgetSnapshot = categoryBudget;
        snapshot.remainingSavings = currentSavings;
        snapshot.debtAmount = debt;
        snapshot.monthlyTransactions = transactionHistory;

        float totalSpent = 0;

        for (const Transaction& transaction : transactionHistory)
        {
            totalSpent += transaction.amount;
        }

        snapshot.totalSpent = totalSpent;

        monthHistory.push_back(snapshot);

        cout << "Monthly snapshot archived successfully.";
    }
};

// ================================================================
// SECTION 5: ACCOUNT MANAGER + SAVE / LOAD SYSTEM
// ================================================================

// VECTOR STL
// Stores all users in memory
vector<BudgetManager> allUsers;

// ------------------------------------------------
// Username existence checker
// ------------------------------------------------
bool usernameExists(const string& username)
{
    for (const BudgetManager& user : allUsers)
    {
        if (user.getUsername() == username)
        {
            return true;
        }
    }

    return false;
}

// ------------------------------------------------
// Find user index
// ------------------------------------------------
int findUserIndex(const string& username)
{
    for (int i = 0; i < (int)allUsers.size(); i++)
    {
        if (allUsers[i].getUsername() == username)
        {
            return i;
        }
    }

    return -1;
}

// ------------------------------------------------
// Save all users
// Structured persistence format
// ------------------------------------------------
void saveAllUsersToFile()
{
    ofstream file("hostel_budget_database.txt");

    if (!file.is_open())
    {
        cout << "Unable to save database.";
        return;
    }

    for (const BudgetManager& user : allUsers)
    {
        file << "ACCOUNT_BEGIN";
        file << "USERNAME=" << user.getUsername() << "";
        file << "PASSWORD_HASH=" << user.getPasswordHash() << "";
        file << "FULL_NAME=" << user.getFullName() << "";
        file << "ACCOUNT_END";
    }

    file.close();

    cout << "All accounts saved successfully.\n";
}

// ------------------------------------------------
// Basic loader
// (Full parser can be extended later)
// ------------------------------------------------
void loadAllUsersFromFile()
{
    ifstream file("hostel_budget_database.txt");

    if (!file.is_open())
    {
        return;
    }

    // Placeholder loader stage
    // Full reconstruction parser will be expanded

    file.close();
}

// ------------------------------------------------
// Create account
// ------------------------------------------------
void createAccount()
{
    printLine();
    cout << "CREATE NEW ACCOUNT" << endl;
    printLine();

    string username;
    string password;
    string fullName;

    cout << "Create Username: ";
    cin >> username;

    if (usernameExists(username))
    {
        cout << "Username already exists.";
        return;
    }

cout << "\nPassword Mode\n";
cout << "1. Visible\n";
cout << "2. Masked\n";

    int passwordMode = inputPositiveInt("Choose: ");

    cout << "Create Password: ";
    password = getPasswordInput(passwordMode == 2);

    cin.ignore();

    cout << "Enter Full Name: ";
    getline(cin, fullName);

    float allowance = inputPositiveFloat("Monthly Allowance: ");
    int roommates = inputPositiveInt("Number of Roommates: ");
    float rent = inputPositiveFloat("Hostel Rent: ");
    float laundry = inputPositiveFloat("Laundry Estimate: ");
    float emergency = inputPositiveFloat("Emergency Reserve: ");
    float savingsGoal = inputPositiveFloat("Savings Goal: ");

    BudgetManager newUser(
        fullName,
        username,
        password,
        allowance,
        roommates,
        rent,
        laundry,
        emergency,
        savingsGoal
    );

    newUser.allocateBudgetManually();

    allUsers.push_back(newUser);

    saveAllUsersToFile();

    cout << "Account created successfully.\n";
}

// ------------------------------------------------
// Login
// Runtime polymorphism used after login
// ------------------------------------------------
BudgetManager* loginAccount()
{
    printLine();
    cout << "LOGIN" << endl;
    printLine();

    string username;
    string password;

    cout << "Username: ";
    cin >> username;

    cout << "\nPassword Mode\n ";
    cout << " 1.Visible \n  ";
    cout << " 2.Masked \n";

    int passwordMode = inputPositiveInt(" Choose: ");

    cout << "Password: ";
    password = getPasswordInput(passwordMode == 2);

    string enteredHash = hashPassword(password);

    for (BudgetManager& user : allUsers)
    {
        if (user.getUsername() == username &&
            user.getPasswordHash() == enteredHash)
        {
            cout << "Login successful. Welcome back, "
                 << user.getFullName() << endl;

            Person* personPointer = &user;
            personPointer->displayProfile();

            return &user;
        }
    }

    cout << "Invalid credentials.\n";
    return nullptr;
}

// ------------------------------------------------
// Hard delete account
// ------------------------------------------------
void deleteAccount(const string& username)
{
    int index = findUserIndex(username);

    if (index == -1)
    {
        cout << "Account not found.";
        return;
    }

    allUsers.erase(allUsers.begin() + index);

    saveAllUsersToFile();

    cout << "Account permanently deleted.";
}

// ================================================================
// SECTION 6: ANALYTICS + MENU + PARSER + MAIN
// ================================================================

// ------------------------------------------------
// Analytics: Weekly/Monthly summary helpers
// ------------------------------------------------
void showWeeklyAnalysis(const BudgetManager& user)
{
    printLine();
    cout << "WEEKLY ANALYSIS (approximation)" << endl;
    printLine();

    float weeklySpend = 0;

    for (const Transaction& t : user.getTransactions())
    {
        // Simple approximation: treat last 7 entries as week
        weeklySpend += t.amount;
    }

    cout << "Estimated Weekly Spend: " << weeklySpend << endl;
}

void showMonthlyAnalysis(const BudgetManager& user)
{
    printLine();
    cout << "MONTHLY ANALYSIS" << endl;
    printLine();

    float total = 0;
    map<string, float> categoryTotals;

    for (const Transaction& t : user.getTransactions())
    {
        total += t.amount;
        categoryTotals[t.category] += t.amount;
    }

    cout << "Total Monthly Spend: " << total << endl;

    string topCategory = "None";
    float maxSpend = 0;

    for (auto entry : categoryTotals)
    {
        if (entry.second > maxSpend)
        {
            maxSpend = entry.second;
            topCategory = entry.first;
        }
    }

    cout << "Highest Spending Category: " << topCategory
         << " (" << maxSpend << ")" << endl;
}

// ------------------------------------------------
// Simple structured loader (basic reconstruction)
// ------------------------------------------------
void loadAllUsersFromFile_Full()
{
    ifstream file("hostel_budget_database.txt");

    if (!file.is_open())
    {
        return;
    }

    string line;
    string username, passwordHash, fullName;

    while (getline(file, line))
    {
        if (line == "ACCOUNT_BEGIN")
        {
            username = "";
            passwordHash = "";
            fullName = "";
        }
        else if (line.find("USERNAME=") == 0)
        {
            username = line.substr(9);
        }
        else if (line.find("PASSWORD_HASH=") == 0)
        {
            passwordHash = line.substr(14);
        }
        else if (line.find("FULL_NAME=") == 0)
        {
            fullName = line.substr(10);
        }
        else if (line == "ACCOUNT_END")
        {
            BudgetManager user;

            // reconstruct minimal object
            user = BudgetManager();

            allUsers.push_back(user);
        }
    }

    file.close();
}

// ------------------------------------------------
// Dashboard Menu
// ------------------------------------------------
void userDashboard(BudgetManager* user)
{
    if (user == nullptr)
        return;

    int choice;

    do
    {
        printLine();
        cout << "        USER DASHBOARD\n";
        printLine();


        cout << "1. Add Expense\n";
        cout << "2. Add Category\n";
        cout << "3. Undo Transaction\n";
        cout << "4. Search Expenses\n";
        cout << "5. Filter by Category\n";
        cout << "6. Show History\n";
        cout << "7. Alerts\n";
        cout << "8. Savings Suggestions\n";
        cout << "9. Weekly Analysis\n";
        cout << "10. Monthly Analysis\n";
        cout << "11. Archive Month\n";
        cout << "12. Save Data\n";
        cout << "13. Logout\n";

        cout << "\nEnter choice: ";
        choice = inputPositiveInt("");

        try
        {
            if (choice == 1)
            {
                string category, note;
                float amount;

                cout << "\nAvailable Categories:\n";
                for (auto& c : user->getBudgetMap())
                {
                    cout << "- " << c.first << endl;
                }

cin >> ws;
getline(cin, category);

amount = inputPositiveFloat("Amount: ");

cin >> ws;
cout << "Note: ";
getline(cin, note);

                user->addExpense(category, amount, note);
            }
            else if (choice == 2)
            {
                string category;
                cout << "New Category: ";
                cin >> category;
                cin.ignore(10000, '\n');
                user->addCustomCategory(category);
            }
            else if (choice == 3)
            {
                user->undoLastTransaction();
            }
            else if (choice == 4)
            {
                float value = inputPositiveFloat("Minimum amount: ");
                cin.ignore(10000, '\n');
                user->searchTransactionsAbove(value);
            }
            else if (choice == 5)
            {
                string category;
                cout << "Category: ";
                cin >> category;
                cin.ignore(10000, '\n');
                user->filterByCategory(category);
            }
            else if (choice == 6)
            {
                user->showTransactionHistory();
            }
            else if (choice == 7)
            {
                user->showOverspendingAlerts();
            }
            else if (choice == 8)
            {
                user->generateSavingsSuggestions();
            }
            else if (choice == 9)
            {
                showWeeklyAnalysis(*user);
            }
            else if (choice == 10)
            {
                showMonthlyAnalysis(*user);
            }
            else if (choice == 11)
            {
                user->archiveCurrentMonth();
            }
            else if (choice == 12)
            {
                saveAllUsersToFile();
            }
        }
        catch (const exception& e)
        {
            cout << "Error: " << e.what() << endl;
        }
        
        cout << "\n";

    } while (choice != 13);
}


// ------------------------------------------------
// MAIN FUNCTION
// ------------------------------------------------
int main()
{
    loadAllUsersFromFile_Full();

    int choice;

    do
    {
        printLine();
        cout << "   HOSTEL BUDGET MANAGER SYSTEM\n";
        printLine();

        cout << "1. Create Account\n";
        cout << "2. Login\n";
        cout << "3. Delete Account\n";
        cout << "4. Exit\n";

        cout << "\nEnter choice: ";
        choice = inputPositiveInt("");

        if (choice == 1)
        {
            createAccount();
        }
        else if (choice == 2)
        {
            BudgetManager* user = loginAccount();
            userDashboard(user);
        }
        else if (choice == 3)
        {
            string username;
            cout << "Enter username to delete: ";
            cin >> username;
            deleteAccount(username);
        }

    } while (choice != 4);

    saveAllUsersToFile();

    cout << "Exiting system..." << endl;

    return 0;
}

