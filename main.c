#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

/* Constants */
#define BOOK_FILE "books.dat"
#define SALES_FILE "sales.dat"
#define ADMIN_FILE "admin.dat"

#define NAME_SIZE 50
#define LOW_STOCK_LIMIT 5

/* Structure for Book Details */
struct Book
{
    int id;
    char name[NAME_SIZE];
    char author[NAME_SIZE];
    float price;
    int quantity;
};

/* Structure for Sales Details */
struct Sale
{
    int billNo;
    int bookId;
    char bookName[NAME_SIZE];
    int quantity;
    float price;
    float total;
    char date[30];
};

/* Structure for Admin Details */
struct Admin
{
    char username[30];
    char password[30];
};

/* Function Declarations */
void initializeAdmin();
int adminLogin();

void addBook();
void displayBooks();
void viewStock();
void searchBookById();
void searchBookByName();
void updateBook();
void deleteBook();

void sellBook();
void restockBook();
void lowStockAlert();
void viewSalesHistory();
void salesReport();

int bookExists(int id);
int readInt(const char message[]);
float readFloat(const char message[]);
void readString(const char message[], char *str, int size);
void flushLine(const char *buffer);
void printBook(struct Book b);
void getCurrentDate(char *date);
int getNextBillNumber();

/* Main Function */
int main()
{
    int choice;

    initializeAdmin();

    printf("\n====================================\n");
    printf("      BOOKSHOP MANAGEMENT SYSTEM\n");
    printf("====================================\n");

    if (!adminLogin())
    {
        printf("\nAccess Denied!\n");
        return 0;
    }

    while (1)
    {
        printf("\n====================================\n");
        printf("       BOOKSHOP MAIN MENU\n");
        printf("====================================\n");

        printf("1. Add New Book\n");
        printf("2. Display All Books\n");
        printf("3. Search Book by ID\n");
        printf("4. Search Book by Name\n");
        printf("5. Update Book Details\n");
        printf("6. Delete Book\n");
        printf("7. Sell Book\n");
        printf("8. Restock Books\n");
        printf("9. View Stock Details\n");
        printf("10. Low Stock Alert\n");
        printf("11. View Sales History\n");
        printf("12. Sales Report\n");
        printf("13. Exit\n");

        printf("------------------------------------\n");

        choice = readInt("Enter your choice: ");

        if (feof(stdin))
        {
            printf("\nInput closed. Exiting.\n");
            return 0;
        }

        switch (choice)
        {
        case 1:
            addBook();
            break;

        case 2:
            displayBooks();
            break;

        case 3:
            searchBookById();
            break;

        case 4:
            searchBookByName();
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
            viewStock();
            break;

        case 10:
            lowStockAlert();
            break;

        case 11:
            viewSalesHistory();
            break;

        case 12:
            salesReport();
            break;

        case 13:
            printf("\nThank you for using Bookshop Management System!\n");
            return 0;

        default:
            printf("\nInvalid Choice! Try Again.\n");
        }
    }
}

/* Discard rest of the line if the buffer did not contain a newline */
void flushLine(const char *buffer)
{
    int ch;

    if (strchr(buffer, '\n') == NULL)
    {
        while ((ch = getchar()) != '\n' && ch != EOF)
            ;
    }
}

/* Read Integer Safely */
int readInt(const char message[])
{
    char input[100];
    char *end;
    long value;

    while (1)
    {
        printf("%s", message);

        if (fgets(input, sizeof(input), stdin) == NULL)
            return 0;

        flushLine(input);

        value = strtol(input, &end, 10);

        while (isspace((unsigned char)*end))
            end++;

        if (end != input && *end == '\0' &&
            value >= 0 && value <= 2147483647L)
        {
            return (int)value;
        }

        printf("Invalid input! Enter a valid positive number.\n");
    }
}

/* Read Float Safely */
float readFloat(const char message[])
{
    char input[100];
    char *end;
    float value;

    while (1)
    {
        printf("%s", message);

        if (fgets(input, sizeof(input), stdin) == NULL)
            return 0;

        flushLine(input);

        value = strtof(input, &end);

        while (isspace((unsigned char)*end))
            end++;

        if (end != input && *end == '\0' &&
            value >= 0 && value <= 100000000.0f)
        {
            return value;
        }

        printf("Invalid input! Enter a valid amount.\n");
    }
}

