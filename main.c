#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define BOOKS "books.dat"
#define SALES "sales.dat"
#define N 50
#define LOW 5

struct Book {
    int id;
    char name[N];
    char author[N];
    float price;
    int quantity;
};

struct Sale {
    int billNo;
    int bookId;
    char bookName[N];
    int quantity;
    float price;
    float total;
    char date[30];
};

/* ---------- input helpers ---------- */
void readStr(const char *msg, char *s, int size)
{
    printf("%s", msg);
    if (!fgets(s, size, stdin)) {
        puts("\nInput closed.");
        exit(0);
    }
    if (!strchr(s, '\n')) {
        int c;
        while ((c = getchar()) != '\n' && c != EOF) {
        }
    }
    s[strcspn(s, "\n")] = 0;
}

double readNum(const char *msg)
{
    char s[100];
    char *e;
    double v;
    while (1) {
        readStr(msg, s, sizeof s);
        v = strtod(s, &e);
        if (e != s && *e == 0 && v >= 0.0 && v <= 1e8) {
            return v;
        }
        puts("Invalid input! Enter a valid positive number.");
    }
}

int readInt(const char *msg)
{
    char s[100];
    char *e;
    long v;
    while (1) {
        readStr(msg, s, sizeof s);
        if (s[0] == '\0') {
            puts("Invalid input! Enter a whole number.");
            continue;
        }
        v = strtol(s, &e, 10);
        if (*e == '\0' && v >= 0 && v <= INT_MAX) {
            return (int)v;
        }
        puts("Invalid input! Enter a valid whole number.");
    }
}

/* ---------- book helpers ---------- */
void printBook(struct Book b)
{
    printf("\nID: %d\nName: %s\nAuthor: %s\nPrice: %.2f\nQuantity: %d\n",
           b.id, b.name, b.author, b.price, b.quantity);
}

/* Finds a book by id and leaves fp at the start of its record */
int findBook(FILE *fp, int id, struct Book *b)
{
    rewind(fp);
    while (fread(b, sizeof *b, 1, fp) == 1) {
        if (b->id == id) {
            if (fseek(fp, -(long)sizeof *b, SEEK_CUR) == 0) {
                return 1;
            }
            return 0;
        }
    }
    return 0;
}

FILE *openFile(const char *name, const char *mode)
{
    FILE *fp = fopen(name, mode);
    if (!fp) {
        puts("\nNo records available!");
    }
    return fp;
}

void addBook(void)
{
    struct Book b, t;
    FILE *fp;

    b.id = readInt("Book ID: ");
    if (b.id <= 0) {
        puts("ID must be greater than zero!");
        return;
    }

    fp = fopen(BOOKS, "rb");
    if (fp) {
        if (findBook(fp, b.id, &t)) {
            puts("Book ID already exists!");
            fclose(fp);
            return;
        }
        fclose(fp);
    }

    readStr("Book name: ", b.name, N);
    readStr("Author: ", b.author, N);
    if (!b.name[0] || !b.author[0]) {
        puts("Name and author cannot be empty!");
        return;
    }

    b.price = (float)readNum("Price: ");
    b.quantity = readInt("Quantity: ");

    fp = fopen(BOOKS, "ab");
    if (fp && fwrite(&b, sizeof b, 1, fp) == 1) {
        puts("\nBook added successfully!");
    } else {
        puts("File error!");
    }
    if (fp) {
        fclose(fp);
    }
}

/* mode 0 = full details, 1 = stock table, 2 = low stock only */
void listBooks(int mode)
{
    struct Book b;
    int count = 0;
    long copies = 0;
    FILE *fp = openFile(BOOKS, "rb");
    if (!fp) {
        return;
    }

    if (mode == 1) {
        printf("\n%-6s %-25s %-8s %s\n", "ID", "Name", "Price", "Qty");
    }
    while (fread(&b, sizeof b, 1, fp) == 1) {
        if (mode == 2 && b.quantity > LOW) {
            continue;
        }
        if (mode == 1) {
            printf("%-6d %-25.25s %-8.2f %d\n", b.id, b.name, b.price, b.quantity);
        } else {
            printBook(b);
        }
        if (mode == 2) {
            puts("WARNING: Low stock!");
        }
        copies += b.quantity;
        count++;
    }

    if (!count) {
        puts("\nNo books found!");
    } else if (mode == 1) {
        printf("Titles: %d   Total copies: %ld\n", count, copies);
    }
    fclose(fp);
}

