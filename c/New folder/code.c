/******************************************************************************
 * Project Title: Zippo E-commerce Order Processing System
 * Description:   Advanced console e-commerce simulation using Hash Tables,
 * Linked Lists, Queues, File I/O, and advanced C string manipulation.
 * Features:      Clean Reset Mode, Cross-Platform File Auto-Creation,
 * Advanced Catalog, Cart, Rating System, Admin Analytics, Integer Prices,
 * Persistent File Loading & Saving, Customer Data Management, Refund System,
 * Admin Order Cancellation, Customer Order Cancellation, Memory Optimized.
 * Language:      C
 ******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* Cross-Platform Directory Creation Headers */
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/types.h>
#include <sys/stat.h>
#endif

/* ========================================================================= *
 * CONFIGURATION & CONSTANTS                                                 *
 * ========================================================================= */

#define TABLE_SIZE 20
#define NAME_LEN 60
#define DESC_LEN 200
#define LINE_WIDTH 120
#define ADMIN_PASS "admin123"
#define MAX_ADDRS 3

int RESET_MODE = 0;

/* ========================================================================= *
 * ANSI COLOR & STYLE CODES                                                  *
 * ========================================================================= */

#define RESET "\033[0m"
#define BOLD "\033[1m"
#define DIM "\033[2m"

#define FG_RED "\033[31m"
#define FG_GREEN "\033[32m"
#define FG_YELLOW "\033[33m"
#define FG_BLUE "\033[34m"
#define FG_MAGENTA "\033[35m"
#define FG_CYAN "\033[36m"
#define FG_WHITE "\033[37m"

#define FG_BRED "\033[91m"
#define FG_BGREEN "\033[92m"
#define FG_BYELLOW "\033[93m"
#define FG_BBLUE "\033[94m"
#define FG_BCYAN "\033[96m"
#define FG_BWHITE "\033[97m"

#define BG_BLUE "\033[44m"
#define BG_GREEN "\033[42m"
#define BG_RED "\033[41m"
#define BG_DARK "\033[40m"

/* ========================================================================= *
 * DATA STRUCTURES                                                           *
 * ========================================================================= */

struct Product
{
    int id;
    char name[NAME_LEN];
    char description[DESC_LEN];
    int price;
    int stock;
    int discountPercent;
    float totalRating;
    int ratingCount;
    int soldCount;
};

struct HashNode
{
    struct Product product;
    struct HashNode *next;
};

struct HashNode *catalog[TABLE_SIZE];

struct UserNode
{
    char username[50];
    char password[50];
    char mobile[20];
    char addresses[MAX_ADDRS][100];
    int addressCount;
    struct UserNode *next;
};

struct UserNode *usersHead = NULL;
char currentUser[50] = "";

struct CartNode
{
    int productID;
    char productName[NAME_LEN];
    int quantity;
    int price;
    struct CartNode *next;
};

struct CartNode *cartHead = NULL;
struct CartNode *wishlistHead = NULL;

struct Order
{
    int orderID;
    char username[50];
    struct CartNode *items;
    int subtotal;
    int discount;
    int total;
    char paymentMethod[30];
    char status[30];
    char deliveryPhone[20];
    char deliveryAddress[100];
    char refundReason[200];
    char cancelReason[200];
    struct Order *next;
    struct Order *historyNext;
};

struct Order *queueFront = NULL;
struct Order *queueRear = NULL;
struct Order *orderHistoryHead = NULL;

int nextOrderID = 1001;

/* ========================================================================= *
 * FUNCTION PROTOTYPES                                                       *
 * ========================================================================= */
void ensureDataFolderExists();
void ensureFileExists(const char *filepath);
void saveData();
void loadData();
void freeAllMemory();
void *safeMalloc(size_t size);

int hashFunction(int id);
void insertProduct(int id, const char *name, int price, int stock, int discount, const char *desc);

struct Product *searchProduct(int id);
struct UserNode *findUser(const char *username);
void displayProducts();
void emptyCart();
void displayCart();
void printCatalogHeader();
void printSingleProduct(struct Product *p);
void viewProductDetails();
void printProductDetails(struct Product *p);
void promptCatalogDetails();
void requestRefund();
void showProfileEditInfo();
void adminUpdateCustomerData();
void processRefundRequests();
void cancelOrderByAdmin();
void displayActiveQueue();
void customerCancelOrder();

/* ========================================================================= *
 * MEMORY OPTIMIZATION UTILITIES                                             *
 * ========================================================================= */

void *safeMalloc(size_t size)
{
    void *ptr = malloc(size);
    if (ptr == NULL)
    {
        printf("\n\033[31m[CRITICAL ERROR] Memory allocation failed. System out of memory.\033[0m\n");
        exit(1);
    }
    return ptr;
}

void freeAllMemory()
{
    struct UserNode *u = usersHead;
    while (u != NULL)
    {
        struct UserNode *temp = u;
        u = u->next;
        free(temp);
    }

    for (int i = 0; i < TABLE_SIZE; i++)
    {
        struct HashNode *curr = catalog[i];
        while (curr != NULL)
        {
            struct HashNode *temp = curr;
            curr = curr->next;
            free(temp);
        }
    }

    struct Order *o = orderHistoryHead;
    while (o != NULL)
    {
        struct CartNode *item = o->items;
        while (item != NULL)
        {
            struct CartNode *tempItem = item;
            item = item->next;
            free(tempItem);
        }
        struct Order *tempOrder = o;
        o = o->historyNext;
        free(tempOrder);
    }

    struct CartNode *c = cartHead;
    while (c != NULL)
    {
        struct CartNode *tempC = c;
        c = c->next;
        free(tempC);
    }

    struct CartNode *w = wishlistHead;
    while (w != NULL)
    {
        struct CartNode *tempW = w;
        w = w->next;
        free(tempW);
    }
}

/* ========================================================================= *
 * DISPLAY HELPER FUNCTIONS                                                  *
 * ========================================================================= */

void printCentered(const char *text, const char *color)
{
    int rawLen = 0;
    int inAnsi = 0;
    for (int i = 0; text[i] != '\0'; i++)
    {
        if (text[i] == '\033')
            inAnsi = 1;
        if (!inAnsi)
            rawLen++;
        if (inAnsi && text[i] == 'm')
            inAnsi = 0;
    }
    int padding = (LINE_WIDTH - rawLen) / 2;
    if (padding < 0)
        padding = 0;
    for (int i = 0; i < padding; i++)
        printf(" ");
    printf("%s%s%s%s\n", BOLD, color, text, RESET);
}

void printSuccess(const char *msg)
{
    printf("\n  " FG_BGREEN "[SUCCESS]" RESET " " BOLD "%s" RESET "\n", msg);
}

void printError(const char *msg)
{
    printf("\n  " FG_BRED "[ERROR]" RESET " " BOLD FG_RED "%s" RESET "\n", msg);
}

void printInfo(const char *msg)
{
    printf("  " FG_BCYAN "[INFO]" RESET " %s\n", msg);
}

void printBanner()
{
    printf("\n");
    printCentered("===================================================================================================", FG_BYELLOW);
    printCentered("ZIPPO.COM", FG_BYELLOW);
    printCentered("E-Commerce Order Processing System", FG_BWHITE);
    printCentered("===================================================================================================", FG_BYELLOW);
    printf("\n");
}

void printSectionHeader(const char *title)
{
    printf("\n  " BOLD FG_BYELLOW "--- %s ---" RESET "\n\n", title);
}

void pauseToContinue()
{
    printf("\n  " DIM "Press ENTER to continue..." RESET);
    char buf[10];
    fgets(buf, sizeof(buf), stdin);
}

/* ========================================================================= *
 * INPUT HANDLING UTILITIES                                                  *
 * ========================================================================= */

void trimSpaces(char *str)
{
    int i = 0, j = 0;
    while (isspace((unsigned char)str[i]))
        i++;
    while (str[i] != '\0')
        str[j++] = str[i++];
    str[j] = '\0';
    while (j > 0 && isspace((unsigned char)str[j - 1]))
    {
        j--;
        str[j] = '\0';
    }
}

void sanitizeString(char *str)
{
    for (int i = 0; str[i] != '\0'; i++)
    {
        if (str[i] == '|')
            str[i] = '-';
        if (str[i] == '\n' || str[i] == '\r')
            str[i] = ' ';
    }
}

int isValidUsername(const char *str)
{
    int len = strlen(str);
    if (len == 0)
        return 0;
    for (int i = 0; i < len; i++)
    {
        if (str[i] == ' ')
            return 0;
        if (!isalnum((unsigned char)str[i]) && str[i] != '_')
            return 0;
    }
    return 1;
}

void toLowerCase(char *str)
{
    for (int i = 0; str[i]; i++)
    {
        str[i] = tolower(str[i]);
    }
}

/* Safe buffer flush to prevent inputs from spilling over */
static void flushInputBuffer(const char *buffer)
{
    if (strchr(buffer, '\n') == NULL)
    {
        int c;
        while ((c = getchar()) != '\n' && c != EOF)
            ;
    }
}

int readInt(const char *prompt)
{
    int val;
    char buf[128];
    while (1)
    {
        printf(FG_BWHITE "  %s" RESET, prompt);
        if (fgets(buf, sizeof(buf), stdin) != NULL)
        {
            flushInputBuffer(buf);
            if (sscanf(buf, "%d", &val) == 1)
                return val;
        }
        else
        {
            clearerr(stdin);
        }
    }
}

