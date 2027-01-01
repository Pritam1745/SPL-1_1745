#include <stdio.h>
#include <time.h>
#include "../include/reports.h"
#include "../include/product.h"
#include "../include/sales.h"
#include "../include/purchase.h"
#include "../include/supplier.h"
#include "../include/utils.h"

#define MAX_TRACKED_INVOICES 1000
#define MAX_REPORT_ITEMS 100

struct ProductPerf {
    int product_id;
    char product_name[50];
    int units_sold;
    double revenue;
    double profit;
};

struct CategoryStat {
    char category[30];
    int sku_count;
    int total_units;
    int low_stock_count;
    double cost_value;
    double retail_value;
};

static void get_today_date(char *buffer, size_t size) {
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    if (t != NULL && strftime(buffer, size, "%Y-%m-%d", t) > 0) {
        return;
    }
    my_strcpy(buffer, "0000-00-00");
}

static int is_valid_date_format(const char *s) {
    if (my_strlen(s) != 10) {
        return 0;
    }
    if (s[4] != '-' || s[7] != '-') {
        return 0;
    }
    int digit_positions[8] = {0, 1, 2, 3, 5, 6, 8, 9};
    for (int i = 0; i < 8; i++) {
        char c = s[digit_positions[i]];
        if (c < '0' || c > '9') {
            return 0;
        }
    }
    int month = (s[5] - '0') * 10 + (s[6] - '0');
    int day = (s[8] - '0') * 10 + (s[9] - '0');
    if (month < 1 || month > 12 || day < 1 || day > 31) {
        return 0;
    }
    return 1;
}

static int date_prefix_matches(const char *datetime, const char *date) {
    if (my_strlen(datetime) < 10 || my_strlen(date) < 10) {
        return 0;
    }
    for (int i = 0; i < 10; i++) {
        if (datetime[i] != date[i]) {
            return 0;
        }
    }
    return 1;
}

static void sort_perf_descending(struct ProductPerf arr[], int count, int sort_by) {
    for (int i = 1; i < count; i++) {
        struct ProductPerf key = arr[i];
        int j = i - 1;

        while (j >= 0) {
            int swap_needed = 0;
            if (sort_by == 1) {
                swap_needed = (arr[j].profit < key.profit);
            } else if (sort_by == 2) {
                swap_needed = (arr[j].revenue < key.revenue);
            } else {
                swap_needed = (arr[j].units_sold < key.units_sold);
            }

            if (!swap_needed) {
                break;
            }
            arr[j + 1] = arr[j];
            j--;
        }
        arr[j + 1] = key;
    }
}

static void sort_categories_by_cost(struct CategoryStat arr[], int count) {
    for (int i = 1; i < count; i++) {
        struct CategoryStat key = arr[i];
        int j = i - 1;
        while (j >= 0 && arr[j].cost_value < key.cost_value) {
            arr[j + 1] = arr[j];
            j--;
        }
        arr[j + 1] = key;
    }
}

