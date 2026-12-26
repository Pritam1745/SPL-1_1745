#include <stdio.h>
#include "../include/product.h"
#include "../include/utils.h"

struct Product inventory[MAX_PRODUCTS];
int product_count = 0;

int is_duplicate_id(int id) {
    for (int i = 0; i < product_count; i++) {
        if (inventory[i].id == id) {
            return 1;
        }
    }
    return 0;
}

void load_products_from_file() {
    FILE *fp = fopen("data/products.txt", "r");
    if (fp == NULL) {
        product_count = 0;
        return;
    }

    product_count = 0;
    while (product_count < MAX_PRODUCTS &&
           fscanf(fp, "%d,%49[^,],%29[^,],%lf,%lf,%d,%d\n",
                  &inventory[product_count].id,
                  inventory[product_count].name,
                  inventory[product_count].category,
                  &inventory[product_count].purchase_cost,
                  &inventory[product_count].price,
                  &inventory[product_count].stock,
                  &inventory[product_count].min_stock) == 7) {
        product_count++;
    }
    fclose(fp);
}

void save_products_to_file() {
    FILE *fp = fopen("data/products.txt", "w");
    if (fp == NULL) {
        printf("Error: Unable to save product data to file!\n");
        return;
    }

    for (int i = 0; i < product_count; i++) {
        fprintf(fp, "%d,%s,%s,%.2f,%.2f,%d,%d\n",
                inventory[i].id,
                inventory[i].name,
                inventory[i].category,
                inventory[i].purchase_cost,
                inventory[i].price,
                inventory[i].stock,
                inventory[i].min_stock);
    }
    fclose(fp);
}

void add_product() {
    printf("\n--- Add New Product ---\n");

    if (product_count >= MAX_PRODUCTS) {
        printf("Error: Inventory limit (%d) reached!\n", MAX_PRODUCTS);
        return;
    }

    struct Product new_product;
    char temp_buffer[30];

    printf("Enter Product ID: ");
    read_string(temp_buffer, sizeof(temp_buffer));

    int id = 0;
    if (!parse_int(temp_buffer, &id) || id <= 0) {
        printf("Error: Product ID must be a positive number!\n");
        return;
    }

    if (is_duplicate_id(id)) {
        printf("Error: Product ID %d already exists! Please use a unique ID.\n", id);
        return;
    }
    new_product.id = id;

    printf("Enter Product Name: ");
    read_string(new_product.name, sizeof(new_product.name));
    if (new_product.name[0] == '\0' || has_comma(new_product.name)) {
        printf("Error: Product name cannot be empty or contain commas!\n");
        return;
    }

    printf("Enter Category: ");
    read_string(new_product.category, sizeof(new_product.category));
    if (new_product.category[0] == '\0' || has_comma(new_product.category)) {
        printf("Error: Category cannot be empty or contain commas!\n");
        return;
    }

    printf("Enter Purchase Cost: ");
    read_string(temp_buffer, sizeof(temp_buffer));
    if (!parse_double(temp_buffer, &new_product.purchase_cost) || new_product.purchase_cost <= 0) {
        printf("Error: Purchase cost must be greater than zero!\n");
        return;
    }

    printf("Enter Selling Price: ");
    read_string(temp_buffer, sizeof(temp_buffer));
    if (!parse_double(temp_buffer, &new_product.price) || new_product.price <= 0) {
        printf("Error: Selling price must be greater than zero!\n");
        return;
    }

    printf("Enter Initial Stock Quantity: ");
    read_string(temp_buffer, sizeof(temp_buffer));
    int stock = 0;
    if (!parse_int(temp_buffer, &stock)) {
        printf("Error: Stock quantity must be a non-negative number!\n");
        return;
    }
    new_product.stock = stock;

    printf("Enter Minimum Stock Threshold: ");
    read_string(temp_buffer, sizeof(temp_buffer));
    int min_s = 0;
    if (!parse_int(temp_buffer, &min_s)) {
        printf("Error: Minimum stock threshold must be a non-negative number!\n");
        return;
    }
    new_product.min_stock = min_s;

    inventory[product_count] = new_product;
    product_count++;

    save_products_to_file();

    printf("Product added and saved to file successfully!\n");
}