void readString(const char *prompt, char *dest, int maxLen)
{
    printf(FG_BWHITE "  %s" RESET, prompt);
    if (fgets(dest, maxLen, stdin) != NULL)
    {
        flushInputBuffer(dest);
        dest[strcspn(dest, "\r\n")] = '\0';
        trimSpaces(dest);
        sanitizeString(dest);
    }
    else
    {
        dest[0] = '\0';
        clearerr(stdin);
    }
}

void parseLine(char *line, char *tokens[], int maxTokens)
{
    int count = 0;
    char *start = line;
    char *p = line;
    for (int i = 0; i < maxTokens; i++)
        tokens[i] = (char *)"";
    while (*p != '\0' && count < maxTokens)
    {
        if (*p == '|')
        {
            *p = '\0';
            tokens[count++] = start;
            start = p + 1;
        }
        p++;
    }
    if (count < maxTokens)
        tokens[count++] = start;
}

/* ========================================================================= *
 * CROSS-PLATFORM FILE SYSTEM                                                *
 * ========================================================================= */

void ensureDataFolderExists()
{
#ifdef _WIN32
    _mkdir("data");
#else
    mkdir("data", 0777);
#endif
}

void ensureFileExists(const char *filepath)
{
    FILE *f = fopen(filepath, "a");
    if (f)
    {
        fclose(f);
    }
}

/* ========================================================================= *
 * FILE SYSTEM (Save & Load Data)                                            *
 * ========================================================================= */

void loadData()
{
    if (RESET_MODE == 1)
        return;

    FILE *f;
    char line[2048];
    char *tokens[15];

    f = fopen("data/users.txt", "r");
    if (f)
    {
        while (fgets(line, sizeof(line), f))
        {
            line[strcspn(line, "\r\n")] = '\0';
            if (strlen(line) < 3)
                continue;
            parseLine(line, tokens, 10);

            struct UserNode *newNode = (struct UserNode *)safeMalloc(sizeof(struct UserNode));
            strncpy(newNode->username, tokens[0], sizeof(newNode->username) - 1);
            newNode->username[sizeof(newNode->username) - 1] = '\0';
            strncpy(newNode->password, tokens[1], sizeof(newNode->password) - 1);
            newNode->password[sizeof(newNode->password) - 1] = '\0';
            strncpy(newNode->mobile, tokens[2], sizeof(newNode->mobile) - 1);
            newNode->mobile[sizeof(newNode->mobile) - 1] = '\0';
            newNode->addressCount = atoi(tokens[3]);
            for (int i = 0; i < newNode->addressCount && i < MAX_ADDRS; i++)
            {
                strncpy(newNode->addresses[i], tokens[4 + i], 99);
                newNode->addresses[i][99] = '\0';
            }
            newNode->next = usersHead;
            usersHead = newNode;
        }
        fclose(f);
    }

    f = fopen("data/products.txt", "r");
    if (f)
    {
        for (int i = 0; i < TABLE_SIZE; i++)
            catalog[i] = NULL;
        while (fgets(line, sizeof(line), f))
        {
            line[strcspn(line, "\r\n")] = '\0';
            if (strlen(line) < 5)
                continue;
            parseLine(line, tokens, 10);

            struct Product p;
            p.id = atoi(tokens[0]);
            strncpy(p.name, tokens[1], NAME_LEN - 1);
            p.name[NAME_LEN - 1] = '\0';
            p.price = atoi(tokens[2]);
            p.stock = atoi(tokens[3]);
            p.discountPercent = atoi(tokens[4]);
            p.totalRating = atof(tokens[5]);
            p.ratingCount = atoi(tokens[6]);
            p.soldCount = atoi(tokens[7]);
            strncpy(p.description, tokens[8], DESC_LEN - 1);
            p.description[DESC_LEN - 1] = '\0';

            int index = hashFunction(p.id);
            struct HashNode *newNode = (struct HashNode *)safeMalloc(sizeof(struct HashNode));
            newNode->product = p;
            newNode->next = catalog[index];
            catalog[index] = newNode;
        }
        fclose(f);
    }

    f = fopen("data/orders.txt", "r");
    if (f)
    {
        struct Order *currOrder = NULL;
        while (fgets(line, sizeof(line), f))
        {
            line[strcspn(line, "\r\n")] = '\0';
            if (strncmp(line, "ORDER|", 6) == 0)
            {
                parseLine(line, tokens, 13);
                struct Order *newOrder = (struct Order *)safeMalloc(sizeof(struct Order));
                newOrder->orderID = atoi(tokens[1]);
                if (newOrder->orderID >= nextOrderID)
                    nextOrderID = newOrder->orderID + 1;
                strncpy(newOrder->username, tokens[2], 49);
                newOrder->username[49] = '\0';
                newOrder->subtotal = atoi(tokens[3]);
                newOrder->discount = atoi(tokens[4]);
                newOrder->total = atoi(tokens[5]);
                strncpy(newOrder->paymentMethod, tokens[6], 29);
                newOrder->paymentMethod[29] = '\0';
                strncpy(newOrder->status, tokens[7], 29);
                newOrder->status[29] = '\0';
                strncpy(newOrder->deliveryPhone, tokens[8], 19);
                newOrder->deliveryPhone[19] = '\0';
                strncpy(newOrder->deliveryAddress, tokens[9], 99);
                newOrder->deliveryAddress[99] = '\0';

                if (strlen(tokens[10]) > 0)
                {
                    strncpy(newOrder->refundReason, tokens[10], 199);
                    newOrder->refundReason[199] = '\0';
                }
                else
                {
                    strcpy(newOrder->refundReason, "N/A");
                }

                if (strlen(tokens[11]) > 0)
                {
                    strncpy(newOrder->cancelReason, tokens[11], 199);
                    newOrder->cancelReason[199] = '\0';
                }
                else
                {
                    strcpy(newOrder->cancelReason, "N/A");
                }

                newOrder->items = NULL;
                newOrder->next = NULL;
                newOrder->historyNext = NULL;

                if (orderHistoryHead == NULL)
                    orderHistoryHead = newOrder;
                else
                {
                    struct Order *temp = orderHistoryHead;
                    while (temp->historyNext != NULL)
                        temp = temp->historyNext;
                    temp->historyNext = newOrder;
                }

                if (strcmp(newOrder->status, "Delivered") != 0 && strcmp(newOrder->status, "Refund Requested") != 0 &&
                    strcmp(newOrder->status, "Refunded") != 0 && strcmp(newOrder->status, "Cancelled") != 0)
                {
                    if (queueRear == NULL)
                        queueFront = queueRear = newOrder;
                    else
                    {
                        queueRear->next = newOrder;
                        queueRear = newOrder;
                    }
                }
                currOrder = newOrder;
            }
            else if (strncmp(line, "ITEM|", 5) == 0 && currOrder != NULL)
            {
                parseLine(line, tokens, 6);
                struct CartNode *item = (struct CartNode *)safeMalloc(sizeof(struct CartNode));
                item->productID = atoi(tokens[1]);
                strncpy(item->productName, tokens[2], NAME_LEN - 1);
                item->productName[NAME_LEN - 1] = '\0';
                item->quantity = atoi(tokens[3]);
                item->price = atoi(tokens[4]);
                item->next = NULL;

                if (currOrder->items == NULL)
                    currOrder->items = item;
                else
                {
                    struct CartNode *temp = currOrder->items;
                    while (temp->next != NULL)
                        temp = temp->next;
                    temp->next = item;
                }
            }
        }
        fclose(f);
    }
}

void saveData()
{
    ensureDataFolderExists();
    ensureFileExists("data/users.txt");
    ensureFileExists("data/products.txt");
    ensureFileExists("data/orders.txt");

    FILE *f;

    f = fopen("data/users.txt", "w");
    if (f)
    {
        struct UserNode *u = usersHead;
        while (u)
        {
            fprintf(f, "%s|%s|%s|%d", u->username, u->password, u->mobile, u->addressCount);
            for (int i = 0; i < u->addressCount; i++)
                fprintf(f, "|%s", u->addresses[i]);
            fprintf(f, "\n");
            u = u->next;
        }
        fclose(f);
    }

    f = fopen("data/products.txt", "w");
    if (f)
    {
        for (int i = 0; i < TABLE_SIZE; i++)
        {
            struct HashNode *curr = catalog[i];
            while (curr)
            {
                fprintf(f, "%d|%s|%d|%d|%d|%.2f|%d|%d|%s\n",
                        curr->product.id, curr->product.name, curr->product.price,
                        curr->product.stock, curr->product.discountPercent, curr->product.totalRating,
                        curr->product.ratingCount, curr->product.soldCount, curr->product.description);
                curr = curr->next;
            }
        }
        fclose(f);
    }

    f = fopen("data/orders.txt", "w");
    if (f)
    {
        struct Order *curr = orderHistoryHead;
        while (curr)
        {
            fprintf(f, "ORDER|%d|%s|%d|%d|%d|%s|%s|%s|%s|%s|%s\n",
                    curr->orderID, curr->username, curr->subtotal,
                    curr->discount, curr->total, curr->paymentMethod, curr->status,
                    curr->deliveryPhone, curr->deliveryAddress, curr->refundReason, curr->cancelReason);

            struct CartNode *item = curr->items;
            while (item)
            {
                fprintf(f, "ITEM|%d|%s|%d|%d\n",
                        item->productID, item->productName, item->quantity, item->price);
                item = item->next;
            }
            fprintf(f, "ENDORDER\n");
            curr = curr->historyNext;
        }
        fclose(f);
    }
}

