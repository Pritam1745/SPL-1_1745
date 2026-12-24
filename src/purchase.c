#include <stdio.h>
#include <limits.h>
#include <time.h>
#include "../include/purchase.h"
#include "../include/product.h"
#include "../include/utils.h"

struct RestockCandidate {
    int product_index;
    int product_id;
    char product_name[50];
    int current_stock;
    int min_stock;
    int needed_qty;
    int suggested_qty;
    double unit_cost;
    double unit_price;
    double profit_per_unit;
    double roi_ratio;
};

static int purchase_parse_int(const char *str, int *out) {
    if (str[0] == '\0') {
        return 0;
    }

    int value = 0;
    for (int i = 0; str[i] != '\0'; i++) {
        if (str[i] < '0' || str[i] > '9') {
            return 0;
        }
        int digit = str[i] - '0';
        if (value > (INT_MAX - digit) / 10) {
            return 0;
        }
        value = value * 10 + digit;
    }

    *out = value;
    return 1;
}

static int purchase_parse_double(const char *str, double *out) {
    if (str[0] == '\0') {
        return 0;
    }

    double value = 0.0;
    double fraction = 1.0;
    int seen_dot = 0;
    int digit_count = 0;

    for (int i = 0; str[i] != '\0'; i++) {
        if (str[i] == '.') {
            if (seen_dot) {
                return 0;
            }
            seen_dot = 1;
            continue;
        }
        if (str[i] < '0' || str[i] > '9') {
            return 0;
        }
        digit_count++;
        int digit = str[i] - '0';
        if (!seen_dot) {
            value = value * 10.0 + digit;
        } else {
            fraction /= 10.0;
            value += digit * fraction;
        }
    }

    if (digit_count == 0) {
        return 0;
    }

    *out = value;
    return 1;
}

static void get_purchase_datetime(char *buffer, size_t size) {
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    if (t != NULL && strftime(buffer, size, "%Y-%m-%d %H:%M:%S", t) > 0) {
        return;
    }
    my_strcpy(buffer, "0000-00-00 00:00:00");
}

static int find_product_index(int product_id) {
    for (int i = 0; i < product_count; i++) {
        if (inventory[i].id == product_id) {
            return i;
        }
    }
    return -1;
}

static int get_next_purchase_id() {
    FILE *fp = fopen("data/purchases.txt", "r");
    if (fp == NULL) {
        return 2001;
    }

    int max_id = 2000;
    struct PurchaseRecord rec;
    while (fscanf(fp, "%d,%19[^,],%d,%49[^,],%d,%lf,%lf\n",
                  &rec.purchase_id,
                  rec.date,
                  &rec.product_id,
                  rec.product_name,
                  &rec.quantity,
                  &rec.unit_cost,
                  &rec.total_cost) == 7) {
        if (rec.purchase_id > max_id) {
            max_id = rec.purchase_id;
        }
    }
    fclose(fp);
    return max_id + 1;
}

static int append_purchase_record(int purchase_id, const char *date,
                                  int product_id, const char *product_name,
                                  int quantity, double unit_cost, double total_cost) {
    FILE *fp = fopen("data/purchases.txt", "a");
    if (fp == NULL) {
        printf("Error: Unable to open data/purchases.txt for writing!\n");
        return 0;
    }

    fprintf(fp, "%d,%s,%d,%s,%d,%.2f,%.2f\n",
            purchase_id, date, product_id, product_name,
            quantity, unit_cost, total_cost);
    fclose(fp);
    return 1;
}

// Sort candidates descending by ROI ratio (profit_per_unit / unit_cost)
static void sort_candidates_by_roi(struct RestockCandidate arr[], int count) {
    for (int i = 1; i < count; i++) {
        struct RestockCandidate key = arr[i];
        int j = i - 1;
        while (j >= 0 && arr[j].roi_ratio < key.roi_ratio) {
            arr[j + 1] = arr[j];
            j--;
        }
        arr[j + 1] = key;
    }
}