void financial_summary_report() {
    int seen_invoices[MAX_TRACKED_INVOICES];
    int unique_invoices = 0;
    int total_sale_items = 0;
    int total_units_sold = 0;
    double total_revenue = 0.0;
    double total_cogs = 0.0;
    double gross_profit = 0.0;

    int admin_units = 0;
    double admin_revenue = 0.0;
    int staff_units = 0;
    double staff_revenue = 0.0;
    double total_discount = 0.0;
    double total_vat = 0.0;

    FILE *sfp = fopen("data/sales.txt", "r");
    if (sfp != NULL) {
        struct SaleRecord srec;
        char line[300];
        while (fgets(line, sizeof(line), sfp) != NULL) {
            if (!parse_sale_record(line, &srec)) {
                continue;
            }
            total_discount += srec.discount_amount;
            total_vat += srec.vat_amount;

            int found = 0;
            for (int i = 0; i < unique_invoices; i++) {
                if (seen_invoices[i] == srec.invoice_id) {
                    found = 1;
                    break;
                }
            }
            if (!found && unique_invoices < MAX_TRACKED_INVOICES) {
                seen_invoices[unique_invoices++] = srec.invoice_id;
            }

            total_sale_items++;
            total_units_sold += srec.quantity;
            total_revenue += srec.total_amount;
            total_cogs += (srec.unit_cost * srec.quantity);
            gross_profit += srec.profit;

            if (my_strcmp(srec.sold_by, "Admin") == 0) {
                admin_units += srec.quantity;
                admin_revenue += srec.total_amount;
            } else {
                staff_units += srec.quantity;
                staff_revenue += srec.total_amount;
            }
        }
        fclose(sfp);
    }

    int purchase_orders = 0;
    int total_units_bought = 0;
    double total_purchase_spend = 0.0;

    FILE *pfp = fopen("data/purchases.txt", "r");
    if (pfp != NULL) {
        struct PurchaseRecord prec;
        while (fscanf(pfp, "%d,%19[^,],%d,%49[^,],%d,%lf,%lf\n",
                      &prec.purchase_id,
                      prec.date,
                      &prec.product_id,
                      prec.product_name,
                      &prec.quantity,
                      &prec.unit_cost,
                      &prec.total_cost) == 7) {
            purchase_orders++;
            total_units_bought += prec.quantity;
            total_purchase_spend += prec.total_cost;
        }
        fclose(pfp);
    }

    int total_stock_units = 0;
    int low_stock_skus = 0;
    double stock_cost_value = 0.0;
    double stock_retail_value = 0.0;

    for (int i = 0; i < product_count; i++) {
        total_stock_units += inventory[i].stock;
        stock_cost_value += (inventory[i].stock * inventory[i].purchase_cost);
        stock_retail_value += (inventory[i].stock * inventory[i].price);
        if (inventory[i].stock <= inventory[i].min_stock) {
            low_stock_skus++;
        }
    }

    double margin_pct = (total_revenue > 0.0) ? ((gross_profit / total_revenue) * 100.0) : 0.0;
    double net_cash_flow = total_revenue - total_purchase_spend;
    double potential_profit = stock_retail_value - stock_cost_value;

    printf("\n============================================================\n");
    printf("              STOCKMATE FINANCIAL SUMMARY REPORT            \n");
    printf("============================================================\n");
    printf("[SALES PERFORMANCE]\n");
    printf("  Total Invoices      : %d (%d line item(s))\n", unique_invoices, total_sale_items);
    printf("  Total Units Sold    : %d\n", total_units_sold);
    printf("  Total Discounts     : %.2f\n", total_discount);
    printf("  Total Revenue (Net) : %.2f\n", total_revenue);
    printf("  VAT Collected       : %.2f\n", total_vat);
    printf("  Total Billed        : %.2f\n", total_revenue + total_vat);
    printf("  Cost of Goods Sold  : %.2f\n", total_cogs);
    printf("  Gross Profit        : %.2f (Margin: %.2f%%)\n", gross_profit, margin_pct);
    printf("------------------------------------------------------------\n");
    printf("[SALES BY ROLE]\n");
    printf("  Admin               : %d unit(s) | %.2f\n", admin_units, admin_revenue);
    printf("  Staff               : %d unit(s) | %.2f\n", staff_units, staff_revenue);
    printf("------------------------------------------------------------\n");
    printf("[PURCHASES & CASH FLOW]\n");
    printf("  Total PO Records    : %d\n", purchase_orders);
    printf("  Total Units Bought  : %d\n", total_units_bought);
    printf("  Total Purchase Spend: %.2f\n", total_purchase_spend);
    printf("  Net Cash Flow       : %.2f (Revenue - Spend)\n", net_cash_flow);
    printf("------------------------------------------------------------\n");
    printf("[CURRENT INVENTORY VALUATION]\n");
    printf("  Active Products     : %d (Low Stock: %d)\n", product_count, low_stock_skus);
    printf("  Total Units in Stock: %d\n", total_stock_units);
    printf("  Inventory at Cost   : %.2f\n", stock_cost_value);
    printf("  Potential Retail    : %.2f\n", stock_retail_value);
    printf("  Potential Profit    : %.2f\n", potential_profit);
    printf("============================================================\n");
}

