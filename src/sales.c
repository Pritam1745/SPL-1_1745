#include <stdio.h>
#include <time.h>
#include "../include/sales.h"
#include "../include/product.h"
#include "../include/auth.h"
#include "../include/utils.h"

static void get_current_datetime(char *buffer, size_t size) {
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    if (t != NULL && strftime(buffer, size, "%Y-%m-%d %H:%M:%S", t) > 0) {
        return;
    }
    my_strcpy(buffer, "0000-00-00 00:00:00");
}

static int find_inventory_index(int product_id) {
    for (int i = 0; i < product_count; i++) {
        if (inventory[i].id == product_id) {
            return i;
        }
    }
    return -1;
}

static int find_cart_index(struct SaleItem cart[], int cart_count, int product_id) {
    for (int i = 0; i < cart_count; i++) {
        if (cart[i].product_id == product_id) {
            return i;
        }
    }
    return -1;
}

// Parses both legacy 10-field rows and new 12-field rows (with discount & VAT)
int parse_sale_record(const char *line, struct SaleRecord *rec) {
    int parsed = sscanf(line, "%d,%19[^,],%9[^,],%d,%49[^,],%d,%lf,%lf,%lf,%lf,%lf,%lf",
                        &rec->invoice_id,
                        rec->date,
                        rec->sold_by,
                        &rec->product_id,
                        rec->product_name,
                        &rec->quantity,
                        &rec->unit_cost,
                        &rec->unit_price,
                        &rec->total_amount,
                        &rec->profit,
                        &rec->discount_amount,
                        &rec->vat_amount);
    if (parsed == 10) {
        rec->discount_amount = 0.0;
        rec->vat_amount = 0.0;
        return 1;
    }
    if (parsed == 12) {
        return 1;
    }
    return 0;
}

static int get_next_invoice_id() {
    FILE *fp = fopen("data/sales.txt", "r");
    if (fp == NULL) {
        return 1001;
    }

    int max_id = 1000;
    struct SaleRecord rec;
    char line[300];
    while (fgets(line, sizeof(line), fp) != NULL) {
        if (parse_sale_record(line, &rec) && rec.invoice_id > max_id) {
            max_id = rec.invoice_id;
        }
    }
    fclose(fp);
    return max_id + 1;
}

static int append_sale_records(int invoice_id, const char *date, const char *sold_by,
                               struct SaleItem cart[], int cart_count) {
    FILE *fp = fopen("data/sales.txt", "a");
    if (fp == NULL) {
        printf("Error: Unable to open data/sales.txt for writing!\n");
        return 0;
    }

    for (int i = 0; i < cart_count; i++) {
        fprintf(fp, "%d,%s,%s,%d,%s,%d,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f\n",
                invoice_id,
                date,
                sold_by,
                cart[i].product_id,
                cart[i].product_name,
                cart[i].quantity,
                cart[i].unit_cost,
                cart[i].unit_price,
                cart[i].net_amount,
                cart[i].profit,
                cart[i].discount_amount,
                cart[i].vat_amount);
    }
    fclose(fp);
    return 1;
}

static void print_invoice(int invoice_id, const char *date, const char *sold_by,
                          struct SaleItem cart[], int cart_count,
                          double raw_subtotal, double discount_pct, double discount_total,
                          double taxable_amount, double vat_pct, double vat_total,
                          double grand_total) {
    printf("\n====================================================================\n");
    printf("                      STOCKMATE SALES INVOICE                       \n");
    printf("====================================================================\n");
    printf("Invoice ID : #%d\n", invoice_id);
    printf("Date/Time  : %s\n", date);
    printf("Served By  : %s\n", sold_by);
    printf("--------------------------------------------------------------------\n");
    printf("%-6s | %-20s | %-6s | %-10s | %-10s\n",
           "ID", "Product", "Qty", "Price", "Subtotal");
    printf("--------------------------------------------------------------------\n");

    for (int i = 0; i < cart_count; i++) {
        printf("%-6d | %-20.20s | %-6d | %-10.2f | %-10.2f\n",
               cart[i].product_id,
               cart[i].product_name,
               cart[i].quantity,
               cart[i].unit_price,
               cart[i].subtotal);
    }

    printf("--------------------------------------------------------------------\n");
    printf("Subtotal               : %.2f\n", raw_subtotal);
    printf("Discount (%5.1f%%)      : -%.2f\n", discount_pct, discount_total);
    printf("Taxable Amount         : %.2f\n", taxable_amount);
    printf("VAT      (%5.1f%%)      : +%.2f\n", vat_pct, vat_total);
    printf("--------------------------------------------------------------------\n");
    printf("GRAND TOTAL (Payable)  : %.2f\n", grand_total);
    printf("====================================================================\n");
}