void restock_product() {
    printf("\n--- Restock Product (Purchase Entry) ---\n");
    if (product_count == 0) {
        printf("No products available in inventory.\n");
        return;
    }

    view_products();

    char input_buffer[30];
    printf("\nEnter Product ID to restock: ");
    read_string(input_buffer, sizeof(input_buffer));

    int product_id = 0;
    if (!purchase_parse_int(input_buffer, &product_id) || product_id <= 0) {
        printf("Error: Invalid Product ID!\n");
        return;
    }

    int idx = find_product_index(product_id);
    if (idx == -1) {
        printf("Error: Product ID %d not found!\n", product_id);
        return;
    }

    printf("Selected: %s | Current Stock: %d | Current Cost: %.2f\n",
           inventory[idx].name, inventory[idx].stock, inventory[idx].purchase_cost);

    printf("Enter Restock Quantity: ");
    read_string(input_buffer, sizeof(input_buffer));

    int qty = 0;
    if (!purchase_parse_int(input_buffer, &qty) || qty <= 0) {
        printf("Error: Quantity must be a positive number!\n");
        return;
    }

    double unit_cost = inventory[idx].purchase_cost;
    printf("Enter Unit Purchase Cost (press Enter to keep %.2f): ", unit_cost);
    read_string(input_buffer, sizeof(input_buffer));

    if (input_buffer[0] != '\0') {
        double new_cost = 0.0;
        if (!purchase_parse_double(input_buffer, &new_cost) || new_cost <= 0) {
            printf("Error: Purchase cost must be a positive number!\n");
            return;
        }
        unit_cost = new_cost;
    }

    double total_cost = qty * unit_cost;
    printf("\nPurchase Summary: %d x %s @ %.2f = %.2f\n",
           qty, inventory[idx].name, unit_cost, total_cost);
    printf("Confirm purchase? (y/n): ");
    read_string(input_buffer, sizeof(input_buffer));

    if (input_buffer[0] != 'y' && input_buffer[0] != 'Y') {
        printf("Purchase cancelled.\n");
        return;
    }

    int purchase_id = get_next_purchase_id();
    char date[20];
    get_purchase_datetime(date, sizeof(date));

    if (!append_purchase_record(purchase_id, date,
                                inventory[idx].id, inventory[idx].name,
                                qty, unit_cost, total_cost)) {
        printf("Purchase aborted because record could not be saved.\n");
        return;
    }

    inventory[idx].stock += qty;
    inventory[idx].purchase_cost = unit_cost;
    save_products_to_file();

    printf("\n[PO #%d] Restocked %d unit(s) of '%s'. New stock: %d | Total Cost: %.2f\n",
           purchase_id, qty, inventory[idx].name, inventory[idx].stock, total_cost);
}

void view_purchase_history() {
    printf("\n--- Purchase History ---\n");
    FILE *fp = fopen("data/purchases.txt", "r");
    if (fp == NULL) {
        printf("No purchases recorded yet.\n");
        return;
    }

    printf("=========================================================================================\n");
    printf("%-7s | %-19s | %-4s | %-15s | %-4s | %-9s | %-10s\n",
           "PO ID", "Date", "ID", "Product", "Qty", "Unit Cost", "Total");
    printf("=========================================================================================\n");

    struct PurchaseRecord rec;
    int record_count = 0;
    int total_units = 0;
    double total_spend = 0.0;

    while (fscanf(fp, "%d,%19[^,],%d,%49[^,],%d,%lf,%lf\n",
                  &rec.purchase_id,
                  rec.date,
                  &rec.product_id,
                  rec.product_name,
                  &rec.quantity,
                  &rec.unit_cost,
                  &rec.total_cost) == 7) {
        printf("#%-6d | %-19s | %-4d | %-15s | %-4d | %-9.2f | %-10.2f\n",
               rec.purchase_id,
               rec.date,
               rec.product_id,
               rec.product_name,
               rec.quantity,
               rec.unit_cost,
               rec.total_cost);
        record_count++;
        total_units += rec.quantity;
        total_spend += rec.total_cost;
    }
    fclose(fp);

    if (record_count == 0) {
        printf("No purchases recorded yet.\n");
    }

    printf("=========================================================================================\n");
    printf("Total Units Restocked: %d | Total Purchase Spend: %.2f\n",
           total_units, total_spend);
}