void product_performance_report() {
    printf("\n--- Product-wise Sales Performance ---\n");
    FILE *fp = fopen("data/sales.txt", "r");
    if (fp == NULL) {
        printf("No sales recorded yet.\n");
        return;
    }

    printf("Sort By:\n");
    printf("1. Highest Profit\n");
    printf("2. Highest Revenue\n");
    printf("3. Most Units Sold\n");
    printf("Enter choice (1-3): ");

    char input_buffer[10];
    int sort_by = 0;
    read_string(input_buffer, sizeof(input_buffer));
    if (!parse_int(input_buffer, &sort_by) || sort_by < 1 || sort_by > 3) {
        printf("Invalid choice! Returning to Reports Menu.\n");
        fclose(fp);
        return;
    }

    struct ProductPerf list[MAX_REPORT_ITEMS];
    int count = 0;
    int skipped = 0;
    struct SaleRecord rec;
    char line[300];

    while (fgets(line, sizeof(line), fp) != NULL) {
        if (!parse_sale_record(line, &rec)) {
            continue;
        }

        int idx = -1;
        for (int i = 0; i < count; i++) {
            if (list[i].product_id == rec.product_id) {
                idx = i;
                break;
            }
        }

        if (idx == -1) {
            if (count >= MAX_REPORT_ITEMS) {
                skipped++;
                continue;
            }
            list[count].product_id = rec.product_id;
            my_strcpy(list[count].product_name, rec.product_name);
            list[count].units_sold = rec.quantity;
            list[count].revenue = rec.total_amount;
            list[count].profit = rec.profit;
            count++;
        } else {
            my_strcpy(list[idx].product_name, rec.product_name);
            list[idx].units_sold += rec.quantity;
            list[idx].revenue += rec.total_amount;
            list[idx].profit += rec.profit;
        }
    }
    fclose(fp);

    if (count == 0) {
        printf("No sales data available to rank.\n");
        return;
    }

    sort_perf_descending(list, count, sort_by);

    printf("\n=================================================================================\n");
    printf("%-4s | %-4s | %-18s | %-6s | %-10s | %-10s | %-8s\n",
           "Rank", "ID", "Product", "Units", "Revenue", "Profit", "Margin%");
    printf("=================================================================================\n");

    for (int i = 0; i < count; i++) {
        double margin = (list[i].revenue > 0.0)
                        ? ((list[i].profit / list[i].revenue) * 100.0)
                        : 0.0;
        printf("#%-3d | %-4d | %-18.18s | %-6d | %-10.2f | %-10.2f | %-7.2f%%\n",
               i + 1,
               list[i].product_id,
               list[i].product_name,
               list[i].units_sold,
               list[i].revenue,
               list[i].profit,
               margin);
    }
    printf("=================================================================================\n");
    if (skipped > 0) {
        printf("Note: %d extra sale line(s) skipped due to %d-product report limit.\n",
               skipped, MAX_REPORT_ITEMS);
    }
}

void daily_report() {
    char today[11];
    get_today_date(today, sizeof(today));

    char target_date[20];
    printf("\n--- Daily Sales & Purchase Report ---\n");
    printf("Enter date (YYYY-MM-DD, press Enter for %s): ", today);
    read_string(target_date, sizeof(target_date));

    if (target_date[0] == '\0') {
        my_strcpy(target_date, today);
    }

    if (!is_valid_date_format(target_date)) {
        printf("Error: Invalid date format! Please use YYYY-MM-DD.\n");
        return;
    }

    int day_sale_rows = 0;
    int day_units_sold = 0;
    double day_discount = 0.0;
    double day_vat = 0.0;
    double day_revenue = 0.0;
    double day_profit = 0.0;

    printf("\n[SALES ON %s]\n", target_date);
    FILE *sfp = fopen("data/sales.txt", "r");
    if (sfp != NULL) {
        printf("-------------------------------------------------------------------------\n");
        printf("%-7s | %-5s | %-18s | %-4s | %-10s | %-10s\n",
               "Invoice", "Role", "Product", "Qty", "Total", "Profit");
        printf("-------------------------------------------------------------------------\n");

        struct SaleRecord srec;
        char line[300];
        while (fgets(line, sizeof(line), sfp) != NULL) {
            if (!parse_sale_record(line, &srec)) {
                continue;
            }
            if (date_prefix_matches(srec.date, target_date)) {
                printf("#%-6d | %-5s | %-18.18s | %-4d | %-10.2f | %-10.2f\n",
                       srec.invoice_id,
                       srec.sold_by,
                       srec.product_name,
                       srec.quantity,
                       srec.total_amount,
                       srec.profit);
                day_sale_rows++;
                day_units_sold += srec.quantity;
                day_discount += srec.discount_amount;
                day_vat += srec.vat_amount;
                day_revenue += srec.total_amount;
                day_profit += srec.profit;
            }
        }
        fclose(sfp);
    }

    if (day_sale_rows == 0) {
        printf("No sales recorded on %s.\n", target_date);
    } else {
        printf("-------------------------------------------------------------------------\n");
        printf("Day Sales -> Units: %d | Disc: %.2f | Net Rev: %.2f | VAT: %.2f | Profit: %.2f\n",
               day_units_sold, day_discount, day_revenue, day_vat, day_profit);
    }

    int day_po_rows = 0;
    int day_units_bought = 0;
    double day_spend = 0.0;

    printf("\n[PURCHASES ON %s]\n", target_date);
    FILE *pfp = fopen("data/purchases.txt", "r");
    if (pfp != NULL) {
        printf("-------------------------------------------------------------------\n");
        printf("%-7s | %-4s | %-18s | %-4s | %-9s | %-10s\n",
               "PO ID", "ID", "Product", "Qty", "Cost", "Total");
        printf("-------------------------------------------------------------------\n");

        struct PurchaseRecord prec;
        while (fscanf(pfp, "%d,%19[^,],%d,%49[^,],%d,%lf,%lf\n",
                      &prec.purchase_id,
                      prec.date,
                      &prec.product_id,
                      prec.product_name,
                      &prec.quantity,
                      &prec.unit_cost,
                      &prec.total_cost) == 7) {
            if (date_prefix_matches(prec.date, target_date)) {
                printf("#%-6d | %-4d | %-18.18s | %-4d | %-9.2f | %-10.2f\n",
                       prec.purchase_id,
                       prec.product_id,
                       prec.product_name,
                       prec.quantity,
                       prec.unit_cost,
                       prec.total_cost);
                day_po_rows++;
                day_units_bought += prec.quantity;
                day_spend += prec.total_cost;
            }
        }
        fclose(pfp);
    }

    if (day_po_rows == 0) {
        printf("No purchases recorded on %s.\n", target_date);
    } else {
        printf("-------------------------------------------------------------------\n");
        printf("Day Purchases -> Units: %d | Total Spend: %.2f\n",
               day_units_bought, day_spend);
    }

    printf("\nDay Net Cash Flow (Revenue - Purchase Spend): %.2f\n", day_revenue - day_spend);
}