/* ========================================================================= *
 * USER & AUTHENTICATION SYSTEM                                              *
 * ========================================================================= */

struct UserNode *findUser(const char *username)
{
    struct UserNode *curr = usersHead;
    while (curr)
    {
        if (strcmp(curr->username, username) == 0)
            return curr;
        curr = curr->next;
    }
    return NULL;
}

void userRegister()
{
    printSectionHeader("CUSTOMER REGISTRATION");
    char user[50], pass[50], mob[20];

    readString("Choose a Username : ", user, 50);
    if (!isValidUsername(user))
    {
        printError("Invalid Username! No spaces allowed. Use only letters, numbers, or '_'.");
        pauseToContinue();
        return;
    }
    if (findUser(user) != NULL)
    {
        printError("Username already exists!");
        pauseToContinue();
        return;
    }

    readString("Choose a Password : ", pass, 50);
    readString("Enter Mobile Number (Mandatory) : ", mob, 20);
    if (strlen(mob) < 3)
    {
        printError("Mobile number is mandatory.");
        pauseToContinue();
        return;
    }

    struct UserNode *newNode = (struct UserNode *)safeMalloc(sizeof(struct UserNode));
    strncpy(newNode->username, user, 49);
    newNode->username[49] = '\0';
    strncpy(newNode->password, pass, 49);
    newNode->password[49] = '\0';
    strncpy(newNode->mobile, mob, 19);
    newNode->mobile[19] = '\0';
    newNode->addressCount = 0;

    newNode->next = usersHead;
    usersHead = newNode;

    saveData();
    printSuccess("Registration Successful! You can now log in.");
    pauseToContinue();
}

int userLogin()
{
    printSectionHeader("CUSTOMER LOGIN");
    char user[50], pass[50];
    readString("Username : ", user, 50);
    readString("Password : ", pass, 50);

    struct UserNode *u = findUser(user);
    if (u && strcmp(u->password, pass) == 0)
    {
        strncpy(currentUser, user, 49);
        currentUser[49] = '\0';
        printSuccess("Login Successful!");
        return 1;
    }
    printError("Invalid Username or Password.");
    pauseToContinue();
    return 0;
}

void userLogout()
{
    strcpy(currentUser, "");
    emptyCart();

    struct CartNode *w = wishlistHead;
    while (w != NULL)
    {
        struct CartNode *next = w->next;
        free(w);
        w = next;
    }
    wishlistHead = NULL;
    printSuccess("Logged out successfully.");
    pauseToContinue();
}

/* ========================================================================= *
 * HASH TABLE FUNCTIONS (CATALOG)                                            *
 * ========================================================================= */

int hashFunction(int id)
{
    if (id < 0)
    {
        id = -id;
    }
    return id % TABLE_SIZE;
}

void insertProduct(int id, const char *name, int price, int stock, int discount, const char *desc)
{
    if (searchProduct(id) != NULL)
        return;

    int index = hashFunction(id);
    struct HashNode *newNode = (struct HashNode *)safeMalloc(sizeof(struct HashNode));

    newNode->product.id = id;
    newNode->product.price = price;
    newNode->product.stock = stock;
    newNode->product.discountPercent = discount;

    strncpy(newNode->product.name, name, NAME_LEN - 1);
    newNode->product.name[NAME_LEN - 1] = '\0';

    strncpy(newNode->product.description, desc, DESC_LEN - 1);
    newNode->product.description[DESC_LEN - 1] = '\0';

    newNode->product.totalRating = 20.0f;
    newNode->product.ratingCount = 5;
    newNode->product.soldCount = 0;

    newNode->next = catalog[index];
    catalog[index] = newNode;
    saveData();
}

struct Product *searchProduct(int id)
{
    int index = hashFunction(id);
    struct HashNode *current = catalog[index];
    while (current != NULL)
    {
        if (current->product.id == id)
            return &(current->product);
        current = current->next;
    }
    return NULL;
}

/* ========================================================================= *
 * CATALOG DISPLAY, SEARCH, & SORT (Customer Facing)                         *
 * ========================================================================= */

void printCatalogHeader()
{
    printf("  " BOLD FG_BWHITE "%-6s | %-26s | %-10s | %-6s | %-6s | %-11s | %-32s\n" RESET,
           "ID", "Name", "Price", "Stock", "Disc%", "Rating", "Description");
    printf("  " DIM "------------------------------------------------------------------------------------------------------------------" RESET "\n");
}

void printSingleProduct(struct Product *p)
{
    char ratingStr[20];
    float avg = p->ratingCount > 0 ? (p->totalRating / p->ratingCount) : 0.0f;
    sprintf(ratingStr, "%.1f (%d)", avg, p->ratingCount);

    char discStr[10];
    if (p->discountPercent > 0)
        sprintf(discStr, "%d%%", p->discountPercent);
    else
        strcpy(discStr, "-");

    char desc[36];
    strncpy(desc, p->description, 28);
    desc[28] = '\0';
    if (strlen(p->description) > 28)
        strcat(desc, "...");

    const char *stockColor = (p->stock <= 5) ? FG_BRED : FG_BGREEN;

    int displayPrice = p->price;
    if (p->discountPercent > 0)
        displayPrice -= (displayPrice * p->discountPercent / 100);

    printf("  " FG_BYELLOW "%-6d" RESET " | " FG_BWHITE "%-26.26s" RESET " | " FG_CYAN "%-10d" RESET " | "
           "%s%-6d" RESET " | " FG_MAGENTA "%-6s" RESET " | " FG_YELLOW "%-11s" RESET " | " FG_WHITE "%-32s" RESET "\n",
           p->id, p->name, displayPrice, stockColor, p->stock, discStr, ratingStr, desc);
}

void displayProducts()
{
    printSectionHeader("PRODUCT CATALOG");

    int found = 0;
    for (int i = 0; i < TABLE_SIZE; i++)
    {
        if (catalog[i] != NULL)
        {
            found = 1;
            break;
        }
    }

    if (!found)
    {
        printInfo("No products in the catalog yet.");
        return;
    }

    printCatalogHeader();
    for (int i = 0; i < TABLE_SIZE; i++)
    {
        struct HashNode *current = catalog[i];
        while (current != NULL)
        {
            printSingleProduct(&current->product);
            current = current->next;
        }
    }
    promptCatalogDetails();
}

void printProductDetails(struct Product *p)
{
    int finalPrice = p->price;
    if (p->discountPercent > 0)
        finalPrice -= (finalPrice * p->discountPercent / 100);
    float avg = p->ratingCount > 0 ? (p->totalRating / p->ratingCount) : 0.0f;

    printf("\n  " DIM "----------------------------------------" RESET "\n");
    printf("  " BOLD "[ PRODUCT DETAILS ]" RESET "\n");
    printf("  ID           : " FG_BYELLOW "%d" RESET "\n", p->id);
    printf("  Name         : " FG_BWHITE "%s" RESET "\n", p->name);

    printf("\n  " BOLD "[ PRICING ]" RESET "\n");
    printf("  Base Price   : " DIM "Tk %d" RESET "\n", p->price);
    printf("  Discount     : " FG_MAGENTA "%d%%" RESET "\n", p->discountPercent);
    printf("  Final Price  : " FG_BGREEN "Tk %d" RESET "\n", finalPrice);

    printf("\n  " BOLD "[ INFO ]" RESET "\n");
    printf("  Stock        : %s%d" RESET "\n", p->stock <= 5 ? FG_BRED : FG_BGREEN, p->stock);
    printf("  Rating       : " FG_YELLOW "%.1f (%d)" RESET "\n", avg, p->ratingCount);
    printf("  Sold Count   : " FG_BCYAN "%d" RESET "\n", p->soldCount);

    printf("\n  " BOLD "[ DESCRIPTION ]" RESET "\n");
    printf("  " FG_BWHITE "%s" RESET "\n", p->description);
    printf("  " DIM "----------------------------------------" RESET "\n");
}

void promptCatalogDetails()
{
    int id = readInt("\n  Enter Product ID to view details (0 to skip): ");
    if (id > 0)
    {
        struct Product *p = searchProduct(id);
        if (p)
            printProductDetails(p);
        else
            printError("Product not found matching that ID.");
    }
}

void viewProductDetails()
{
    printSectionHeader("VIEW PRODUCT DETAILS");
    int id = readInt("Enter Product ID : ");
    struct Product *p = searchProduct(id);

    if (!p)
    {
        printError("Product not found matching that ID.");
        pauseToContinue();
        return;
    }

    printProductDetails(p);
    pauseToContinue();
}

void searchProductMenu()
{
    printSectionHeader("SEARCH PRODUCT");
    printf("  [1] Search by Name\n  [2] Search by ID\n");
    int choice = readInt("  Choice: ");

    if (choice == 1)
    {
        char query[NAME_LEN];
        readString("Enter product name (or partial name): ", query, NAME_LEN);
        toLowerCase(query);

        int found = 0;
        for (int i = 0; i < TABLE_SIZE; i++)
        {
            struct HashNode *current = catalog[i];
            while (current != NULL)
            {
                char tempName[NAME_LEN];
                strcpy(tempName, current->product.name);
                toLowerCase(tempName);

                if (strstr(tempName, query) != NULL)
                {
                    if (!found)
                        printCatalogHeader();
                    found = 1;
                    printSingleProduct(&current->product);
                }
                current = current->next;
            }
        }
        if (!found)
            printError("No products found matching your search.");
    }
    else if (choice == 2)
    {
        int id = readInt("Enter Product ID: ");
        struct Product *p = searchProduct(id);
        if (p)
        {
            printCatalogHeader();
            printSingleProduct(p);
            char choiceStr[10];
            readString("\n  View full details? (y/n): ", choiceStr, 10);
            if (choiceStr[0] == 'y' || choiceStr[0] == 'Y')
                printProductDetails(p);
        }
        else
            printError("Product not found.");
    }
    else
        printError("Invalid choice.");
    pauseToContinue();
}

