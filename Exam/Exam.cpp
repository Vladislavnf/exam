#define _CRT_SECURE_NO_WARNINGS 
#include <iostream>
#include <vector>
#include <map>
#include <string>
#include <algorithm>
#include <fstream>
#include <ctime>
#include <iomanip>

using namespace std;

// --- Клас Transaction представляє одну фінансову операцію ---
class Transaction {
private:
    string category;  // Категорія витрати або надходження
    double amount;    // Сума операції (позитивна для доходів, від'ємна для витрат)
    time_t timestamp; // Час операції

public:
  
    Transaction(const string& cat, double amt, time_t t) : category(cat), amount(amt), timestamp(t) {}

    double getAmount() const { return amount; }       
    string getCategory() const { return category; }  
    time_t getTime() const { return timestamp; }     

    // Формує рядок з інформацією про транзакцію у форматі "дата | категорія : сума"
    string toString() const {
        char buf[100];
        tm* timeinfo = localtime(&timestamp);
        strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", timeinfo);
        return string(buf) + " | " + category + " : " + to_string(amount);
    }
};

// --- Базовий клас Wallet представляє гаманець ---
class Card {
protected:
    string name;                    // Назва гаманця
    double balance;                 // Баланс
    vector<Transaction> history;    // Історія транзакцій

public:
    Card(const string& n, double b = 0.0) : name(n), balance(b) {} 

    // Метод поповнення балансу
    virtual void deposit(double amount, const string& category = "Deposit", time_t t = time(nullptr)) {
        balance += amount;                          // Додаємо суму до балансу
        history.emplace_back(category, amount, t); // Додаємо транзакцію в історію
    }

    // Метод витрати грошей
    virtual bool spend(double amount, const string& category, time_t t = time(nullptr)) {
        if (balance < amount) {                     // Перевірка достатності коштів
            cout << "Insufficient funds in " << name << endl;
            return false;
        }
        balance -= amount;                          // Віднімаємо суму
        history.push_back(Transaction(category, -amount, t)); // Додаємо витрату в історію
        return true;
    }

    double getBalance() const { return balance; }                
    const vector<Transaction>& getHistory() const { return history; } 
    string getName() const { return name; }                  

    // Збереження історії транзакцій у файл
    void saveHistory(ofstream& file) const {
        file << "Wallet: " << name << endl;
        for (const auto& t : history) file << t.toString() << endl;
        file << endl;
    }
};

// --- Клас CreditCard успадковує Wallet, представляє кредитну карту ---
class CreditCard : public Card {
private:
    double creditLimit; // Кредитний ліміт

public:
    CreditCard(const string& n, double limit) : Card(n, 0.0), creditLimit(limit) {}

    // Перевизначений метод витрати грошей
    bool spend(double amount, const string& category, time_t t = time(nullptr)) override {
        if (balance + creditLimit < amount) {  // Перевірка ліміту кредиту
            cout << "Credit limit exceeded on " << name << endl;
            return false;
        }
        balance -= amount;
        history.push_back(Transaction(category, -amount, t));
        return true;
    }
};

// --- Клас FinanceManager управляє всіма гаманцями ---
class FinanceManager {
private:
    vector<Card*> wallets; // Список всіх гаманців

public:
    void addWallet(Card* w) { wallets.emplace_back(w); } // Додає гаманець

    // Вибір гаманця користувачем
    Card* selectWallet() {
        cout << "Select a wallet:\n";
        for (size_t i = 0; i < wallets.size(); ++i)
            cout << i + 1 << ". " << wallets[i]->getName() << " (Balance: " << wallets[i]->getBalance() << ")\n";
        int choice; cin >> choice;
        if (choice < 1 || choice >(int)wallets.size()) return nullptr;
        return wallets[choice - 1];
    }

    // Показати баланси всіх гаманців
    void showBalances() {
        cout << "--- Wallet Balances ---" << endl;
        for (auto w : wallets)
            cout << w->getName() << " : " << w->getBalance() << " USD" << endl;
    }

    // Фільтрування транзакцій за проміжок часу
    vector<Transaction> filterTransactions(time_t from, time_t to) {
        vector<Transaction> result;
        for (auto w : wallets) {
            for (auto& t : w->getHistory()) {
                if (t.getTime() >= from && t.getTime() <= to)
                    result.push_back(t);
            }
        }
        return result;
    }

    // ТОП-3 категорії витрат
    void topCategories(const vector<Transaction>& trans) {
        map<string, double> categoryTotals;
        for (auto& t : trans)
            if (t.getAmount() < 0)
                categoryTotals[t.getCategory()] += -t.getAmount();

        vector<pair<string, double>> vec(categoryTotals.begin(), categoryTotals.end());
        sort(vec.begin(), vec.end(), [](auto a, auto b) { return a.second > b.second; });

        cout << "--- TOP-3 Expense Categories ---" << endl;
        for (size_t i = 0; i < min(vec.size(), size_t(3)); ++i)
            cout << vec[i].first << " : " << vec[i].second << " USD" << endl;
    }

