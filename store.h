#ifndef STORE_H
#define STORE_H
#define MAX_CARTS 10
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Batch {
    int id;
    int qty; 
    int unit_cost;
    struct Batch *next; //Pointer to the next batch in the linked list
} Batch;
typedef struct Product {
    char id[16];
    char name[32];
    int price;
    Batch *head, *tail; //Head and tail of the batch linked list
    struct Product *next; //Pointer to the next product in the linked list
} Product;
typedef struct CartItem {
    Product *pid;
    int qty;
    struct CartItem *next;
} CartItem;

typedef struct Cart{
    int active;
    char id[16];
    CartItem *items;
} Cart;
typedef struct Store { //not a table, entire database
    Product *products;
    int next_batch_id; //auto-increment counter (like Django primary key generator)
    int revenue; //Total revenue
    int cogs; //Cost of goods sold (at what price the store bought the product)
    int gift_cost;
    Cart carts[MAX_CARTS];
    Product *promo_a, *promo_b;
    int promo_n;
    int promo_p;
} Store;


//public functions main.c can call
void store_init(Store *s);
void store_free(Store *s);
void cmd_import(Store *s, const char *filename);
void cmd_price(Store *s, const char *pid, int price);
void cmd_query(const Store *s, const char *pid);
void cmd_report(const Store *s);
void cmd_cart(Store *s, const char *cid);
void cmd_add(Store *s, const char *cid, const char *pid, int qty);
void cmd_checkout(Store *s, const char *cid);
void cmd_promo(Store *s, const char *promo_a, int promo_n, const char *promo_b, int promo_p);
void cmd_save(Store *s, const char *filename);
void cmd_load(Store *s, const char *filename);
#endif