int cmpPrice(const void *a, const void *b)
{
    struct Product *pa = *(struct Product **)a;
    struct Product *pb = *(struct Product **)b;
    int pA = pa->price - (pa->price * pa->discountPercent / 100);
    int pB = pb->price - (pb->price * pb->discountPercent / 100);
    if (pA < pB)
        return -1;
    if (pA > pB)
        return 1;
    return 0;
}

void sortAndDisplayProducts()
{
    int totalProducts = 0;
    for (int i = 0; i < TABLE_SIZE; i++)
    {
        struct HashNode *curr = catalog[i];
        while (curr)
        {
            totalProducts++;
            curr = curr->next;
        }
    }

    if (totalProducts == 0)
    {
        printInfo("Catalog is empty.");
        pauseToContinue();
        return;
    }

    struct Product **arr = (struct Product **)safeMalloc(totalProducts * sizeof(struct Product *));
    int count = 0;
    for (int i = 0; i < TABLE_SIZE; i++)
    {
        struct HashNode *current = catalog[i];
        while (current != NULL)
        {
            arr[count++] = &current->product;
            current = current->next;
        }
    }

    qsort(arr, count, sizeof(struct Product *), cmpPrice);

    printSectionHeader("CATALOG SORTED BY PRICE");
    printCatalogHeader();
    for (int i = 0; i < count; i++)
    {
        printSingleProduct(arr[i]);
    }

    free(arr); /* Dynamic memory cleanup */
    promptCatalogDetails();
    pauseToContinue();
}

/* ========================================================================= *
 * CART & WISHLIST FUNCTIONS                                                 *
 * ========================================================================= */

void getCartTotals(int *itemCount, int *subtotal)
{
    *itemCount = 0;
    *subtotal = 0;
    struct CartNode *curr = cartHead;
    while (curr)
    {
        *itemCount += curr->quantity;
        *subtotal += (curr->price * curr->quantity);
        curr = curr->next;
    }
}

void addToCart(int id, int qty)
{
    struct Product *p = searchProduct(id);
    if (!p)
    {
        printError("Product ID not found.");
        return;
    }
    if (qty <= 0)
    {
        printError("Quantity must be greater than zero.");
        return;
    }
    if (p->stock < qty)
    {
        printf("\n  " FG_BRED "[ERROR]" RESET " " BOLD FG_RED "Insufficient stock. Only %d unit(s) available." RESET "\n", p->stock);
        return;
    }

    int finalPrice = p->price;
    if (p->discountPercent > 0)
        finalPrice -= (finalPrice * p->discountPercent / 100);

    struct CartNode *current = cartHead;
    while (current != NULL)
    {
        if (current->productID == id)
        {
            current->quantity += qty;
            current->price = finalPrice;
            p->stock -= qty;
            printSuccess("Cart updated with additional quantities.");
            saveData();
            return;
        }
        current = current->next;
    }

    struct CartNode *newNode = (struct CartNode *)safeMalloc(sizeof(struct CartNode));
    newNode->productID = p->id;
    strncpy(newNode->productName, p->name, NAME_LEN - 1);
    newNode->productName[NAME_LEN - 1] = '\0';
    newNode->quantity = qty;
    newNode->price = finalPrice;
    newNode->next = cartHead;
    cartHead = newNode;

    p->stock -= qty;
    saveData();
    printSuccess("Item added to cart successfully.");
}

void reduceFromCart(int id, int reduce_qty)
{
    if (reduce_qty <= 0)
    {
        printError("Quantity must be greater than zero.");
        return;
    }

    if (cartHead == NULL)
    {
        printError("Your cart is empty.");
        return;
    }
    struct CartNode *current = cartHead, *previous = NULL;
    while (current != NULL && current->productID != id)
    {
        previous = current;
        current = current->next;
    }
    if (current == NULL)
    {
        printError("Item not found in cart.");
        return;
    }

    struct Product *p = searchProduct(id);
    if (reduce_qty >= current->quantity)
    {
        if (p != NULL)
            p->stock += current->quantity;
        if (previous == NULL)
            cartHead = current->next;
        else
            previous->next = current->next;
        free(current);
        printSuccess("Item completely removed from cart.");
    }
    else
    {
        current->quantity -= reduce_qty;
        if (p != NULL)
            p->stock += reduce_qty;
        printSuccess("Item quantity reduced.");
    }
    saveData();
}

void emptyCart()
{
    struct CartNode *current = cartHead;
    while (current != NULL)
    {
        struct CartNode *next = current->next;
        struct Product *p = searchProduct(current->productID);
        if (p)
            p->stock += current->quantity;
        free(current);
        current = next;
    }
    cartHead = NULL;
    saveData(); /* Crucial fix: Persist the returned stock data when cart is emptied */
}

void displayCart()
{
    printSectionHeader("YOUR SHOPPING CART");
    if (cartHead == NULL)
    {
        printInfo("Your cart is currently empty.");
        return;
    }

    printf("  " BOLD FG_BWHITE "  %-30s  %-10s  %-6s  %-10s\n" RESET, "Product", "Unit Price", "Qty", "Subtotal");
    int grandTotal = 0;
    struct CartNode *current = cartHead;
    while (current != NULL)
    {
        int subtotal = current->price * current->quantity;
        grandTotal += subtotal;
        printf("  " FG_BWHITE "  %-30s" RESET "  " FG_YELLOW "Tk %-7d" RESET "  " FG_BCYAN "%-6d" RESET "  " FG_BGREEN "Tk %-7d" RESET "\n",
               current->productName, current->price, current->quantity, subtotal);
        current = current->next;
    }
    printf("\n  " BOLD FG_BWHITE "  %-30s" RESET BOLD FG_BYELLOW "  Tk %-7d" RESET "\n", "GRAND TOTAL", grandTotal);
}

void toggleWishlist(int id)
{
    struct Product *p = searchProduct(id);
    if (!p)
    {
        printError("Product ID not found.");
        return;
    }

    struct CartNode *curr = wishlistHead, *prev = NULL;
    while (curr)
    {
        if (curr->productID == id)
        {
            if (prev == NULL)
                wishlistHead = curr->next;
            else
                prev->next = curr->next;
            free(curr);
            printSuccess("Removed from Wishlist.");
            return;
        }
        prev = curr;
        curr = curr->next;
    }
    struct CartNode *newNode = (struct CartNode *)safeMalloc(sizeof(struct CartNode));
    newNode->productID = p->id;
    strncpy(newNode->productName, p->name, NAME_LEN - 1);
    newNode->productName[NAME_LEN - 1] = '\0';

    int basePrice = p->price;
    if (p->discountPercent > 0)
        basePrice -= (basePrice * p->discountPercent / 100);
    newNode->price = basePrice;

    newNode->quantity = 1;
    newNode->next = wishlistHead;
    wishlistHead = newNode;
    printSuccess("Added to Wishlist.");
}

void displayWishlist()
{
    printSectionHeader("YOUR WISHLIST");
    if (wishlistHead == NULL)
    {
        printInfo("Your wishlist is empty.");
        return;
    }
    printf("  " BOLD FG_BWHITE "  %-6s  %-30s  %-10s\n" RESET, "ID", "Name", "Base Price");
    struct CartNode *curr = wishlistHead;
    while (curr)
    {
        printf("  " FG_BYELLOW "  %-6d" RESET "  %-30s  " FG_BGREEN "Tk %-7d" RESET "\n", curr->productID, curr->productName, curr->price);
        curr = curr->next;
    }
}

/* ========================================================================= *
 * CHECKOUT & ORDER PROCESSING                                               *
 * ========================================================================= */