void inventory_valuation_report() {
    printf("\n--- Inventory Valuation by Category ---\n");
    if (product_count == 0) {
        printf("No products available in inventory.\n");
        return;
    }

    struct CategoryStat cats[MAX_REPORT_ITEMS];
    int cat_count = 0;

    for (int i = 0; i < product_count; i++) {
        int idx = -1;
        for (int j = 0; j < cat_count; j++) {
            if (my_strcmp(cats[j].category, inventory[i].category) == 0) {
                idx = j;
                break;
            }
        }

        double item_cost = inventory[i].stock * inventory[i].purchase_cost;
        double item_retail = inventory[i].stock * inventory[i].price;
        int is_low = (inventory[i].stock <= inventory[i].min_stock) ? 1 : 0;

        if (idx == -1) {
            if (cat_count >= MAX_REPORT_ITEMS) {
                continue;
            }
            my_strcpy(cats[cat_count].category, inventory[i].category);
            cats[cat_count].sku_count = 1;
            cats[cat_count].total_units = inventory[i].stock;
            cats[cat_count].low_stock_count = is_low;
            cats[cat_count].cost_value = item_cost;
            cats[cat_count].retail_value = item_retail;
            cat_count++;
        } else {
            cats[idx].sku_count++;
            cats[idx].total_units += inventory[i].stock;
            cats[idx].low_stock_count += is_low;
            cats[idx].cost_value += item_cost;
            cats[idx].retail_value += item_retail;
        }
    }

    sort_categories_by_cost(cats, cat_count);

    printf("=========================================================================================\n");
    printf("%-15s | %-4s | %-6s | %-4s | %-11s | %-12s | %-11s\n",
           "Category", "SKUs", "Units", "Low", "Cost Value", "Retail Value", "Est. Profit");
    printf("=========================================================================================\n");

    int grand_skus = 0;
    int grand_units = 0;
    int grand_low = 0;
    double grand_cost = 0.0;
    double grand_retail = 0.0;

    for (int i = 0; i < cat_count; i++) {
        double est_profit = cats[i].retail_value - cats[i].cost_value;
        printf("%-15.15s | %-4d | %-6d | %-4d | %-11.2f | %-12.2f | %-11.2f\n",
               cats[i].category,
               cats[i].sku_count,
               cats[i].total_units,
               cats[i].low_stock_count,
               cats[i].cost_value,
               cats[i].retail_value,
               est_profit);

        grand_skus += cats[i].sku_count;
        grand_units += cats[i].total_units;
        grand_low += cats[i].low_stock_count;
        grand_cost += cats[i].cost_value;
        grand_retail += cats[i].retail_value;
    }

    printf("=========================================================================================\n");
    printf("%-15s | %-4d | %-6d | %-4d | %-11.2f | %-12.2f | %-11.2f\n",
           "TOTAL", grand_skus, grand_units, grand_low,
           grand_cost, grand_retail, grand_retail - grand_cost);
}