/* Read String */
void readString(const char message[], char *str, int size)
{
    printf("%s", message);

    if (fgets(str, size, stdin) == NULL)
    {
        str[0] = '\0';
        return;
    }

    flushLine(str);

    str[strcspn(str, "\n")] = '\0';
}

/* Initialize Admin Account */
void initializeAdmin()
{
    FILE *fp;
    struct Admin admin;

    fp = fopen(ADMIN_FILE, "rb");

    if (fp != NULL)
    {
        fclose(fp);
        return;
    }

    fp = fopen(ADMIN_FILE, "wb");

    if (fp == NULL)
    {
        printf("Unable to create admin file!\n");
        exit(1);
    }

    strcpy(admin.username, "admin");
    strcpy(admin.password, "admin123");

    fwrite(&admin, sizeof(admin), 1, fp);

    fclose(fp);
}

/* Admin Login */
int adminLogin()
{
    FILE *fp;
    struct Admin admin;

    char username[30];
    char password[30];

    int attempts;

    fp = fopen(ADMIN_FILE, "rb");

    if (fp == NULL)
    {
        printf("Admin file error!\n");
        return 0;
    }

    if (fread(&admin, sizeof(admin), 1, fp) != 1)
    {
        fclose(fp);
        printf("Invalid admin file!\n");
        return 0;
    }

    fclose(fp);

    printf("\n========== ADMIN LOGIN ==========\n");

    for (attempts = 1; attempts <= 3; attempts++)
    {
        readString("Username: ", username, sizeof(username));
        readString("Password: ", password, sizeof(password));

        if (strcmp(username, admin.username) == 0 &&
            strcmp(password, admin.password) == 0)
        {
            printf("\nLogin Successful!\n");
            return 1;
        }

        printf("\nIncorrect Username or Password!\n");
        printf("Attempts remaining: %d\n", 3 - attempts);

        if (feof(stdin))
            break;
    }

    return 0;
}