void checkout()
{
    if (cartHead == NULL)
    {
        printError("Cart is empty. Cannot checkout.");
        pauseToContinue();
        return;
    }

    struct UserNode *u = findUser(currentUser);
    if (!u)
        return;

    printSectionHeader("DELIVERY INFORMATION");
    char delAddr[100];
    int addrChoice = -1;
    if (u->addressCount > 0)
    {
        printf("  " BOLD "Select Delivery Address:" RESET "\n");
        for (int i = 0; i < u->addressCount; i++)
            printf("  [%d] %s\n", i + 1, u->addresses[i]);
        printf("  [%d] Enter a New Address\n", u->addressCount + 1);
        addrChoice = readInt("  Choice: ");
    }

    if (addrChoice > 0 && addrChoice <= u->addressCount)
    {
        strncpy(delAddr, u->addresses[addrChoice - 1], 99);
        delAddr[99] = '\0';
    }
    else
    {
        readString("Enter New Delivery Address: ", delAddr, 100);
        if (u->addressCount < MAX_ADDRS)
        {
            strncpy(u->addresses[u->addressCount], delAddr, 99);
            u->addresses[u->addressCount][99] = '\0';
            u->addressCount++;
        }
    }

    char delPhone[20];
    printf("\n  Registered Mobile: " FG_BCYAN "%s" RESET "\n", u->mobile);
    printf("  [1] Use registered mobile\n  [2] Enter different number\n");
    if (readInt("  Choice: ") == 1)
    {
        strncpy(delPhone, u->mobile, 19);
        delPhone[19] = '\0';
    }
    else
    {
        readString("Enter Delivery Phone: ", delPhone, 20);
    }

    int subtotal = 0;
    struct CartNode *curr = cartHead;
    while (curr)
    {
        subtotal += (curr->price * curr->quantity);
        curr = curr->next;
    }

    int discount = 0;
    printf("\n  " FG_BYELLOW "Subtotal: Tk %d" RESET "\n", subtotal);

    if (subtotal >= 5000)
    {
        discount += (subtotal * 10 / 100);
        printf("  " FG_BGREEN "[*] Auto 10%% Discount Applied (Orders > 5000 Tk)!" RESET "\n");
    }

    char coupon[20];
    readString("  Enter Coupon Code (or press ENTER to skip): ", coupon, 20);
    if (strcmp(coupon, "SAVE10") == 0)
    {
        discount += (subtotal * 10 / 100);
        printf("  " FG_BGREEN "[*] Coupon 'SAVE10' Applied (-10%%)!" RESET "\n");
    }

    int finalTotal = subtotal - discount;
    if (finalTotal < 0)
        finalTotal = 0;

    printf("\n  " BOLD "Select Payment Method:" RESET "\n");
    printf("  [1] Cash on Delivery\n  [2] Credit / Debit Card\n  [3] Mobile Banking (bKash/Nagad)\n");
    int pm = readInt("  Choice: ");
    char pMethod[30] = "Cash on Delivery";
    if (pm == 2)
        strcpy(pMethod, "Card");
    if (pm == 3)
        strcpy(pMethod, "Mobile Banking");

    struct Order *newOrder = (struct Order *)safeMalloc(sizeof(struct Order));
    newOrder->orderID = nextOrderID++;
    strncpy(newOrder->username, currentUser, 49);
    newOrder->username[49] = '\0';
    newOrder->items = cartHead;
    newOrder->subtotal = subtotal;
    newOrder->discount = discount;
    newOrder->total = finalTotal;
    strncpy(newOrder->paymentMethod, pMethod, 29);
    newOrder->paymentMethod[29] = '\0';
    strcpy(newOrder->status, "Pending");
    strncpy(newOrder->deliveryPhone, delPhone, 19);
    newOrder->deliveryPhone[19] = '\0';
    strncpy(newOrder->deliveryAddress, delAddr, 99);
    newOrder->deliveryAddress[99] = '\0';
    strcpy(newOrder->refundReason, "N/A");
    strcpy(newOrder->cancelReason, "N/A");

    newOrder->next = NULL;
    newOrder->historyNext = NULL;

    if (orderHistoryHead == NULL)
        orderHistoryHead = newOrder;
    else
    {
        struct Order *temp = orderHistoryHead;
        while (temp->historyNext != NULL)
            temp = temp->historyNext;
        temp->historyNext = newOrder;
    }
    if (queueRear == NULL)
        queueFront = queueRear = newOrder;
    else
    {
        queueRear->next = newOrder;
        queueRear = newOrder;
    }

    curr = cartHead;
    while (curr)
    {
        struct Product *p = searchProduct(curr->productID);
        if (p)
            p->soldCount += curr->quantity;
        curr = curr->next;
    }
    cartHead = NULL;
    saveData();

    printf("\n");
    printCentered("================ INVOICE ================", FG_BWHITE);
    printf("  Order ID      : #%d\n", newOrder->orderID);
    printf("  Customer      : %s\n", newOrder->username);
    printf("  Phone         : %s\n", newOrder->deliveryPhone);
    printf("  Address       : %s\n", newOrder->deliveryAddress);
    printf("  Payment       : %s\n", newOrder->paymentMethod);
    printf("  --------------------------------------------------------\n");
    printf("  %-30s  %-5s  %-10s\n", "Product", "Qty", "Price");

    struct CartNode *item = newOrder->items;
    while (item)
    {
        printf("  %-30s  %-5d  Tk %-9d\n", item->productName, item->quantity, item->price * item->quantity);
        item = item->next;
    }
    printf("  --------------------------------------------------------\n");
    printf("  %-30s         Tk %-9d\n", "Subtotal:", newOrder->subtotal);
    printf("  %-30s        -Tk %-9d\n", "Discount:", newOrder->discount);
    printf("  " BOLD FG_BGREEN "%-30s         Tk %-9d" RESET "\n", "FINAL TOTAL:", newOrder->total);
    printCentered("=========================================", FG_BWHITE);
    printSuccess("Order placed successfully! Check 'Order History'.");
    pauseToContinue();
}

int hasBoughtDelivered(int prodID)
{
    struct Order *curr = orderHistoryHead;
    while (curr)
    {
        if (strcmp(curr->username, currentUser) == 0 && strcmp(curr->status, "Delivered") == 0)
        {
            struct CartNode *item = curr->items;
            while (item)
            {
                if (item->productID == prodID)
                    return 1;
                item = item->next;
            }
        }
        curr = curr->historyNext;
    }
    return 0;
}

void rateProduct()
{
    printSectionHeader("RATE PRODUCT");
    int id = readInt("Enter Product ID to rate : ");
    struct Product *p = searchProduct(id);
    if (!p)
    {
        printError("Product not found.");
        pauseToContinue();
        return;
    }

    if (!hasBoughtDelivered(id))
    {
        printError("You can only rate products you have purchased and received (Delivered).");
        pauseToContinue();
        return;
    }

    printf("  " FG_BCYAN "Rating '%s'" RESET "\n", p->name);
    int rating = readInt("Enter Rating (1 to 5) : ");
    if (rating < 1 || rating > 5)
    {
        printError("Invalid rating. Must be an integer between 1 and 5.");
        pauseToContinue();
        return;
    }

    p->totalRating += (float)rating;
    p->ratingCount++;
    saveData();
    printSuccess("Thank you! Your rating has been saved.");
    pauseToContinue();
}

void viewCustomerOrderHistory()
{
    printSectionHeader("YOUR ORDER HISTORY");
    struct Order *curr = orderHistoryHead;
    int found = 0;
    while (curr)
    {
        if (strcmp(curr->username, currentUser) == 0)
        {
            found = 1;
            const char *statusColor = FG_YELLOW;
            if (strcmp(curr->status, "Processing") == 0)
                statusColor = FG_BLUE;
            else if (strcmp(curr->status, "Delivered") == 0)
                statusColor = FG_GREEN;
            else if (strcmp(curr->status, "Refund Requested") == 0)
                statusColor = FG_MAGENTA;
            else if (strcmp(curr->status, "Refunded") == 0)
                statusColor = FG_RED;
            else if (strcmp(curr->status, "Cancelled") == 0)
                statusColor = FG_RED;

            printf("  " BOLD FG_BWHITE "Order #%d" RESET " | Total: " FG_BGREEN "Tk %d" RESET " | Status: %s%s" RESET "\n",
                   curr->orderID, curr->total, statusColor, curr->status);

            if (strcmp(curr->status, "Cancelled") == 0)
            {
                printf("  " FG_RED "Reason: %s" RESET "\n", curr->cancelReason);
            }

            printf("  " DIM "Delivered to: %s (Ph: %s) via %s" RESET "\n", curr->deliveryAddress, curr->deliveryPhone, curr->paymentMethod);

            struct CartNode *item = curr->items;
            while (item)
            {
                printf("    - %d x %s\n", item->quantity, item->productName);
                item = item->next;
            }
            printf("\n");
        }
        curr = curr->historyNext;
    }
    if (!found)
        printInfo("You have no past orders.");
    pauseToContinue();
}

/* --- Customer Features --- */

void requestRefund()
{
    printSectionHeader("REQUEST A REFUND");
    struct Order *curr = orderHistoryHead;
    int found = 0;

    while (curr)
    {
        if (strcmp(curr->username, currentUser) == 0 && strcmp(curr->status, "Delivered") == 0)
        {
            printf("  Order ID: " FG_BYELLOW "%d" RESET " | Total: Tk %d\n", curr->orderID, curr->total);
            found = 1;
        }
        curr = curr->historyNext;
    }

    if (!found)
    {
        printInfo("You have no delivered orders eligible for a refund.");
        pauseToContinue();
        return;
    }

    int id = readInt("\n  Enter Order ID to request refund (0 to cancel): ");
    if (id == 0)
        return;

    curr = orderHistoryHead;
    while (curr)
    {
        if (curr->orderID == id && strcmp(curr->username, currentUser) == 0 && strcmp(curr->status, "Delivered") == 0)
        {
            char reason[200];
            readString("  Enter Reason for Refund: ", reason, 200);

            strcpy(curr->status, "Refund Requested");
            strncpy(curr->refundReason, reason, 199);
            curr->refundReason[199] = '\0';

            printSuccess("Refund request submitted successfully! Admin will review your reason.");
            saveData();
            pauseToContinue();
            return;
        }
        curr = curr->historyNext;
    }
    printError("Invalid Order ID or Order not eligible for refund.");
    pauseToContinue();
}

