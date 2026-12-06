/* Title : Library Book Inventory System
//“Create a Book Inventory System for a Library using C++”
//Assignment Instructions:
//Develop a C++ application that:
//Lets the user:*/
//Add a new book (Title, Author, ISBN, Quantity)
//View all books
//Search for a book by title or ISBN
//Delete a book entry
//Store book records in an array or file.
//Use a class Book to model book data.
//Extra Challenge:
//Add the option to update book quantity after lending. */


#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

// ---------- Helper functions ----------
string toLower(string s) {
    transform(s.begin(), s.end(), s.begin(),
              [](unsigned char c) { return tolower(c); });
    return s;
}

string readLine(const string &prompt) {
    string input;
    do {
        cout << prompt;
        getline(cin, input);
        if (input.empty()) cout << "  Input cannot be empty.\n";
    } while (input.empty());
    // '|' is used as the file delimiter, so replace it
    replace(input.begin(), input.end(), '|', '/');
    return input;
}

int readInt(const string &prompt, int minValue) {
    int value;
    while (true) {
        cout << prompt;
        if (cin >> value && value >= minValue) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return value;
        }
        cout << "  Please enter a whole number >= " << minValue << ".\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

// ---------- Book class ----------
class Book {
private:
    string title;
    string author;
    string isbn;
    int quantity;

public:
    Book() : quantity(0) {}
    Book(string t, string a, string i, int q)
        : title(t), author(a), isbn(i), quantity(q) {}

    string getTitle() const { return title; }
    string getAuthor() const { return author; }
    string getIsbn() const { return isbn; }
    int getQuantity() const { return quantity; }
    void setQuantity(int q) { quantity = q; }

    void display() const {
        cout << left << setw(30) << title.substr(0, 28)
             << setw(22) << author.substr(0, 20)
             << setw(16) << isbn
             << right << setw(5) << quantity << "\n";
    }

    string toFileLine() const {
        return title + "|" + author + "|" + isbn + "|" + to_string(quantity);
    }

    static bool fromFileLine(const string &line, Book &out) {
        stringstream ss(line);
        string t, a, i, q;
        if (!getline(ss, t, '|') || !getline(ss, a, '|') ||
            !getline(ss, i, '|') || !getline(ss, q))
            return false;
        try {
            out = Book(t, a, i, stoi(q));
        } catch (...) {
            return false;
        }
        return true;
    }
};

// ---------- Library class ----------
class Library {
private:
    vector<Book> books;
    string filename;

    int findByIsbn(const string &isbn) const {
        for (size_t i = 0; i < books.size(); i++)
            if (books[i].getIsbn() == isbn) return (int)i;
        return -1;
    }

    static void printHeader() {
        cout << left << setw(30) << "Title" << setw(22) << "Author"
             << setw(16) << "ISBN" << right << setw(5) << "Qty" << "\n";
        cout << string(73, '-') << "\n";
    }

public:
    Library(const string &file) : filename(file) { load(); }

    void load() {
        ifstream in(filename);
        if (!in) return;  // no file yet
        string line;
        while (getline(in, line)) {
            Book b;
            if (Book::fromFileLine(line, b)) books.push_back(b);
        }
    }

    void save() const {
        ofstream out(filename);
        for (const Book &b : books) out << b.toFileLine() << "\n";
    }

    void addBook() {
        string title = readLine("Title    : ");
        string author = readLine("Author   : ");
        string isbn = readLine("ISBN     : ");

        int idx = findByIsbn(isbn);
        if (idx != -1) {
            cout << "A book with this ISBN already exists ("
                 << books[idx].getTitle() << ").\n";
            int extra = readInt("Add how many more copies? (0 to cancel): ", 0);
            books[idx].setQuantity(books[idx].getQuantity() + extra);
            save();
            if (extra > 0) cout << "Quantity updated.\n";
            return;
        }

        int qty = readInt("Quantity : ", 0);
        books.push_back(Book(title, author, isbn, qty));
        save();
        cout << "Book added successfully.\n";
    }

    void viewAll() const {
        if (books.empty()) {
            cout << "No books in the library.\n";
            return;
        }
        printHeader();
        for (const Book &b : books) b.display();
        cout << "Total titles: " << books.size() << "\n";
    }

    void searchBook() const {
        cout << "Search by: 1) Title  2) ISBN\n";
        int choice = readInt("Choice: ", 1);
        string key = readLine("Enter search text: ");
        string keyLower = toLower(key);

        vector<const Book *> found;
        for (const Book &b : books) {
            if (choice == 1 && toLower(b.getTitle()).find(keyLower) != string::npos)
                found.push_back(&b);
            else if (choice != 1 && b.getIsbn() == key)
                found.push_back(&b);
        }

        if (found.empty()) {
            cout << "No matching book found.\n";
            return;
        }
        printHeader();
        for (const Book *b : found) b->display();
    }

    void deleteBook() {
        string isbn = readLine("Enter ISBN of the book to delete: ");
        int idx = findByIsbn(isbn);
        if (idx == -1) {
            cout << "Book not found.\n";
            return;
        }
        cout << "Delete \"" << books[idx].getTitle() << "\"? (y/n): ";
        char c;
        cin >> c;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        if (tolower(c) == 'y') {
            books.erase(books.begin() + idx);
            save();
            cout << "Book deleted.\n";
        } else {
            cout << "Cancelled.\n";
        }
    }

    // Extra challenge: update quantity after lending / returning
    void lendBook() {
        string isbn = readLine("Enter ISBN of the book to lend: ");
        int idx = findByIsbn(isbn);
        if (idx == -1) {
            cout << "Book not found.\n";
            return;
        }
        cout << "\"" << books[idx].getTitle() << "\" - available: "
             << books[idx].getQuantity() << "\n";
        if (books[idx].getQuantity() == 0) {
            cout << "No copies available to lend.\n";
            return;
        }
        int n = readInt("Copies to lend: ", 1);
        if (n > books[idx].getQuantity()) {
            cout << "Not enough copies available.\n";
            return;
        }
        books[idx].setQuantity(books[idx].getQuantity() - n);
        save();
        cout << "Lent " << n << " copy(ies). Remaining: "
             << books[idx].getQuantity() << "\n";
    }

    void returnBook() {
        string isbn = readLine("Enter ISBN of the returned book: ");
        int idx = findByIsbn(isbn);
        if (idx == -1) {
            cout << "Book not found.\n";
            return;
        }
        int n = readInt("Copies returned: ", 1);
        books[idx].setQuantity(books[idx].getQuantity() + n);
        save();
        cout << "Returned. Now available: " << books[idx].getQuantity() << "\n";
    }
};

// ---------- Main ----------
int main() {
    Library library("books.txt");
    int choice;

    do {
        cout << "\n===== Library Book Inventory =====\n"
             << "1. Add a new book\n"
             << "2. View all books\n"
             << "3. Search a book (title / ISBN)\n"
             << "4. Delete a book\n"
             << "5. Lend a book (reduce quantity)\n"
             << "6. Return a book (increase quantity)\n"
             << "0. Exit\n";
        choice = readInt("Enter your choice: ", 0);
        cout << "\n";

        switch (choice) {
            case 1: library.addBook(); break;
            case 2: library.viewAll(); break;
            case 3: library.searchBook(); break;
            case 4: library.deleteBook(); break;
            case 5: library.lendBook(); break;
            case 6: library.returnBook(); break;
            case 0: cout << "Goodbye!\n"; break;
            default: cout << "Invalid choice. Try again.\n";
        }
    } while (choice != 0);

    return 0;
}