// Greedy heuristic inspired by Fractional Knapsack: prioritizes low-stock items by ROI
void suggest_restock_greedy() {
    printf("\n--- Smart Restock Optimizer (Greedy Algorithm) ---\n");
    if (product_count == 0) {
        printf("No products available in inventory.\n");
        return;
    }

    struct RestockCandidate candidates[100];
    int count = 0;

    for (int i = 0; i < product_count; i++) {
        if (inventory[i].stock <= inventory[i].min_stock) {
            double profit = inventory[i].price - inventory[i].purchase_cost;
            if (inventory[i].purchase_cost <= 0 || profit <= 0) {
                continue;
            }

            // Target stock level = 2x minimum threshold (at least 5 units if min_stock is 0)
            int target_stock = (inventory[i].min_stock > 0) ? (inventory[i].min_stock * 2) : 5;
            int needed = target_stock - inventory[i].stock;
            if (needed <= 0) {
                needed = 1;
            }

            candidates[count].product_index = i;
            candidates[count].product_id = inventory[i].id;
            my_strcpy(candidates[count].product_name, inventory[i].name);
            candidates[count].current_stock = inventory[i].stock;
            candidates[count].min_stock = inventory[i].min_stock;
            candidates[count].needed_qty = needed;
            candidates[count].suggested_qty = 0;
            candidates[count].unit_cost = inventory[i].purchase_cost;
            candidates[count].unit_price = inventory[i].price;
            candidates[count].profit_per_unit = profit;
            candidates[count].roi_ratio = profit / inventory[i].purchase_cost;
            count++;
        }
    }

    if (count == 0) {
        printf("All profitable products have sufficient stock. No restock needed right now!\n");
        return;
    }

    char input_buffer[30];
    printf("Enter available restock budget: ");
    read_string(input_buffer, sizeof(input_buffer));

    double budget = 0.0;
    if (!purchase_parse_double(input_buffer, &budget) || budget <= 0) {
        printf("Error: Budget must be a positive number!\n");
        return;
    }

    sort_candidates_by_roi(candidates, count);

    double remaining = budget;
    double total_cost = 0.0;
    double expected_profit = 0.0;
    int selected_items = 0;

    printf("\n=============================================================================================\n");
    printf("%-4s | %-15s | %-5s | %-6s | %-8s | %-7s | %-7s | %-10s | %-9s\n",
           "ID", "Product", "Stock", "Need", "Cost", "ROI(%)", "Buy Qty", "Spend", "Est.Prof");
    printf("=============================================================================================\n");

    for (int i = 0; i < count; i++) {
        int can_buy = (int)((remaining + 1e-9) / candidates[i].unit_cost);
        if (can_buy > candidates[i].needed_qty) {
            can_buy = candidates[i].needed_qty;
        }
        if (can_buy < 0) {
            can_buy = 0;
        }

        double spend = can_buy * candidates[i].unit_cost;
        double est_profit = can_buy * candidates[i].profit_per_unit;

        if (can_buy > 0 && spend <= remaining + 1e-9) {
            candidates[i].suggested_qty = can_buy;
            remaining -= spend;
            if (remaining < 0.0) {
                remaining = 0.0;
            }
            total_cost += spend;
            expected_profit += est_profit;
            selected_items++;
        }

        printf("%-4d | %-15s | %-5d | %-6d | %-8.2f | %-7.2f | %-7d | %-10.2f | %-9.2f\n",
               candidates[i].product_id,
               candidates[i].product_name,
               candidates[i].current_stock,
               candidates[i].needed_qty,
               candidates[i].unit_cost,
               candidates[i].roi_ratio * 100.0,
               candidates[i].suggested_qty,
               candidates[i].suggested_qty * candidates[i].unit_cost,
               candidates[i].suggested_qty * candidates[i].profit_per_unit);
    }

    printf("=============================================================================================\n");
    printf("Budget: %.2f | Planned Spend: %.2f | Remaining: %.2f | Est. Profit: %.2f\n",
           budget, total_cost, remaining, expected_profit);

    if (selected_items == 0) {
        printf("Budget is too low to purchase even 1 unit of any low-stock item.\n");
        return;
    }

    printf("\nExecute all suggested restock orders now? (y/n): ");
    read_string(input_buffer, sizeof(input_buffer));
    if (input_buffer[0] != 'y' && input_buffer[0] != 'Y') {
        printf("No orders were placed.\n");
        return;
    }

    char date[20];
    get_purchase_datetime(date, sizeof(date));
    int next_po_id = get_next_purchase_id();
    int executed = 0;

    for (int i = 0; i < count; i++) {
        if (candidates[i].suggested_qty <= 0) {
            continue;
        }

        int idx = candidates[i].product_index;
        int qty = candidates[i].suggested_qty;
        double spend = qty * candidates[i].unit_cost;

        if (!append_purchase_record(next_po_id, date,
                                    inventory[idx].id, inventory[idx].name,
                                    qty, candidates[i].unit_cost, spend)) {
            printf("Warning: Stopped saving orders due to file write error.\n");
            break;
        }

        inventory[idx].stock += qty;
        next_po_id++;
        executed++;
    }

    if (executed > 0) {
        save_products_to_file();
        printf("Successfully executed %d restock order(s) and updated inventory!\n", executed);
    }
}

void purchase_menu() {
    char input_buffer[10];
    int choice = 0;

    while (1) {
        printf("\n--- Purchase Management (Admin Only) ---\n");
        printf("1. Restock Product (Manual PO)\n");
        printf("2. View Purchase History\n");
        printf("3. Smart Restock Suggestion (Greedy Algorithm)\n");
        printf("4. Back to Main Menu\n");
        printf("Enter choice (1-4): ");

        read_string(input_buffer, sizeof(input_buffer));
        if (!purchase_parse_int(input_buffer, &choice)) {
            choice = -1;
        }

        if (choice == 1) {
            restock_product();
        } else if (choice == 2) {
            view_purchase_history();
        } else if (choice == 3) {
            suggest_restock_greedy();
        } else if (choice == 4) {
            break;
        } else {
            printf("Invalid choice! Please enter 1-4.\n");
        }
    }
}