void searchById(void)
{
    struct Book b;
    FILE *fp = openFile(BOOKS, "rb");
    if (!fp) {
        return;
    }

    if (findBook(fp, readInt("Book ID: "), &b)) {
        printBook(b);
    } else {
        puts("\nBook not found!");
    }
    fclose(fp);
}

void lower(char *s)
{
    for (; *s; s++) {
        *s = (char)tolower((unsigned char)*s);
    }
}

void searchByName(void)
{
    struct Book b;
    char key[N];
    char name[N];
    int found = 0;
    FILE *fp = openFile(BOOKS, "rb");
    if (!fp) {
        return;
    }

    readStr("Book name: ", key, N);
    lower(key);

    while (fread(&b, sizeof b, 1, fp) == 1) {
        snprintf(name, sizeof name, "%s", b.name);
        lower(name);
        if (strstr(name, key)) {
            printBook(b);
            found = 1;
        }
    }

    if (!found) {
        puts("\nNo matching books!");
    }
    fclose(fp);
}

void updateBook(void)
{
    struct Book b;
    FILE *fp = openFile(BOOKS, "rb+");
    if (!fp) {
        return;
    }

    if (findBook(fp, readInt("Book ID to update: "), &b)) {
        printBook(b);
        b.price = (float)readNum("New price: ");
        b.quantity = readInt("New quantity: ");
        if (fwrite(&b, sizeof b, 1, fp) == 1) {
            puts("\nBook updated!");
        } else {
            puts("\nFailed to update book!");
        }
    } else {
        puts("\nBook not found!");
    }
    fclose(fp);
}

void deleteBook(void)
{
    struct Book b;
    int id;
    int found = 0;
    FILE *fp = openFile(BOOKS, "rb");
    FILE *tmp;
    if (!fp) {
        return;
    }

    id = readInt("Book ID to delete: ");
    tmp = fopen("temp.dat", "wb");
    if (!tmp) {
        fclose(fp);
        puts("File error!");
        return;
    }

    while (fread(&b, sizeof b, 1, fp) == 1) {
        if (b.id == id) {
            found = 1;
        } else if (fwrite(&b, sizeof b, 1, tmp) != 1) {
            fclose(fp);
            fclose(tmp);
            remove("temp.dat");
            puts("\nDelete failed while writing temporary file!");
            return;
        }
    }

    fclose(fp);
    fclose(tmp);

    if (found && remove(BOOKS) == 0 && rename("temp.dat", BOOKS) == 0) {
        puts("\nBook deleted!");
    } else {
        remove("temp.dat");
        puts(found ? "\nDelete failed!" : "\nBook not found!");
    }
}

void sellBook(void)
{
    struct Book b;
    struct Sale s;
    int qty;
    long pos;
    time_t now = time(NULL);
    struct tm *tm_info;
    FILE *sf;
    FILE *fp = openFile(BOOKS, "rb+");
    if (!fp) {
        return;
    }

    if (!findBook(fp, readInt("Book ID: "), &b)) {
        puts("\nBook not found!");
        fclose(fp);
        return;
    }

    printBook(b);
    qty = readInt("Quantity to sell: ");
    if (qty <= 0 || qty > b.quantity) {
        puts("\nInvalid quantity or insufficient stock!");
        fclose(fp);
        return;
    }

    sf = fopen(SALES, "ab");
    if (!sf) {
        puts("File error!");
        fclose(fp);
        return;
    }

    /* Seek explicitly to end so ftell accurately reflects existing records */
    if (fseek(sf, 0L, SEEK_END) != 0) {
        puts("File seek error!");
        fclose(sf);
        fclose(fp);
        return;
    }
    pos = ftell(sf);
    if (pos < 0) {
        pos = 0;
    }

    tm_info = localtime(&now);
    if (!tm_info) {
        snprintf(s.date, sizeof s.date, "Unknown date");
    } else {
        strftime(s.date, sizeof s.date, "%d-%m-%Y %H:%M:%S", tm_info);
    }

    s.billNo = 1001 + (int)(pos / (long)sizeof s);
    s.bookId = b.id;
    snprintf(s.bookName, sizeof s.bookName, "%s", b.name);
    s.quantity = qty;
    s.price = b.price;
    s.total = (float)qty * b.price;

    b.quantity -= qty;
    if (fwrite(&b, sizeof b, 1, fp) != 1 || fwrite(&s, sizeof s, 1, sf) != 1) {
        puts("\nSale failed! Check files.");
    } else {
        printf("\n===== BILL =====\nBill No: %d\nDate: %s\nBook: %s\nQty: %d x %.2f\nTotal: %.2f\n"
               "================\nSale successful!\n",
               s.billNo, s.date, s.bookName, s.quantity, s.price, s.total);
    }

    fclose(sf);
    fclose(fp);
}