void create_sale(int current_role) {
    printf("\n--- New Sale & Billing ---\n");
    if (product_count == 0) {
        printf("No products available for sale.\n");
        return;
    }

    view_products();

    struct SaleItem cart[MAX_CART_ITEMS];
    int cart_count = 0;
    char input_buffer[30];

    while (1) {
        printf("\nEnter Product ID to add (0 to finish/cancel): ");
        read_string(input_buffer, sizeof(input_buffer));

        int product_id = 0;
        if (!parse_int(input_buffer, &product_id)) {
            printf("Error: Please enter a valid numeric Product ID.\n");
            continue;
        }

        if (product_id == 0) {
            break;
        }

        int inv_idx = find_inventory_index(product_id);
        if (inv_idx == -1) {
            printf("Error: Product ID %d not found!\n", product_id);
            continue;
        }

        int cart_idx = find_cart_index(cart, cart_count, product_id);
        int already_in_cart = (cart_idx != -1) ? cart[cart_idx].quantity : 0;
        int available = inventory[inv_idx].stock - already_in_cart;

        if (available <= 0) {
            printf("Error: '%s' is out of stock (Available: 0, Already in cart: %d).\n",
                   inventory[inv_idx].name, already_in_cart);
            continue;
        }

        if (cart_idx == -1 && cart_count >= MAX_CART_ITEMS) {
            printf("Error: Cart limit (%d items) reached. Enter 0 to finish.\n", MAX_CART_ITEMS);
            continue;
        }

        printf("Selected: %s | Price: %.2f | Available: %d\n",
               inventory[inv_idx].name, inventory[inv_idx].price, available);
        printf("Enter Quantity: ");
        read_string(input_buffer, sizeof(input_buffer));

        int qty = 0;
        if (!parse_int(input_buffer, &qty) || qty <= 0) {
            printf("Error: Quantity must be a positive number!\n");
            continue;
        }

        if (qty > available) {
            printf("Error: Insufficient stock! Only %d more unit(s) available.\n", available);
            continue;
        }

        if (cart_idx != -1) {
            cart[cart_idx].quantity += qty;
            cart[cart_idx].subtotal = cart[cart_idx].quantity * cart[cart_idx].unit_price;
            printf("-> Updated '%s' quantity in cart to %d.\n",
                   cart[cart_idx].product_name, cart[cart_idx].quantity);
        } else {
            cart[cart_count].product_index = inv_idx;
            cart[cart_count].product_id = inventory[inv_idx].id;
            my_strcpy(cart[cart_count].product_name, inventory[inv_idx].name);
            cart[cart_count].unit_cost = inventory[inv_idx].purchase_cost;
            cart[cart_count].unit_price = inventory[inv_idx].price;
            cart[cart_count].quantity = qty;
            cart[cart_count].subtotal = qty * inventory[inv_idx].price;
            cart[cart_count].discount_amount = 0.0;
            cart[cart_count].net_amount = 0.0;
            cart[cart_count].vat_amount = 0.0;
            cart[cart_count].profit = 0.0;
            cart_count++;
            printf("-> Added %d x '%s' to cart.\n", qty, inventory[inv_idx].name);
        }
    }

    if (cart_count == 0) {
        printf("Sale cancelled (cart is empty).\n");
        return;
    }

    double raw_subtotal = 0.0;
    double total_cogs = 0.0;
    printf("\n--- Cart Summary ---\n");
    for (int i = 0; i < cart_count; i++) {
        printf("%d. %s x %d = %.2f\n",
               i + 1, cart[i].product_name, cart[i].quantity, cart[i].subtotal);
        raw_subtotal += cart[i].subtotal;
        total_cogs += (cart[i].unit_cost * cart[i].quantity);
    }
    printf("Cart Subtotal: %.2f\n\n", raw_subtotal);

    double discount_pct = 0.0;
    while (1) {
        printf("Enter Discount %% (0-100, press Enter for 0): ");
        read_string(input_buffer, sizeof(input_buffer));
        if (input_buffer[0] == '\0') {
            discount_pct = 0.0;
            break;
        }
        if (parse_double(input_buffer, &discount_pct) && discount_pct <= 100.0) {
            break;
        }
        printf("Error: Discount must be between 0 and 100!\n");
    }

    double vat_pct = 5.0;
    while (1) {
        printf("Enter VAT %% (0-100, press Enter for 5%%): ");
        read_string(input_buffer, sizeof(input_buffer));
        if (input_buffer[0] == '\0') {
            vat_pct = 5.0;
            break;
        }
        if (parse_double(input_buffer, &vat_pct) && vat_pct <= 100.0) {
            break;
        }
        printf("Error: VAT must be between 0 and 100!\n");
    }

    double discount_total = raw_subtotal * (discount_pct / 100.0);
    double taxable_amount = raw_subtotal - discount_total;
    double vat_total = taxable_amount * (vat_pct / 100.0);
    double grand_total = taxable_amount + vat_total;

    for (int i = 0; i < cart_count; i++) {
        cart[i].discount_amount = cart[i].subtotal * (discount_pct / 100.0);
        cart[i].net_amount = cart[i].subtotal - cart[i].discount_amount;
        cart[i].vat_amount = cart[i].net_amount * (vat_pct / 100.0);
        cart[i].profit = cart[i].net_amount - (cart[i].unit_cost * cart[i].quantity);
    }

    printf("\nSubtotal               : %.2f\n", raw_subtotal);
    printf("Discount (%5.1f%%)      : -%.2f\n", discount_pct, discount_total);
    printf("Taxable Amount         : %.2f\n", taxable_amount);
    printf("VAT      (%5.1f%%)      : +%.2f\n", vat_pct, vat_total);
    printf("Total Payable          : %.2f\n", grand_total);
    if (taxable_amount < total_cogs) {
        printf("[Warning] Discount causes a net loss of %.2f on this sale!\n",
               total_cogs - taxable_amount);
    }

    printf("\nConfirm sale and generate invoice? (y/n): ");
    read_string(input_buffer, sizeof(input_buffer));
    if (input_buffer[0] != 'y' && input_buffer[0] != 'Y') {
        printf("Sale cancelled. Stock was not changed.\n");
        return;
    }

    int invoice_id = get_next_invoice_id();
    char date[20];
    get_current_datetime(date, sizeof(date));
    const char *sold_by = (current_role == ROLE_ADMIN) ? "Admin" : "Staff";

    if (!append_sale_records(invoice_id, date, sold_by, cart, cart_count)) {
        printf("Sale aborted because record could not be saved.\n");
        return;
    }

    for (int i = 0; i < cart_count; i++) {
        int idx = cart[i].product_index;
        inventory[idx].stock -= cart[i].quantity;
    }
    save_products_to_file();

    print_invoice(invoice_id, date, sold_by, cart, cart_count,
                  raw_subtotal, discount_pct, discount_total,
                  taxable_amount, vat_pct, vat_total, grand_total);

    for (int i = 0; i < cart_count; i++) {
        int idx = cart[i].product_index;
        if (inventory[idx].stock <= inventory[idx].min_stock) {
            printf("[LOW STOCK ALERT] %s (ID %d) remaining stock: %d (Min: %d)\n",
                   inventory[idx].name,
                   inventory[idx].id,
                   inventory[idx].stock,
                   inventory[idx].min_stock);
        }
    }
}

