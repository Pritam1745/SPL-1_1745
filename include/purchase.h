#ifndef PURCHASE_H
#define PURCHASE_H

struct PurchaseRecord {
    int purchase_id;
    char date[20];
    int product_id;
    char product_name[50];
    int quantity;
    double unit_cost;
    double total_cost;
};

void purchase_menu();
void restock_product();
void view_purchase_history();
void suggest_restock_greedy();

#endif