void show_admin_dashboard() {
    char today[11];
    get_today_date(today, sizeof(today));

    int seen_all[MAX_TRACKED_INVOICES];
    int all_invoices = 0;
    int seen_today[MAX_TRACKED_INVOICES];
    int today_invoices = 0;

    int all_units = 0;
    double all_revenue = 0.0;
    double all_vat = 0.0;
    double all_profit = 0.0;

    int today_units = 0;
    double today_revenue = 0.0;
    double today_vat = 0.0;
    double today_profit = 0.0;

    struct ProductPerf perf[MAX_REPORT_ITEMS];
    int perf_count = 0;

    FILE *sfp = fopen("data/sales.txt", "r");
    if (sfp != NULL) {
        struct SaleRecord srec;
        char line[300];
        while (fgets(line, sizeof(line), sfp) != NULL) {
            if (!parse_sale_record(line, &srec)) {
                continue;
            }

            int found_all = 0;
            for (int i = 0; i < all_invoices; i++) {
                if (seen_all[i] == srec.invoice_id) {
                    found_all = 1;
                    break;
                }
            }
            if (!found_all && all_invoices < MAX_TRACKED_INVOICES) {
                seen_all[all_invoices++] = srec.invoice_id;
            }

            all_units += srec.quantity;
            all_revenue += srec.total_amount;
            all_vat += srec.vat_amount;
            all_profit += srec.profit;

            if (date_prefix_matches(srec.date, today)) {
                int found_today = 0;
                for (int i = 0; i < today_invoices; i++) {
                    if (seen_today[i] == srec.invoice_id) {
                        found_today = 1;
                        break;
                    }
                }
                if (!found_today && today_invoices < MAX_TRACKED_INVOICES) {
                    seen_today[today_invoices++] = srec.invoice_id;
                }

                today_units += srec.quantity;
                today_revenue += srec.total_amount;
                today_vat += srec.vat_amount;
                today_profit += srec.profit;
            }

            int p_idx = -1;
            for (int i = 0; i < perf_count; i++) {
                if (perf[i].product_id == srec.product_id) {
                    p_idx = i;
                    break;
                }
            }

            if (p_idx == -1 && perf_count < MAX_REPORT_ITEMS) {
                perf[perf_count].product_id = srec.product_id;
                my_strcpy(perf[perf_count].product_name, srec.product_name);
                perf[perf_count].units_sold = srec.quantity;
                perf[perf_count].revenue = srec.total_amount;
                perf[perf_count].profit = srec.profit;
                perf_count++;
            } else if (p_idx != -1) {
                my_strcpy(perf[p_idx].product_name, srec.product_name);
                perf[p_idx].units_sold += srec.quantity;
                perf[p_idx].revenue += srec.total_amount;
                perf[p_idx].profit += srec.profit;
            }
        }
        fclose(sfp);
    }

    int all_po_count = 0;
    double all_spend = 0.0;
    int today_po_count = 0;
    double today_spend = 0.0;

    FILE *pfp = fopen("data/purchases.txt", "r");
    if (pfp != NULL) {
        struct PurchaseRecord prec;
        while (fscanf(pfp, "%d,%19[^,],%d,%49[^,],%d,%lf,%lf\n",
                      &prec.purchase_id,
                      prec.date,
                      &prec.product_id,
                      prec.product_name,
                      &prec.quantity,
                      &prec.unit_cost,
                      &prec.total_cost) == 7) {
            all_po_count++;
            all_spend += prec.total_cost;
            if (date_prefix_matches(prec.date, today)) {
                today_po_count++;
                today_spend += prec.total_cost;
            }
        }
        fclose(pfp);
    }

    int total_stock_units = 0;
    int low_stock_skus = 0;
    double stock_cost = 0.0;
    double stock_retail = 0.0;
    char categories[MAX_PRODUCTS][30];
    int category_count = 0;

    for (int i = 0; i < product_count; i++) {
        total_stock_units += inventory[i].stock;
        stock_cost += (inventory[i].stock * inventory[i].purchase_cost);
        stock_retail += (inventory[i].stock * inventory[i].price);
        if (inventory[i].stock <= inventory[i].min_stock) {
            low_stock_skus++;
        }

        int exists = 0;
        for (int j = 0; j < category_count; j++) {
            if (my_strcmp(categories[j], inventory[i].category) == 0) {
                exists = 1;
                break;
            }
        }
        if (!exists && category_count < MAX_PRODUCTS) {
            my_strcpy(categories[category_count++], inventory[i].category);
        }
    }

    double all_margin = (all_revenue > 0.0) ? ((all_profit / all_revenue) * 100.0) : 0.0;
    double net_cash_flow = all_revenue - all_spend;

    printf("\n====================================================================\n");
    printf("              STOCKMATE ADMIN DASHBOARD (%s)              \n", today);
    printf("====================================================================\n");
    printf("[INVENTORY & OPERATIONS]\n");
    printf("  Products (SKUs) : %-6d | Categories   : %-6d | Suppliers: %d\n",
           product_count, category_count, supplier_count);
    printf("  Total Stock     : %-6d | Low Stock    : %-6d\n",
           total_stock_units, low_stock_skus);
    printf("  Stock at Cost   : %-10.2f | Retail Value : %.2f\n",
           stock_cost, stock_retail);
    printf("--------------------------------------------------------------------\n");
    printf("[TODAY'S SNAPSHOT - %s]\n", today);
    printf("  Invoices        : %-6d | Units Sold   : %-6d | POs: %d\n",
           today_invoices, today_units, today_po_count);
    printf("  Net Revenue     : %-10.2f | VAT Collected: %.2f\n",
           today_revenue, today_vat);
    printf("  Today's Profit  : %-10.2f | Today Spend  : %.2f\n",
           today_profit, today_spend);
    printf("--------------------------------------------------------------------\n");
    printf("[LIFETIME OVERVIEW]\n");
    printf("  Total Invoices  : %-6d | Units Sold   : %-6d | POs: %d\n",
           all_invoices, all_units, all_po_count);
    printf("  Net Revenue     : %-10.2f | VAT Collected: %.2f\n",
           all_revenue, all_vat);
    printf("  Gross Profit    : %-10.2f (Margin: %.2f%%)\n",
           all_profit, all_margin);
    printf("  Purchase Spend  : %-10.2f | Net Cash Flow: %.2f\n",
           all_spend, net_cash_flow);

    if (perf_count > 0) {
        sort_perf_descending(perf, perf_count, 1);
        printf("--------------------------------------------------------------------\n");
        printf("[TOP SELLER BY PROFIT]\n");
        printf("  #1 %s (ID %d) | Units: %d | Rev: %.2f | Profit: %.2f\n",
               perf[0].product_name, perf[0].product_id,
               perf[0].units_sold, perf[0].revenue, perf[0].profit);
    }

    if (low_stock_skus > 0) {
        printf("--------------------------------------------------------------------\n");
        printf("[REORDER ALERTS]\n");
        int shown = 0;
        for (int i = 0; i < product_count && shown < 5; i++) {
            if (inventory[i].stock <= inventory[i].min_stock) {
                printf("  ! ID %-4d | %-22.22s | Stock: %d (Min: %d)\n",
                       inventory[i].id, inventory[i].name,
                       inventory[i].stock, inventory[i].min_stock);
                shown++;
            }
        }
        if (low_stock_skus > shown) {
            printf("  ... and %d more low-stock item(s).\n", low_stock_skus - shown);
        }
    }
    printf("====================================================================\n");
}

void reports_menu() {
    char input_buffer[10];
    int choice = 0;

    while (1) {
        printf("\n--- Business Reports (Admin Only) ---\n");
        printf("1. Financial Summary (Profit, Cash Flow & Role Sales)\n");
        printf("2. Product-wise Sales Performance (Top Sellers)\n");
        printf("3. Daily Report (Sales & Purchases by Date)\n");
        printf("4. Inventory Valuation by Category\n");
        printf("5. Back to Main Menu\n");
        printf("Enter choice (1-5): ");

        read_string(input_buffer, sizeof(input_buffer));
        if (!parse_int(input_buffer, &choice)) {
            choice = -1;
        }

        if (choice == 1) {
            financial_summary_report();
        } else if (choice == 2) {
            product_performance_report();
        } else if (choice == 3) {
            daily_report();
        } else if (choice == 4) {
            inventory_valuation_report();
        } else if (choice == 5) {
            break;
        } else {
            printf("Invalid choice! Please enter 1-5.\n");
        }
    }
}