void customerCancelOrder()
{
    printSectionHeader("CANCEL ORDER");
    struct Order *curr = orderHistoryHead;
    int found = 0;

    while (curr)
    {
        if (strcmp(curr->username, currentUser) == 0 &&
            (strcmp(curr->status, "Pending") == 0 || strcmp(curr->status, "Processing") == 0))
        {
            if (!found)
            {
                printf("  " BOLD FG_BWHITE "%-10s | %-10s | %-15s\n" RESET, "Order ID", "Total(Tk)", "Status");
                printf("  " DIM "------------------------------------------------" RESET "\n");
            }
            printf("  " FG_BYELLOW "#%-9d" RESET " | " FG_BGREEN "%-10d" RESET " | %-15s\n",
                   curr->orderID, curr->total, curr->status);
            found = 1;
        }
        curr = curr->historyNext;
    }

    if (!found)
    {
        printInfo("No cancellable orders available (only Pending or Processing orders can be cancelled).");
        pauseToContinue();
        return;
    }

    int id = readInt("\n  Enter Order ID to cancel (0 to exit): ");
    if (id == 0)
        return;

    curr = orderHistoryHead;
    while (curr)
    {
        if (curr->orderID == id && strcmp(curr->username, currentUser) == 0 &&
            (strcmp(curr->status, "Pending") == 0 || strcmp(curr->status, "Processing") == 0))
        {

            char confirm[10];
            readString("  Are you sure you want to cancel? (y/n): ", confirm, 10);
            if (confirm[0] == 'y' || confirm[0] == 'Y')
            {
                strcpy(curr->status, "Cancelled");
                strncpy(curr->cancelReason, "Cancelled by Customer", 199);
                curr->cancelReason[199] = '\0';

                /* Safe removal from the active queue */
                struct Order *qCurr = queueFront, *qPrev = NULL;
                while (qCurr)
                {
                    if (qCurr->orderID == id)
                    {
                        if (qPrev == NULL)
                            queueFront = qCurr->next;
                        else
                            qPrev->next = qCurr->next;

                        if (qCurr == queueRear)
                            queueRear = qPrev;
                        qCurr->next = NULL;
                        break;
                    }
                    qPrev = qCurr;
                    qCurr = qCurr->next;
                }

                /* Restore Stock back to catalog */
                struct CartNode *item = curr->items;
                while (item)
                {
                    struct Product *p = searchProduct(item->productID);
                    if (p)
                    {
                        p->stock += item->quantity;
                        /* Only reduce soldCount if it doesn't drop below 0 (sanity check) */
                        if (p->soldCount >= item->quantity)
                        {
                            p->soldCount -= item->quantity;
                        }
                    }
                    item = item->next;
                }

                saveData();
                printSuccess("Order cancelled successfully.");
            }
            else
            {
                printInfo("Cancellation aborted.");
            }
            pauseToContinue();
            return;
        }
        curr = curr->historyNext;
    }
    printError("Invalid Order ID or order cannot be cancelled.");
    pauseToContinue();
}

void showProfileEditInfo()
{
    printSectionHeader("EDIT PROFILE / CHANGE DATA");
    printf("  To ensure security, manual profile updates (Username, Password, Mobile, Address)\n");
    printf("  must be verified by an administrator.\n\n");
    printf("  " BOLD FG_BCYAN "Please contact the Admin via email to request changes:" RESET "\n");
    printf("  " BOLD FG_BYELLOW "Email: admin@zippo.com" RESET "\n\n");
    printf("  Include your current username and the details you wish to change in your email.\n");
    pauseToContinue();
}

/* ========================================================================= *
 * ADMIN FUNCTIONS                                                           *
 * ========================================================================= */

void processNextOrder()
{
    if (queueFront == NULL)
    {
        printError("No pending orders in the queue.");
        return;
    }

    struct Order *tempOrder = queueFront;
    printf("\n  " BOLD FG_BCYAN "--- PROCESSING ORDER #%d ---" RESET "\n", tempOrder->orderID);
    printf("  " FG_BYELLOW "Customer : " RESET "%s\n", tempOrder->username);
    printf("  " FG_BYELLOW "Address  : " RESET "%s\n", tempOrder->deliveryAddress);
    printf("  " FG_BYELLOW "Phone    : " RESET "%s\n", tempOrder->deliveryPhone);
    printf("  " FG_BYELLOW "Total    : " RESET "Tk %d\n", tempOrder->total);

    printf("\n  " BOLD "Update Status to:" RESET "\n");
    printf("  [1] Processing\n  [2] Delivered (Removes from active Queue)\n");
    int choice = readInt("Choice: ");

    if (choice == 1)
    {
        strcpy(tempOrder->status, "Processing");
        printSuccess("Order marked as PROCESSING.");
    }
    else if (choice == 2)
    {
        strcpy(tempOrder->status, "Delivered");
        queueFront = queueFront->next;
        if (queueFront == NULL)
            queueRear = NULL;
        printSuccess("Order marked as DELIVERED & dequeued. Customer can now rate items.");
    }
    else
    {
        printError("Invalid Choice.");
    }
    saveData();
}

void displayActiveQueue()
{
    printSectionHeader("ACTIVE ORDER QUEUE");
    if (queueFront == NULL)
    {
        printInfo("No active orders in the queue.");
        return;
    }

    printf("  " BOLD FG_BWHITE "  %-10s  %-15s  %-12s  %-15s\n" RESET, "Order ID", "Customer", "Total", "Status");
    struct Order *curr = queueFront;
    while (curr)
    {
        printf("  " FG_BYELLOW "  #%-8d" RESET "  %-15s  " FG_BGREEN "Tk %-9d" RESET "  %-15s\n",
               curr->orderID, curr->username, curr->total, curr->status);
        curr = curr->next;
    }
}

void cancelOrderByAdmin()
{
    printSectionHeader("CANCEL ORDER");
    if (queueFront == NULL)
    {
        printInfo("No active orders to cancel.");
        pauseToContinue();
        return;
    }

    displayActiveQueue();

    int id = readInt("\n  Enter Order ID to cancel (0 to exit): ");
    if (id == 0)
        return;

    struct Order *curr = queueFront, *prev = NULL;
    while (curr)
    {
        if (curr->orderID == id)
            break;
        prev = curr;
        curr = curr->next;
    }

    if (!curr)
    {
        printError("Order ID not found in the active queue.");
        pauseToContinue();
        return;
    }

    char reason[200];
    readString("  Enter reason for cancellation: ", reason, 200);

    strcpy(curr->status, "Cancelled");
    strncpy(curr->cancelReason, reason, 199);
    curr->cancelReason[199] = '\0';

    /* Remove from active Queue safely */
    if (prev == NULL)
        queueFront = curr->next;
    else
        prev->next = curr->next;

    if (curr == queueRear)
        queueRear = prev;

    curr->next = NULL;

    /* Restore stock */
    struct CartNode *item = curr->items;
    while (item)
    {
        struct Product *p = searchProduct(item->productID);
        if (p)
        {
            p->stock += item->quantity;
            if (p->soldCount >= item->quantity)
            {
                p->soldCount -= item->quantity;
            }
        }
        item = item->next;
    }

    saveData();
    printSuccess("Order cancelled successfully. Stock has been restored.");
    pauseToContinue();
}

void generateSalesReport()
{
    printSectionHeader("BUSINESS SALES REPORT");

    int totalOrders = 0, deliveredOrders = 0, pendingOrders = 0;
    int refundRequested = 0, refundedOrders = 0, cancelledOrders = 0;
    int totalRevenue = 0;

    struct Order *curr = orderHistoryHead;
    while (curr)
    {
        totalOrders++;
        if (strcmp(curr->status, "Delivered") == 0)
        {
            deliveredOrders++;
            totalRevenue += curr->total;
        }
        else if (strcmp(curr->status, "Refund Requested") == 0)
        {
            refundRequested++;
            totalRevenue += curr->total;
        }
        else if (strcmp(curr->status, "Refunded") == 0)
        {
            refundedOrders++;
        }
        else if (strcmp(curr->status, "Cancelled") == 0)
        {
            cancelledOrders++;
        }
        else
        {
            pendingOrders++;
        }
        curr = curr->historyNext;
    }

    int totalCustomers = 0;
    struct UserNode *u = usersHead;
    while (u)
    {
        totalCustomers++;
        u = u->next;
    }

    struct Product *bestSeller = NULL;
    int maxSold = -1;
    for (int i = 0; i < TABLE_SIZE; i++)
    {
        struct HashNode *node = catalog[i];
        while (node != NULL)
        {
            if (node->product.soldCount > maxSold)
            {
                maxSold = node->product.soldCount;
                bestSeller = &(node->product);
            }
            node = node->next;
        }
    }

    printf("  " BOLD FG_BWHITE "Total Customers Reg.   : " RESET FG_BYELLOW "%d\n" RESET, totalCustomers);
    printf("  " BOLD FG_BWHITE "Total Orders Received  : " RESET FG_BYELLOW "%d\n" RESET, totalOrders);
    printf("  " BOLD FG_BWHITE "Total Orders Delivered : " RESET FG_BGREEN "%d\n" RESET, deliveredOrders);
    printf("  " BOLD FG_BWHITE "Total Orders Pending   : " RESET FG_BRED "%d\n" RESET, pendingOrders);
    printf("  " BOLD FG_BWHITE "Refund Requests        : " RESET FG_MAGENTA "%d\n" RESET, refundRequested);
    printf("  " BOLD FG_BWHITE "Orders Refunded        : " RESET FG_RED "%d\n" RESET, refundedOrders);
    printf("  " BOLD FG_BWHITE "Orders Cancelled       : " RESET FG_RED "%d\n" RESET, cancelledOrders);
    printf("  " BOLD FG_BWHITE "Total Revenue (Active) : " RESET FG_BGREEN "Tk %d\n" RESET, totalRevenue);

    if (bestSeller && maxSold > 0)
    {
        printf("\n  " BOLD FG_BCYAN "[TOP] MOST SOLD PRODUCT [TOP]" RESET "\n");
        printf("  Name  : %s\n", bestSeller->name);
        printf("  Units : %d sold\n", maxSold);
    }
    else
        printInfo("No products sold yet.");
    pauseToContinue();
}