void view_products() {
    printf("\n=============================================================================================\n");
    printf("%-8s | %-15s | %-12s | %-10s | %-10s | %-8s | %-12s\n",
           "ID", "Name", "Category", "Cost", "Price", "Stock", "Status");
    printf("=============================================================================================\n");

    if (product_count == 0) {
        printf("No products available in inventory.\n");
        printf("=============================================================================================\n");
        return;
    }

    for (int i = 0; i < product_count; i++) {
        char *status = (inventory[i].stock <= inventory[i].min_stock) ? "[LOW STOCK]" : "OK";

        printf("%-8d | %-15s | %-12s | %-10.2f | %-10.2f | %-8d | %-12s\n",
               inventory[i].id,
               inventory[i].name,
               inventory[i].category,
               inventory[i].purchase_cost,
               inventory[i].price,
               inventory[i].stock,
               status);
    }
    printf("=============================================================================================\n");
}

// Forward declaration so search_product_by_id can call Quick Sort (defined at bottom)
void quick_sort_products(struct Product arr[], int low, int high, int sort_by);

// Binary Search on an ID-sorted array
int binary_search_by_id(struct Product arr[], int count, int target_id, int *steps) {
    int low = 0;
    int high = count - 1;
    *steps = 0;

    while (low <= high) {
        int mid = low + (high - low) / 2;
        (*steps)++;

        if (arr[mid].id == target_id) {
            return mid;
        } else if (arr[mid].id < target_id) {
            low = mid + 1;
        } else {
            high = mid - 1;
        }
    }

    return -1;
}

// Searching for a product by its unique ID (Quick Sort copy + Binary Search)
void search_product_by_id() {
    printf("\n--- Search Product by ID (Binary Search) ---\n");
    if (product_count == 0) {
        printf("No products available to search.\n");
        return;
    }

    char temp_buffer[30];
    printf("Enter Product ID to search: ");
    read_string(temp_buffer, sizeof(temp_buffer));

    int search_id = 0;
    if (!parse_int(temp_buffer, &search_id) || search_id <= 0) {
        printf("Error: Product ID must be a positive number!\n");
        return;
    }

    // Sort a temporary copy by ID so original inventory order is preserved
    struct Product temp[MAX_PRODUCTS];
    for (int i = 0; i < product_count; i++) {
        temp[i] = inventory[i];
    }
    quick_sort_products(temp, 0, product_count - 1, 3);

    int steps = 0;
    int index = binary_search_by_id(temp, product_count, search_id, &steps);

    if (index != -1) {
        char *status = (temp[index].stock <= temp[index].min_stock) ? "[LOW STOCK]" : "OK";

        printf("\nProduct Found Details (Binary Search took %d step(s)):\n", steps);
        printf("-----------------------------------\n");
        printf("ID           : %d\n", temp[index].id);
        printf("Name         : %s\n", temp[index].name);
        printf("Category     : %s\n", temp[index].category);
        printf("Purchase Cost: %.2f\n", temp[index].purchase_cost);
        printf("Selling Price: %.2f\n", temp[index].price);
        printf("Stock Level  : %d\n", temp[index].stock);
        printf("Min Threshold: %d\n", temp[index].min_stock);
        printf("Status       : %s\n", status);
        printf("-----------------------------------\n");
    } else {
        printf("Product with ID %d not found! (Checked %d step(s))\n", search_id, steps);
    }
}