    // ТОП-3 витрат
    void topExpenses(const vector<Transaction>& trans) {
        vector<Transaction> expenses;
        for (auto& t : trans)
            if (t.getAmount() < 0) expenses.push_back(t);

        sort(expenses.begin(), expenses.end(), [](auto a, auto b) { return -a.getAmount() > -b.getAmount(); });

        cout << "--- TOP-3 Expenses ---" << endl;
        for (size_t i = 0; i < min(expenses.size(), size_t(3)); ++i)
            cout << expenses[i].toString() << endl;
    }

    // Збереження звіту у файл
    void saveReport(const string& filename, const vector<Transaction>& trans) {
        ofstream file(filename);
        file << "--- Finance Report ---" << endl;
        for (auto& t : trans) file << t.toString() << endl;
        file.close();
        cout << "Report saved to " << filename << endl;
    }
};

// --- Допоміжні функції для початку дня, тижня, місяця ---
time_t getStartOfDay() {
    time_t now = time(nullptr);
    tm* t = localtime(&now);
    t->tm_hour = 0; t->tm_min = 0; t->tm_sec = 0;
    return mktime(t);
}

time_t getStartOfWeek() {
    time_t now = time(nullptr);
    tm* t = localtime(&now);
    int wday = t->tm_wday;
    t->tm_hour = 0; t->tm_min = 0; t->tm_sec = 0;
    return mktime(t) - wday * 24 * 60 * 60;
}

time_t getStartOfMonth() {
    time_t now = time(nullptr);
    tm* t = localtime(&now);
    t->tm_mday = 1; t->tm_hour = 0; t->tm_min = 0; t->tm_sec = 0;
    return mktime(t);
}

// --- Меню для користувача ---
void showMenu() {
    cout << "\n--- Finance Manager ---\n";
    cout << "1. Show wallet balances\n";
    cout << "2. Add wallet\n";
    cout << "3. Deposit money\n";
    cout << "4. Spend money\n";
    cout << "5. Daily report\n";
    cout << "6. Weekly report\n";
    cout << "7. Monthly report\n";
    cout << "0. Exit\n";
    cout << "Choose an option: ";
}

// --- Головна функція ---
int main() {
    FinanceManager manager;
    manager.addWallet(new Card("Cash", 1000.0));       // Додаємо готівковий гаманець
    manager.addWallet(new CreditCard("Visa", 5000.0));   // Додаємо кредитну карту

    int choice;
    while (true) {
        showMenu();
        cin >> choice;

        if (choice == 0) break; // Вихід з програми

        switch (choice) {
        case 1: manager.showBalances(); break;

        case 2: {
            cout << "Wallet name: ";
            string name; cin >> ws; getline(cin, name);
            cout << "Type: 1-Cash 2-CreditCard: ";
            int type; cin >> type;
            if (type == 1) manager.addWallet(new Card(name));
            else {
                cout << "Credit limit: "; double limit; cin >> limit;
                manager.addWallet(new CreditCard(name, limit));
            }
            cout << "Wallet added.\n";
            break;
        }

        case 3: {
            Card* w = manager.selectWallet();
            if (!w) { cout << "Invalid selection.\n"; break; }
            cout << "Amount to deposit: "; double amt; cin >> amt;
            cout << "Category: "; string cat; cin >> ws; getline(cin, cat);
            w->deposit(amt, cat);
            cout << "Deposit successful.\n";
            break;
        }

        case 4: {
            Card* w = manager.selectWallet();
            if (!w) { cout << "Invalid selection.\n"; break; }
            cout << "Amount to spend: "; double amt; cin >> amt;
            cout << "Category: "; string cat; cin >> ws; getline(cin, cat);
            if (w->spend(amt, cat)) cout << "Expense recorded.\n";
            break;
        }

        case 5: {
            time_t now = time(nullptr);
            auto today = manager.filterTransactions(getStartOfDay(), now);
            cout << "\n--- Daily Report ---\n";
            for (auto& t : today) cout << t.toString() << endl;
            manager.topExpenses(today);
            manager.topCategories(today);
            manager.saveReport("daily_report.txt", today);
            break;
        }

        case 6: {
            time_t now = time(nullptr);
            auto week = manager.filterTransactions(getStartOfWeek(), now);
            cout << "\n--- Weekly Report ---\n";
            for (auto& t : week) cout << t.toString() << endl;
            manager.topExpenses(week);
            manager.topCategories(week);
            manager.saveReport("weekly_report.txt", week);
            break;
        }

        case 7: {
            time_t now = time(nullptr);
            auto month = manager.filterTransactions(getStartOfMonth(), now);
            cout << "\n--- Monthly Report ---\n";
            for (auto& t : month) cout << t.toString() << endl;
            manager.topExpenses(month);
            manager.topCategories(month);
            manager.saveReport("monthly_report.txt", month);
            break;
        }

        default:
            cout << "Invalid choice.\n";
        }
    }

    cout << "Goodbye!\n";
    return 0;
}