void viewCustomerDetails()
{
    printSectionHeader("CUSTOMER DETAILS & SALES");
    struct UserNode *u = usersHead;
    if (!u)
    {
        printInfo("No customers registered yet.");
        return;
    }

    while (u)
    {
        printf("  " BOLD FG_BCYAN "Customer: %s" RESET " | " FG_WHITE "Mobile: %s" RESET "\n", u->username, u->mobile);

        int totalOrders = 0;
        int totalSpent = 0;
        int hasOrders = 0;

        struct Order *o = orderHistoryHead;

        printf("  " DIM "Order History:" RESET "\n");
        while (o)
        {
            if (strcmp(o->username, u->username) == 0)
            {
                hasOrders = 1;
                totalOrders++;

                if (strcmp(o->status, "Delivered") == 0 || strcmp(o->status, "Refund Requested") == 0)
                {
                    totalSpent += o->total;
                }

                printf("    " FG_BYELLOW "[#%d]" RESET " Status: %-16s | Total: Tk %d\n", o->orderID, o->status, o->total);
                if (strcmp(o->status, "Cancelled") == 0)
                {
                    printf("      " FG_RED "Reason: %s" RESET "\n", o->cancelReason);
                }

                struct CartNode *item = o->items;
                while (item)
                {
                    printf("      - %dx %s\n", item->quantity, item->productName);
                    item = item->next;
                }
            }
            o = o->historyNext;
        }

        if (!hasOrders)
        {
            printf("    No orders placed.\n");
        }

        printf("  " BOLD "Total Orders: %d | Total Spent (Active): Tk %d" RESET "\n", totalOrders, totalSpent);
        printf("  " DIM "--------------------------------------------------------------------------------" RESET "\n\n");
        u = u->next;
    }
    pauseToContinue();
}

void adminUpdateCustomerData()
{
    printSectionHeader("UPDATE CUSTOMER DATA");
    char uname[50];
    readString("Enter Customer Username to update: ", uname, 50);

    struct UserNode *u = findUser(uname);
    if (!u)
    {
        printError("Customer not found.");
        pauseToContinue();
        return;
    }

    printf("  1. Update Username\n  2. Update Password\n  3. Update Mobile Number\n  4. Update Location (Address)\n");
    int choice = readInt("Choice: ");

    if (choice == 1)
    {
        char newName[50];
        readString("New Username: ", newName, 50);
        if (findUser(newName))
        {
            printError("Username already taken.");
        }
        else
        {
            struct Order *o = orderHistoryHead;
            while (o)
            {
                if (strcmp(o->username, u->username) == 0)
                {
                    strncpy(o->username, newName, 49);
                    o->username[49] = '\0';
                }
                o = o->historyNext;
            }
            strncpy(u->username, newName, 49);
            u->username[49] = '\0';
            printSuccess("Username updated successfully.");
        }
    }
    else if (choice == 2)
    {
        char newPass[50];
        readString("New Password: ", newPass, 50);
        strncpy(u->password, newPass, 49);
        u->password[49] = '\0';
        printSuccess("Password updated successfully.");
    }
    else if (choice == 3)
    {
        char newMob[20];
        readString("New Mobile: ", newMob, 20);
        strncpy(u->mobile, newMob, 19);
        u->mobile[19] = '\0';
        printSuccess("Mobile number updated successfully.");
    }
    else if (choice == 4)
    {
        if (u->addressCount == 0)
        {
            printInfo("User has no saved addresses. Adding a new one.");
            char newAddr[100];
            readString("Enter New Address (Location): ", newAddr, 100);
            strncpy(u->addresses[0], newAddr, 99);
            u->addresses[0][99] = '\0';
            u->addressCount = 1;
            printSuccess("Address added.");
        }
        else
        {
            printf("\n  Select Address to update:\n");
            for (int i = 0; i < u->addressCount; i++)
            {
                printf("  [%d] %s\n", i + 1, u->addresses[i]);
            }
            int addrChoice = readInt("  Choice: ");
            if (addrChoice > 0 && addrChoice <= u->addressCount)
            {
                char newAddr[100];
                readString("Enter Updated Address (Location): ", newAddr, 100);
                strncpy(u->addresses[addrChoice - 1], newAddr, 99);
                u->addresses[addrChoice - 1][99] = '\0';
                printSuccess("Address updated.");
            }
            else
            {
                printError("Invalid choice.");
            }
        }
    }
    else
    {
        printError("Invalid option.");
    }
    saveData();
    pauseToContinue();
}

void processRefundRequests()
{
    printSectionHeader("PROCESS REFUND REQUESTS");
    struct Order *curr = orderHistoryHead;
    int found = 0;

    while (curr)
    {
        if (strcmp(curr->status, "Refund Requested") == 0)
        {
            printf("\n  " DIM "--------------------------------------------------------" RESET "\n");
            printf("  Order ID: " FG_BYELLOW "%d" RESET " | Customer: %s | Total: Tk %d\n", curr->orderID, curr->username, curr->total);
            printf("  Reason  : " FG_BCYAN "%s" RESET "\n", curr->refundReason);
            found = 1;
        }
        curr = curr->historyNext;
    }

    if (!found)
    {
        printInfo("No pending refund requests.");
        pauseToContinue();
        return;
    }

    int id = readInt("\n  Enter Order ID to process (0 to cancel): ");
    if (id == 0)
        return;

    curr = orderHistoryHead;
    while (curr)
    {
        if (curr->orderID == id && strcmp(curr->status, "Refund Requested") == 0)
        {
            printf("\n  " BOLD "Action for Order #%d:" RESET "\n", id);
            printf("  1. Approve Refund (Mark as Refunded)\n  2. Reject Request (Revert to Delivered)\n");
            int ch = readInt("  Choice: ");

            if (ch == 1)
            {
                strcpy(curr->status, "Refunded");
                printSuccess("Refund Approved. Money returned to customer.");
            }
            else
            {
                strcpy(curr->status, "Delivered");
                printSuccess("Refund Rejected. Order status reverted to Delivered.");
            }
            saveData();
            pauseToContinue();
            return;
        }
        curr = curr->historyNext;
    }
    printError("Order not found or not requested for refund.");
    pauseToContinue();
}

/* ========================================================================= *
 * PANELS (ADMIN & CUSTOMER)                                                 *
 * ========================================================================= */

void adminPanel()
{
    while (1)
    {
        printBanner();
        printf("  " BG_RED BOLD FG_BWHITE "   >>> ADMIN DASHBOARD <<<   " RESET "\n\n");
        printf("  " FG_BWHITE "1." RESET " Add New Product          " FG_BWHITE "7." RESET " View Customer Details\n");
        printf("  " FG_BWHITE "2." RESET " Edit Product Data        " FG_BWHITE "8." RESET " View Active Queue\n");
        printf("  " FG_BWHITE "3." RESET " Update Product Stock     " FG_BWHITE "9." RESET " Process Next Order\n");
        printf("  " FG_BWHITE "4." RESET " Delete a Product         " FG_BWHITE "10." RESET " Update Customer Data\n");
        printf("  " FG_BWHITE "5." RESET " View Complete Catalog    " FG_BYELLOW "11." RESET " Process Refund Requests\n");
        printf("  " FG_BWHITE "6." RESET " View Sales Report        " FG_BRED "12." RESET " Cancel Order\n");
        printf("                             " FG_BRED "0." RESET " Logout\n\n");

        int choice = readInt("Enter choice: ");
        switch (choice)
        {
        case 1:
        {
            printSectionHeader("ADD NEW PRODUCT");
            int id = readInt("Product ID : ");
            if (searchProduct(id) != NULL)
            {
                printError("ID exists.");
                break;
            }
            char name[NAME_LEN], desc[DESC_LEN];
            readString("Product Name : ", name, NAME_LEN);
            readString("Description  : ", desc, DESC_LEN);
            int price = readInt("Price (Tk)   : ");
            int stock = readInt("Initial Stock: ");
            int disc = readInt("Discount %   : ");
            insertProduct(id, name, price, stock, disc, desc);
            printSuccess("Product added.");
            break;
        }
        case 2:
        {
            struct Product *p = searchProduct(readInt("Enter Product ID to Edit : "));
            if (p)
            {
                printf("\n  " FG_BCYAN "Editing: %s" RESET "\n", p->name);
                char n[NAME_LEN], d[DESC_LEN];
                readString("New Name (empty to skip): ", n, NAME_LEN);
                if (strlen(n) > 0)
                {
                    strncpy(p->name, n, NAME_LEN - 1);
                    p->name[NAME_LEN - 1] = '\0';
                }
                readString("New Desc (empty to skip): ", d, DESC_LEN);
                if (strlen(d) > 0)
                {
                    strncpy(p->description, d, DESC_LEN - 1);
                    p->description[DESC_LEN - 1] = '\0';
                }
                int pr = readInt("New Price (-1 to skip) : ");
                if (pr >= 0)
                    p->price = pr;
                int di = readInt("New Disc%% (-1 to skip) : ");
                if (di >= 0)
                    p->discountPercent = di;
                saveData();
                printSuccess("Updated.");
            }
            else
                printError("Not found.");
            break;
        }
        case 3:
        {
            struct Product *p = searchProduct(readInt("Product ID : "));
            if (p)
            {
                p->stock += readInt("Qty (+ add, - reduce): ");
                saveData();
                printSuccess("Stock updated.");
            }
            else
                printError("Not found.");
            break;
        }
        case 4:
        {
            int id = readInt("Product ID to Delete : ");
            int index = hashFunction(id);
            struct HashNode *curr = catalog[index], *prev = NULL;
            while (curr != NULL)
            {
                if (curr->product.id == id)
                {
                    if (prev == NULL)
                        catalog[index] = curr->next;
                    else
                        prev->next = curr->next;
                    free(curr);
                    saveData();
                    printSuccess("Deleted.");
                    break;
                }
                prev = curr;
                curr = curr->next;
            }
            break;
        }
        case 5:
            displayProducts();
            pauseToContinue();
            break;
        case 6:
            generateSalesReport();
            break;
        case 7:
            viewCustomerDetails();
            break;
        case 8:
            displayActiveQueue();
            pauseToContinue();
            break;
        case 9:
            processNextOrder();
            pauseToContinue();
            break;
        case 10:
            adminUpdateCustomerData();
            break;
        case 11:
            processRefundRequests();
            break;
        case 12:
            cancelOrderByAdmin();
            break;
        case 0:
            return;
        default:
            printError("Invalid choice.");
            pauseToContinue();
        }
    }
}