void restockBook(void)
{
    struct Book b;
    int qty;
    FILE *fp = openFile(BOOKS, "rb+");
    if (!fp) {
        return;
    }

    if (findBook(fp, readInt("Book ID: "), &b)) {
        printf("Current quantity: %d\n", b.quantity);
        qty = readInt("Additional quantity: ");
        if (qty <= 0 || qty > INT_MAX - b.quantity) {
            puts("\nInvalid quantity!");
        } else {
            b.quantity += qty;
            if (fwrite(&b, sizeof b, 1, fp) == 1) {
                puts("\nStock updated!");
            } else {
                puts("\nFailed to update stock!");
            }
        }
    } else {
        puts("\nBook not found!");
    }
    fclose(fp);
}

/* mode 0 = full history, 1 = summary report */
void salesInfo(int report)
{
    struct Sale s;
    int count = 0;
    long books = 0;
    double revenue = 0.0;
    FILE *fp = openFile(SALES, "rb");
    if (!fp) {
        return;
    }

    while (fread(&s, sizeof s, 1, fp) == 1) {
        if (!report) {
            printf("\nBill: %d | %s\nBook: %d - %s\nQty: %d  Price: %.2f  Total: %.2f\n",
                   s.billNo, s.date, s.bookId, s.bookName, s.quantity, s.price, s.total);
        }
        books += s.quantity;
        revenue += (double)s.total;
        count++;
    }

    if (report) {
        printf("\nTransactions: %d\nBooks sold: %ld\nRevenue: %.2f\n", count, books, revenue);
    } else if (!count) {
        puts("No sales yet!");
    }
    fclose(fp);
}

int login(void)
{
    char u[30];
    char p[30];
    int i;
    for (i = 1; i <= 3; i++) {
        readStr("Username: ", u, sizeof u);
        readStr("Password: ", p, sizeof p);
        if (strcmp(u, "admin") == 0 && strcmp(p, "admin123") == 0) {
            return 1;
        }
        printf("Wrong login! Attempts left: %d\n", 3 - i);
    }
    return 0;
}

int main(void)
{
    int ch;
    puts("===== BOOKSHOP MANAGEMENT SYSTEM =====");
    if (!login()) {
        puts("Access denied!");
        return 0;
    }

    while (1) {
        printf("\n1.Add Book  2.Display All  3.Search by ID  4.Search by Name\n"
               "5.Update  6.Delete  7.Sell  8.Restock  9.Stock Table\n"
               "10.Low Stock  11.Sales History  12.Sales Report  13.Exit\n");
        ch = readInt("Choice: ");
        switch (ch) {
            case 1:
                addBook();
                break;
            case 2:
                listBooks(0);
                break;
            case 3:
                searchById();
                break;
            case 4:
                searchByName();
                break;
            case 5:
                updateBook();
                break;
            case 6:
                deleteBook();
                break;
            case 7:
                sellBook();
                break;
            case 8:
                restockBook();
                break;
            case 9:
                listBooks(1);
                break;
            case 10:
                listBooks(2);
                break;
            case 11:
                salesInfo(0);
                break;
            case 12:
                salesInfo(1);
                break;
            case 13:
                puts("Thank you!");
                return 0;
            default:
                puts("Invalid choice!");
        }
    }
}
