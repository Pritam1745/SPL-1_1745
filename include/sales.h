#ifndef SALES_H
#define SALES_H

#define MAX_CART_ITEMS 20

struct SaleItem {
    int product_index;
    int product_id;
    char product_name[50];
    double unit_cost;
    double unit_price;
    int quantity;
    double subtotal;
    double profit;
};

struct SaleRecord {
    int invoice_id;
    char date[20];
    char sold_by[10];
    int product_id;
    char product_name[50];
    int quantity;
    double unit_cost;
    double unit_price;
    double total_amount;
    double profit;
};

void sales_menu(int current_role);
void create_sale(int current_role);
void view_sales_history(int current_role);

#endif