void customerPanel()
{
    while (1)
    {
        printBanner();
        printf("  " BG_BLUE BOLD FG_BWHITE "   >>> CUSTOMER STOREFRONT <<<   " RESET "\n");
        printf("  " FG_CYAN "Welcome, " BOLD "%s!" RESET "\n\n", currentUser);

        int cItems;
        int cSubtotal;
        getCartTotals(&cItems, &cSubtotal);
        printf("  " BG_DARK BOLD " [ CART ] " FG_BYELLOW "%d Items" RESET BOLD " | Subtotal: " FG_BGREEN "Tk %d " RESET "\n\n", cItems, cSubtotal);

        printf("  " FG_BWHITE "1." RESET " View Catalog             " FG_BWHITE "8." RESET " Rate Product\n");
        printf("  " FG_BWHITE "2." RESET " Search Product           " FG_BWHITE "9." RESET " View Order History\n");
        printf("  " FG_BWHITE "3." RESET " Sort by Price            " FG_BWHITE "10." RESET " View Product Details\n");
        printf("  " FG_BWHITE "4." RESET " Add to Cart              " FG_BGREEN "11." RESET " Checkout (Place Order)\n");
        printf("  " FG_BWHITE "5." RESET " Edit/View Cart           " FG_BYELLOW "12." RESET " Request Refund\n");
        printf("  " FG_BWHITE "6." RESET " Add/Remove Wishlist      " FG_BCYAN "13." RESET " Edit Profile / Data\n");
        printf("  " FG_BWHITE "7." RESET " View Wishlist            " FG_BRED "14." RESET " Cancel Order\n");
        printf("                             " FG_BRED "0." RESET " Logout\n\n");

        int choice = readInt("Enter choice: ");
        switch (choice)
        {
        case 1:
            displayProducts();
            pauseToContinue();
            break;
        case 2:
            searchProductMenu();
            break;
        case 3:
            sortAndDisplayProducts();
            break;
        case 4:
        {
            int pid = readInt("Product ID : ");
            struct Product *p = searchProduct(pid);
            if (!p)
            {
                printError("Product ID not found.");
                pauseToContinue();
                break;
            }
            printf("  " FG_BGREEN "You have selected: " BOLD "%s" RESET "\n", p->name);
            int qty = readInt("Quantity   : ");
            addToCart(pid, qty);
            pauseToContinue();
            break;
        }
        case 5:
            displayCart();
            printf("\n  [1] Remove Item  [0] Back\n");
            if (readInt("Choice: ") == 1)
                reduceFromCart(readInt("Product ID: "), readInt("Qty: "));
            pauseToContinue();
            break;
        case 6:
            toggleWishlist(readInt("Product ID : "));
            pauseToContinue();
            break;
        case 7:
            displayWishlist();
            pauseToContinue();
            break;
        case 8:
            rateProduct();
            break;
        case 9:
            viewCustomerOrderHistory();
            break;
        case 10:
            viewProductDetails();
            break;
        case 11:
            checkout();
            break;
        case 12:
            requestRefund();
            break;
        case 13:
            showProfileEditInfo();
            break;
        case 14:
            customerCancelOrder();
            break;
        case 0:
            userLogout();
            return;
        default:
            printError("Invalid choice.");
            pauseToContinue();
        }
    }
}

/* ========================================================================= *
 * MAIN ENTRY POINT & SEEDING                                                *
 * ========================================================================= */

int main()
{
    for (int i = 0; i < TABLE_SIZE; i++)
        catalog[i] = NULL;

    ensureDataFolderExists();
    ensureFileExists("data/users.txt");
    ensureFileExists("data/products.txt");
    ensureFileExists("data/orders.txt");

    loadData();

    int productCount = 0;
    for (int i = 0; i < TABLE_SIZE; i++)
    {
        struct HashNode *curr = catalog[i];
        while (curr != NULL)
        {
            productCount++;
            curr = curr->next;
        }
    }

    if (productCount == 0)
    {
        insertProduct(101, "Logitech G Pro X Superlight", 14500, 30, 5, "Ultra-lightweight wireless gaming mouse engineered for pros.");
        insertProduct(102, "Keychron K2 V2 Mechanical", 9500, 45, 10, "75% layout wireless mechanical keyboard with Gateron Brown switches.");
        insertProduct(103, "LG UltraGear 27\" IPS 144Hz", 32000, 15, 0, "27-inch QHD gaming monitor with 1ms response time and G-Sync.");
        insertProduct(104, "Anker PowerLine+ USB-C 6ft", 1200, 200, 0, "Premium double-braided nylon fast charging Type-C cable.");
        insertProduct(105, "Sony WH-1000XM5 ANC", 38000, 10, 15, "Industry-leading noise canceling over-ear wireless headphones.");
        insertProduct(106, "Samsung 980 PRO 1TB NVMe", 11500, 40, 5, "PCIe Gen 4.0 x4 NVMe M.2 SSD for extreme transfer speeds.");
        insertProduct(107, "Cooler Master Notepal X3", 2500, 60, 0, "Ergonomic laptop cooling pad with 200mm blue LED fan.");
        insertProduct(108, "Apple Watch Series 9", 45000, 8, 0, "Advanced health features, crash detection, and brighter display.");
        insertProduct(109, "Logitech C920s Pro HD", 6500, 25, 10, "1080p webcam with privacy shutter and stereo audio.");
        insertProduct(110, "Wacom Intuos Pro Medium", 34000, 5, 0, "Professional digital drawing tablet with Pro Pen 2.");
    }

    while (1)
    {
        printBanner();
        printf("\n  " BOLD FG_BWHITE "SYSTEM LOGIN" RESET "\n\n");
        printf("  " FG_BWHITE "[1]" RESET " Customer Login\n");
        printf("  " FG_BWHITE "[2]" RESET " Customer Registration\n");
        printf("  " FG_BRED "[3]" RESET " Admin Login\n");
        printf("  " FG_WHITE "[0]" RESET " Exit System\n\n");
        printf("  " FG_BCYAN "[6]" RESET " See Team Members\n\n");

        int choice = readInt("Enter choice: ");

        if (choice == 1)
        {
            if (userLogin())
                customerPanel();
        }
        else if (choice == 2)
            userRegister();
        else if (choice == 3)
        {
            char pass[30];
            readString("Enter Admin Password: ", pass, 30);
            if (strcmp(pass, ADMIN_PASS) == 0)
            {
                printSuccess("Admin Access Granted.");
                adminPanel();
            }
            else
            {
                printError("Access Denied. Incorrect Password.");
                pauseToContinue();
            }
        }
        else if (choice == 6)
        {
            printSectionHeader("TEAM MEMBERS");
            printf("  " FG_BWHITE "1." RESET " Alif     " FG_BYELLOW "ID: 834" RESET " | " FG_BCYAN "System Architect & Project Lead" RESET "\n");
            printf("  " FG_BWHITE "2." RESET " Taseen   " FG_BYELLOW "ID: 300" RESET " | " FG_BCYAN "Persistence & UI/UX Engineer" RESET "\n");
            printf("  " FG_BWHITE "3." RESET " Yousha   " FG_BYELLOW "ID: 833" RESET " | " FG_BCYAN "Business Logic Engineer" RESET "\n");
            printf("  " FG_BWHITE "4." RESET " Tamjid   " FG_BYELLOW "ID: 814" RESET " | " FG_BCYAN "Backend & Security Engineer" RESET "\n");
            printf("  " FG_BWHITE "5." RESET " Maruf    " FG_BYELLOW "ID: 124" RESET " | " FG_BCYAN "Testing Support" RESET "\n");
            pauseToContinue();
        }
        else if (choice == 0)
        {
            saveData();
            freeAllMemory();
            printf("\n  " BG_DARK BOLD FG_BWHITE
                   "                                                                           \n"
                   "    Thank you for using Zippo!                                            \n"
                   "                                                                           \n" RESET "\n");
            exit(0);
        }
        else
        {
            printError("Invalid option.");
            pauseToContinue();
        }
    }
    return 0;
}