void view_sales_history(int current_role) {
    printf("\n--- Sales History ---\n");
    FILE *fp = fopen("data/sales.txt", "r");
    if (fp == NULL) {
        printf("No sales recorded yet.\n");
        return;
    }

    int is_admin = (current_role == ROLE_ADMIN);
    if (is_admin) {
        printf("==============================================================================================\n");
        printf("%-7s | %-10s | %-5s | %-14s | %-3s | %-7s | %-7s | %-9s | %-8s\n",
               "Invoice", "Date", "Role", "Product", "Qty", "Disc", "VAT", "Billed", "Profit");
        printf("==============================================================================================\n");
    } else {
        printf("===================================================================================\n");
        printf("%-7s | %-10s | %-5s | %-14s | %-3s | %-7s | %-7s | %-9s\n",
               "Invoice", "Date", "Role", "Product", "Qty", "Disc", "VAT", "Billed");
        printf("===================================================================================\n");
    }

    struct SaleRecord rec;
    char line[300];
    int record_count = 0;
    int total_units = 0;
    double total_discount = 0.0;
    double total_vat = 0.0;
    double total_revenue = 0.0;
    double total_profit = 0.0;

    while (fgets(line, sizeof(line), fp) != NULL) {
        if (!parse_sale_record(line, &rec)) {
            continue;
        }
        double billed = rec.total_amount + rec.vat_amount;
        if (is_admin) {
            printf("#%-6d | %-10.10s | %-5s | %-14.14s | %-3d | %-7.2f | %-7.2f | %-9.2f | %-8.2f\n",
                   rec.invoice_id,
                   rec.date,
                   rec.sold_by,
                   rec.product_name,
                   rec.quantity,
                   rec.discount_amount,
                   rec.vat_amount,
                   billed,
                   rec.profit);
        } else {
            printf("#%-6d | %-10.10s | %-5s | %-14.14s | %-3d | %-7.2f | %-7.2f | %-9.2f\n",
                   rec.invoice_id,
                   rec.date,
                   rec.sold_by,
                   rec.product_name,
                   rec.quantity,
                   rec.discount_amount,
                   rec.vat_amount,
                   billed);
        }
        record_count++;
        total_units += rec.quantity;
        total_discount += rec.discount_amount;
        total_vat += rec.vat_amount;
        total_revenue += rec.total_amount;
        total_profit += rec.profit;
    }
    fclose(fp);

    if (record_count == 0) {
        printf("No sales recorded yet.\n");
    }

    if (is_admin) {
        printf("==============================================================================================\n");
        printf("Units: %d | Disc: %.2f | Net Rev: %.2f | VAT: %.2f | Billed: %.2f | Profit: %.2f\n",
               total_units, total_discount, total_revenue, total_vat,
               total_revenue + total_vat, total_profit);
    } else {
        printf("===================================================================================\n");
        printf("Units: %d | Disc: %.2f | Net Rev: %.2f | VAT: %.2f | Billed: %.2f\n",
               total_units, total_discount, total_revenue, total_vat,
               total_revenue + total_vat);
    }
}

void sales_menu(int current_role) {
    char input_buffer[10];
    int choice = 0;

    while (1) {
        printf("\n--- Sales & Billing ---\n");
        printf("1. New Sale (Create Invoice)\n");
        printf("2. View Sales History\n");
        printf("3. Back to Main Menu\n");
        printf("Enter choice (1-3): ");

        read_string(input_buffer, sizeof(input_buffer));
        if (!parse_int(input_buffer, &choice)) {
            choice = -1;
        }

        if (choice == 1) {
            create_sale(current_role);
        } else if (choice == 2) {
            view_sales_history(current_role);
        } else if (choice == 3) {
            break;
        } else {
            printf("Invalid choice! Please enter 1-3.\n");
        }
    }
}