// Searches for products by name (linear search)
void search_product_by_name() {
    printf("\n--- Search Product by Name ---\n");
    if (product_count == 0) {
        printf("No products available to search.\n");
        return;
    }

    char search_name[50];
    printf("Enter Product Name to search: ");
    read_string(search_name, sizeof(search_name));

    int found = 0;
    for (int i = 0; i < product_count; i++) {
        if (my_strcmp(inventory[i].name, search_name) == 0) {
            char *status = (inventory[i].stock <= inventory[i].min_stock) ? "[LOW STOCK]" : "OK";

            printf("\nProduct Found Details:\n");
            printf("-----------------------------------\n");
            printf("ID           : %d\n", inventory[i].id);
            printf("Name         : %s\n", inventory[i].name);
            printf("Category     : %s\n", inventory[i].category);
            printf("Purchase Cost: %.2f\n", inventory[i].purchase_cost);
            printf("Selling Price: %.2f\n", inventory[i].price);
            printf("Stock Level  : %d\n", inventory[i].stock);
            printf("Min Threshold: %d\n", inventory[i].min_stock);
            printf("Status       : %s\n", status);
            printf("-----------------------------------\n");
            found = 1;
        }
    }

    if (!found) {
        printf("Product with name '%s' not found in inventory!\n", search_name);
    }
}

// Displays only products where current stock is at or below minimum threshold
void view_low_stock_products() {
    printf("\n--- Low Stock Alert List (Reorder Required) ---\n");
    if (product_count == 0) {
        printf("No products available in inventory.\n");
        return;
    }

    int low_stock_count = 0;
    printf("=========================================================================================\n");
    printf("%-6s | %-15s | %-12s | %-8s | %-8s | %-6s | %-10s\n",
           "ID", "Name", "Category", "Cost", "Price", "Stock", "Status");
    printf("=========================================================================================\n");

    for (int i = 0; i < product_count; i++) {
        if (inventory[i].stock <= inventory[i].min_stock) {
            printf("%-6d | %-15s | %-12s | %-8.2f | %-8.2f | %-6d | %-10s\n",
                   inventory[i].id,
                   inventory[i].name,
                   inventory[i].category,
                   inventory[i].purchase_cost,
                   inventory[i].price,
                   inventory[i].stock,
                   "[LOW STOCK]");
            low_stock_count++;
        }
    }

    if (low_stock_count == 0) {
        printf("All products have sufficient stock level. No alerts at this time.\n");
    }
    printf("=========================================================================================\n");
}

// Updates product attributes by ID and syncs changes to file
void edit_product() {
    printf("\n--- Edit Product Details ---\n");
    if (product_count == 0) {
        printf("No products available to edit.\n");
        return;
    }

    char temp_buffer[50];
    printf("Enter Product ID to Edit: ");
    read_string(temp_buffer, sizeof(temp_buffer));

    int target_id = 0;
    if (!parse_int(temp_buffer, &target_id) || target_id <= 0) {
        printf("Error: Product ID must be a positive number!\n");
        return;
    }

    int index = -1;
    for (int i = 0; i < product_count; i++) {
        if (inventory[i].id == target_id) {
            index = i;
            break;
        }
    }

    if (index == -1) {
        printf("Error: Product with ID %d not found!\n", target_id);
        return;
    }

    printf("\nEditing Product ID %d (Current Name: %s)\n", inventory[index].id, inventory[index].name);

    printf("Enter New Name (press Enter to keep): ");
    read_string(temp_buffer, sizeof(inventory[index].name));
    if (temp_buffer[0] != '\0') {
        if (has_comma(temp_buffer)) {
            printf("Warning: Name cannot contain commas. Keeping old name.\n");
        } else {
            my_strcpy(inventory[index].name, temp_buffer);
        }
    }

    printf("Enter New Category (press Enter to keep): ");
    read_string(temp_buffer, sizeof(inventory[index].category));
    if (temp_buffer[0] != '\0') {
        if (has_comma(temp_buffer)) {
            printf("Warning: Category cannot contain commas. Keeping old category.\n");
        } else {
            my_strcpy(inventory[index].category, temp_buffer);
        }
    }

    printf("Enter New Selling Price (press Enter to keep): ");
    read_string(temp_buffer, sizeof(temp_buffer));
    if (temp_buffer[0] != '\0') {
        double val = 0.0;
        if (parse_double(temp_buffer, &val) && val > 0) {
            inventory[index].price = val;
        } else {
            printf("Warning: Invalid price. Keeping old price.\n");
        }
    }

    printf("Enter New Stock Quantity (press Enter to keep): ");
    read_string(temp_buffer, sizeof(temp_buffer));
    if (temp_buffer[0] != '\0') {
        int s = 0;
        if (parse_int(temp_buffer, &s)) {
            inventory[index].stock = s;
        } else {
            printf("Warning: Invalid stock quantity. Keeping old stock.\n");
        }
    }

    save_products_to_file();
    printf("Product updated and saved to file successfully!\n");
}