/* Check Duplicate Book ID */
int bookExists(int id)
{
    FILE *fp;
    struct Book b;

    fp = fopen(BOOK_FILE, "rb");

    if (fp == NULL)
        return 0;

    while (fread(&b, sizeof(b), 1, fp) == 1)
    {
        if (b.id == id)
        {
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}

/* Print Book Details */
void printBook(struct Book b)
{
    printf("\nBook ID   : %d", b.id);
    printf("\nBook Name : %s", b.name);
    printf("\nAuthor    : %s", b.author);
    printf("\nPrice     : %.2f", b.price);
    printf("\nQuantity  : %d\n", b.quantity);
}

/* Add New Book */
void addBook()
{
    FILE *fp;
    struct Book b;

    printf("\n========== ADD NEW BOOK ==========\n");

    b.id = readInt("Enter Book ID: ");

    if (b.id <= 0)
    {
        printf("Book ID must be greater than zero!\n");
        return;
    }

    if (bookExists(b.id))
    {
        printf("\nBook ID already exists!\n");
        return;
    }

    readString("Enter Book Name: ", b.name, NAME_SIZE);

    if (strlen(b.name) == 0)
    {
        printf("Book name cannot be empty!\n");
        return;
    }

    readString("Enter Author Name: ", b.author, NAME_SIZE);

    if (strlen(b.author) == 0)
    {
        printf("Author name cannot be empty!\n");
        return;
    }

    b.price = readFloat("Enter Book Price: ");
    b.quantity = readInt("Enter Quantity: ");

    fp = fopen(BOOK_FILE, "ab");

    if (fp == NULL)
    {
        printf("File Error!\n");
        return;
    }

    if (fwrite(&b, sizeof(b), 1, fp) != 1)
    {
        printf("Unable to save book!\n");
        fclose(fp);
        return;
    }

    fclose(fp);

    printf("\nBook Added Successfully!\n");
}

/* Display All Books */
void displayBooks()
{
    FILE *fp;
    struct Book b;
    int count = 0;

    fp = fopen(BOOK_FILE, "rb");

    if (fp == NULL)
    {
        printf("\nNo Books Available!\n");
        return;
    }

    printf("\n========== ALL BOOK DETAILS ==========\n");

    while (fread(&b, sizeof(b), 1, fp) == 1)
    {
        printBook(b);
        printf("----------------------------------\n");
        count++;
    }

    if (count == 0)
        printf("No Books Found!\n");
    else
        printf("\nTotal Book Records: %d\n", count);

    fclose(fp);
}

/* View Stock Details (compact table) */
void viewStock()
{
    FILE *fp;
    struct Book b;
    int count = 0;
    long totalCopies = 0;

    fp = fopen(BOOK_FILE, "rb");

    if (fp == NULL)
    {
        printf("\nNo Books Available!\n");
        return;
    }

    printf("\n========== STOCK DETAILS ==========\n");
    printf("%-6s %-25s %-8s %s\n", "ID", "Name", "Price", "Qty");
    printf("------------------------------------------------\n");

    while (fread(&b, sizeof(b), 1, fp) == 1)
    {
        printf("%-6d %-25.25s %-8.2f %d\n",
               b.id, b.name, b.price, b.quantity);
        totalCopies += b.quantity;
        count++;
    }

    if (count == 0)
        printf("No Books Found!\n");
    else
    {
        printf("------------------------------------------------\n");
        printf("Titles: %d   Total copies in stock: %ld\n",
               count, totalCopies);
    }

    fclose(fp);
}

/* Search Book by ID */
void searchBookById()
{
    FILE *fp;
    struct Book b;

    int id;
    int found = 0;

    fp = fopen(BOOK_FILE, "rb");

    if (fp == NULL)
    {
        printf("\nNo Books Available!\n");
        return;
    }

    id = readInt("\nEnter Book ID: ");

    while (fread(&b, sizeof(b), 1, fp) == 1)
    {
        if (b.id == id)
        {
            printf("\nBook Found!\n");
            printBook(b);
            found = 1;
            break;
        }
    }

    if (!found)
        printf("\nBook Not Found!\n");

    fclose(fp);
}

/* Search Book by Name */
void searchBookByName()
{
    FILE *fp;
    struct Book b;

    char name[NAME_SIZE];
    char bookName[NAME_SIZE];

    int i, j;
    int found = 0;

    fp = fopen(BOOK_FILE, "rb");

    if (fp == NULL)
    {
        printf("\nNo Books Available!\n");
        return;
    }

    readString("\nEnter Book Name: ", name, NAME_SIZE);

    for (i = 0; name[i]; i++)
        name[i] = (char)tolower((unsigned char)name[i]);

    while (fread(&b, sizeof(b), 1, fp) == 1)
    {
        strcpy(bookName, b.name);

        for (j = 0; bookName[j]; j++)
            bookName[j] = (char)tolower((unsigned char)bookName[j]);

        if (strstr(bookName, name) != NULL)
        {
            printBook(b);
            found = 1;
        }
    }

    if (!found)
        printf("\nNo Matching Books Found!\n");

    fclose(fp);
}

/* Update Book Details */
void updateBook()
{
    FILE *fp;
    struct Book b;

    int id;
    int found = 0;

    fp = fopen(BOOK_FILE, "rb+");

    if (fp == NULL)
    {
        printf("\nNo Books Available!\n");
        return;
    }

    id = readInt("\nEnter Book ID to Update: ");

    while (fread(&b, sizeof(b), 1, fp) == 1)
    {
        if (b.id == id)
        {
            printf("\nExisting Book Details:\n");
            printBook(b);

            b.price = readFloat("Enter New Price: ");
            b.quantity = readInt("Enter New Quantity: ");

            fseek(fp, -(long)sizeof(b), SEEK_CUR);

            if (fwrite(&b, sizeof(b), 1, fp) == 1)
                printf("\nBook Updated Successfully!\n");
            else
                printf("\nUpdate Failed!\n");

            found = 1;
            break;
        }
    }

    if (!found)
        printf("\nBook Not Found!\n");

    fclose(fp);
}

/* Delete Book */
void deleteBook()
{
    FILE *fp, *temp;

    struct Book b;

    int id;
    int found = 0;

    fp = fopen(BOOK_FILE, "rb");

    if (fp == NULL)
    {
        printf("\nNo Books Available!\n");
        return;
    }

    id = readInt("\nEnter Book ID to Delete: ");

    temp = fopen("temp.dat", "wb");

    if (temp == NULL)
    {
        fclose(fp);
        printf("Unable to create temporary file!\n");
        return;
    }

    while (fread(&b, sizeof(b), 1, fp) == 1)
    {
        if (b.id == id)
        {
            found = 1;
        }
        else
        {
            fwrite(&b, sizeof(b), 1, temp);
        }
    }

    fclose(fp);
    fclose(temp);

    if (found)
    {
        if (remove(BOOK_FILE) != 0 ||
            rename("temp.dat", BOOK_FILE) != 0)
        {
            printf("\nDelete operation failed!\n");
            return;
        }

        printf("\nBook Deleted Successfully!\n");
    }
    else
    {
        remove("temp.dat");
        printf("\nBook Not Found!\n");
    }
}

/* Generate Current Date */
void getCurrentDate(char *date)
{
    time_t now = time(NULL);
    struct tm *t = localtime(&now);

    if (t == NULL)
    {
        strcpy(date, "Date unavailable");
        return;
    }

    strftime(date, 30, "%d-%m-%Y %H:%M:%S", t);
}

/* Generate Next Bill Number */
int getNextBillNumber()
{
    FILE *fp;
    struct Sale s;

    int max = 1000;

    fp = fopen(SALES_FILE, "rb");

    if (fp == NULL)
        return max + 1;

    while (fread(&s, sizeof(s), 1, fp) == 1)
    {
        if (s.billNo > max)
            max = s.billNo;
    }

    fclose(fp);

    return max + 1;
}

/* Sell Book and Generate Bill */
void sellBook()
{
    FILE *fp;
    FILE *sf;

    struct Book b;
    struct Sale s;

    int id;
    int qty;
    int found = 0;

    fp = fopen(BOOK_FILE, "rb+");

    if (fp == NULL)
    {
        printf("\nNo Books Available!\n");
        return;
    }

    id = readInt("\nEnter Book ID: ");

    while (fread(&b, sizeof(b), 1, fp) == 1)
    {
        if (b.id == id)
        {
            found = 1;

            printBook(b);

            qty = readInt("\nEnter Quantity to Sell: ");

            if (qty <= 0)
            {
                printf("\nInvalid Quantity!\n");
                break;
            }

            if (qty > b.quantity)
            {
                printf("\nInsufficient Stock!\n");
                break;
            }

            /* Prepare sale record */
            s.billNo = getNextBillNumber();
            s.bookId = b.id;

            strcpy(s.bookName, b.name);

            s.quantity = qty;
            s.price = b.price;
            s.total = qty * b.price;

            getCurrentDate(s.date);

            /* Step 1: update stock */
            b.quantity -= qty;

            fseek(fp, -(long)sizeof(b), SEEK_CUR);

            if (fwrite(&b, sizeof(b), 1, fp) != 1)
            {
                printf("\nStock update failed!\n");
                break;
            }

            fflush(fp);

            /* Step 2: save sale; roll back stock if this fails */
            sf = fopen(SALES_FILE, "ab");

            if (sf == NULL || fwrite(&s, sizeof(s), 1, sf) != 1)
            {
                printf("\nUnable to save sale! Restoring stock...\n");

                if (sf != NULL)
                    fclose(sf);

                b.quantity += qty;
                fseek(fp, -(long)sizeof(b), SEEK_CUR);
                fwrite(&b, sizeof(b), 1, fp);
                break;
            }

            fclose(sf);

            printf("\n========== BILL DETAILS ==========\n");
            printf("Bill Number : %d\n", s.billNo);
            printf("Date        : %s\n", s.date);
            printf("Book Name   : %s\n", s.bookName);
            printf("Book ID     : %d\n", s.bookId);
            printf("Quantity    : %d\n", s.quantity);
            printf("Price       : %.2f\n", s.price);
            printf("----------------------------------\n");
            printf("Total Amount: %.2f\n", s.total);
            printf("==================================\n");
            printf("\nSale Successful!\n");

            break;
        }
    }

    if (!found)
        printf("\nBook Not Found!\n");

    fclose(fp);
}

/* Restock Books */
void restockBook()
{
    FILE *fp;
    struct Book b;

    int id, qty;
    int found = 0;

    fp = fopen(BOOK_FILE, "rb+");

    if (fp == NULL)
    {
        printf("\nNo Books Available!\n");
        return;
    }

    id = readInt("\nEnter Book ID: ");

    while (fread(&b, sizeof(b), 1, fp) == 1)
    {
        if (b.id == id)
        {
            found = 1;

            printf("\nCurrent Quantity: %d\n", b.quantity);

            qty = readInt("Enter Additional Quantity: ");

            if (qty <= 0)
            {
                printf("\nInvalid Quantity!\n");
                break;
            }

            if (qty > 2147483647 - b.quantity)
            {
                printf("\nQuantity exceeds allowed limit!\n");
                break;
            }

            b.quantity += qty;

            fseek(fp, -(long)sizeof(b), SEEK_CUR);

            if (fwrite(&b, sizeof(b), 1, fp) == 1)
                printf("\nStock Updated Successfully!\n");
            else
                printf("\nStock Update Failed!\n");

            break;
        }
    }

    if (!found)
        printf("\nBook Not Found!\n");

    fclose(fp);
}

/* Low Stock Alert */
void lowStockAlert()
{
    FILE *fp;
    struct Book b;

    int found = 0;

    fp = fopen(BOOK_FILE, "rb");

    if (fp == NULL)
    {
        printf("\nNo Books Available!\n");
        return;
    }

    printf("\n========== LOW STOCK BOOKS ==========\n");
    printf("Low stock limit: %d copies\n", LOW_STOCK_LIMIT);

    while (fread(&b, sizeof(b), 1, fp) == 1)
    {
        if (b.quantity <= LOW_STOCK_LIMIT)
        {
            printBook(b);
            printf("WARNING: Low Stock!\n");
            found = 1;
        }
    }

    if (!found)
        printf("\nAll books have sufficient stock!\n");

    fclose(fp);
}

/* View Sales History */
void viewSalesHistory()
{
    FILE *fp;
    struct Sale s;

    int found = 0;

    fp = fopen(SALES_FILE, "rb");

    if (fp == NULL)
    {
        printf("\nNo Sales History Available!\n");
        return;
    }

    printf("\n========== SALES HISTORY ==========\n");

    while (fread(&s, sizeof(s), 1, fp) == 1)
    {
        printf("\nBill Number : %d", s.billNo);
        printf("\nDate        : %s", s.date);
        printf("\nBook ID     : %d", s.bookId);
        printf("\nBook Name   : %s", s.bookName);
        printf("\nQuantity    : %d", s.quantity);
        printf("\nPrice       : %.2f", s.price);
        printf("\nTotal       : %.2f\n", s.total);

        printf("----------------------------------\n");

        found = 1;
    }

    if (!found)
        printf("No Sales Records Found!\n");

    fclose(fp);
}

/* Sales Report */
void salesReport()
{
    FILE *fp;
    struct Sale s;

    int totalBooksSold = 0;
    int totalTransactions = 0;

    double totalRevenue = 0;

    fp = fopen(SALES_FILE, "rb");

    if (fp == NULL)
    {
        printf("\nNo Sales Data Available!\n");
        return;
    }

    while (fread(&s, sizeof(s), 1, fp) == 1)
    {
        totalBooksSold += s.quantity;
        totalRevenue += s.total;
        totalTransactions++;
    }

    fclose(fp);

    printf("\n========== SALES REPORT ==========\n");

    printf("\nTotal Transactions : %d", totalTransactions);
    printf("\nTotal Books Sold   : %d", totalBooksSold);
    printf("\nTotal Revenue      : %.2f", totalRevenue);

    printf("\n==================================\n");
}