// Removes a product from inventory array and updates storage file
void delete_product() {
    printf("\n--- Delete Product ---\n");
    if (product_count == 0) {
        printf("No products available to delete.\n");
        return;
    }

    char temp_buffer[30];
    printf("Enter Product ID to Delete: ");
    read_string(temp_buffer, sizeof(temp_buffer));

    int target_id = 0;
    if (!parse_int(temp_buffer, &target_id) || target_id <= 0) {
        printf("Error: Product ID must be a positive number!\n");
        return;
    }

    int index = -1;
    for (int i = 0; i < product_count; i++) {
        if (inventory[i].id == target_id) {
            index = i;
            break;
        }
    }

    if (index == -1) {
        printf("Error: Product with ID %d not found!\n", target_id);
        return;
    }

    // Shift items to left to remove element
    for (int i = index; i < product_count - 1; i++) {
        inventory[i] = inventory[i + 1];
    }
    product_count--;

    save_products_to_file();
    printf("Product ID %d deleted and file updated successfully!\n", target_id);
}

void swap_products(struct Product *a, struct Product *b) {
    struct Product temp = *a;
    *a = *b;
    *b = temp;
}

int compare_products(const struct Product a, const struct Product b, int sort_by) {
    if (sort_by == 1) {
        return a.price < b.price;
    } else if (sort_by == 2) {
        return a.stock < b.stock;
    } else {
        return a.id < b.id;
    }
}

int partition(struct Product arr[], int low, int high, int sort_by) {
    struct Product pivot = arr[high];
    int i = low - 1;

    for (int j = low; j < high; j++) {
        if (compare_products(arr[j], pivot, sort_by)) {
            i++;
            swap_products(&arr[i], &arr[j]);
        }
    }
    swap_products(&arr[i + 1], &arr[high]);
    return i + 1;
}

void quick_sort_products(struct Product arr[], int low, int high, int sort_by) {
    if (low < high) {
        int pi = partition(arr, low, high, sort_by);
        quick_sort_products(arr, low, pi - 1, sort_by);
        quick_sort_products(arr, pi + 1, high, sort_by);
    }
}

void sort_products() {
    printf("\n--- Sort Products ---\n");
    if (product_count == 0) {
        printf("No products available to sort.\n");
        return;
    }

    printf("1. Price\n");
    printf("2. Stock Quantity(low to high)\n");
    printf("3. Product ID(low to high)\n");
    printf("Enter your choice (1-3): ");

    char temp_buffer[10];
    read_string(temp_buffer, sizeof(temp_buffer));

    int sort_by = 0;
    if (!parse_int(temp_buffer, &sort_by) || sort_by < 1 || sort_by > 3) {
        printf("Invalid choice! Returning to menu.\n");
        return;
    }

    quick_sort_products(inventory, 0, product_count - 1, sort_by);
    printf("\nProducts sorted successfully\n");
    view_products();
}