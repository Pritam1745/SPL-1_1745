#include <stdio.h>
#include "../include/supplier.h"
#include "../include/utils.h"

struct Supplier suppliers[MAX_SUPPLIERS];
int supplier_count = 0;

int find_supplier_index(int id) {
    for (int i = 0; i < supplier_count; i++) {
        if (suppliers[i].id == id) {
            return i;
        }
    }
    return -1;
}

static int is_valid_phone(const char *s) {
    int digits = 0;
    for (int i = 0; s[i] != '\0'; i++) {
        char c = s[i];
        if (c >= '0' && c <= '9') {
            digits++;
        } else if (c != '+' && c != '-' && c != ' ') {
            return 0;
        }
    }
    return (digits >= 6);
}

static int read_required_text(const char *prompt, char *dest, int max_len) {
    printf("%s", prompt);
    read_string(dest, max_len);
    if (dest[0] == '\0' || has_comma(dest)) {
        printf("Error: Field cannot be empty or contain commas!\n");
        return 0;
    }
    return 1;
}

static void edit_text_field(const char *prompt, char *target, int max_len) {
    char buf[60];
    if (max_len > (int)sizeof(buf)) {
        max_len = (int)sizeof(buf);
    }
    printf("%s (press Enter to keep): ", prompt);
    read_string(buf, max_len);
    if (buf[0] == '\0') {
        return;
    }
    if (has_comma(buf)) {
        printf("Warning: Commas are not allowed. Keeping old value.\n");
        return;
    }
    my_strcpy(target, buf);
}

void load_suppliers_from_file() {
    FILE *fp = fopen("data/suppliers.txt", "r");
    if (fp == NULL) {
        supplier_count = 0;
        return;
    }

    supplier_count = 0;
    char line[256];
    while (supplier_count < MAX_SUPPLIERS && fgets(line, sizeof(line), fp) != NULL) {
        struct Supplier s;
        if (sscanf(line, "%d,%49[^,],%39[^,],%19[^,],%29[^,],%59[^,\r\n]",
                   &s.id,
                   s.name,
                   s.contact_person,
                   s.phone,
                   s.category,
                   s.address) == 6) {
            suppliers[supplier_count++] = s;
        }
    }
    fclose(fp);
}

void save_suppliers_to_file() {
    FILE *fp = fopen("data/suppliers.txt", "w");
    if (fp == NULL) {
        printf("Error: Unable to save supplier data to file!\n");
        return;
    }

    for (int i = 0; i < supplier_count; i++) {
        fprintf(fp, "%d,%s,%s,%s,%s,%s\n",
                suppliers[i].id,
                suppliers[i].name,
                suppliers[i].contact_person,
                suppliers[i].phone,
                suppliers[i].category,
                suppliers[i].address);
    }
    fclose(fp);
}

void add_supplier() {
    printf("\n--- Add New Supplier ---\n");
    if (supplier_count >= MAX_SUPPLIERS) {
        printf("Error: Supplier limit (%d) reached!\n", MAX_SUPPLIERS);
        return;
    }

    struct Supplier s;
    char buf[30];

    printf("Enter Supplier ID: ");
    read_string(buf, sizeof(buf));
    if (!parse_int(buf, &s.id) || s.id <= 0) {
        printf("Error: Supplier ID must be a positive number!\n");
        return;
    }
    if (find_supplier_index(s.id) != -1) {
        printf("Error: Supplier ID %d already exists!\n", s.id);
        return;
    }

    if (!read_required_text("Enter Company/Supplier Name: ", s.name, sizeof(s.name))) {
        return;
    }
    if (!read_required_text("Enter Contact Person: ", s.contact_person, sizeof(s.contact_person))) {
        return;
    }

    printf("Enter Phone Number: ");
    read_string(s.phone, sizeof(s.phone));
    if (!is_valid_phone(s.phone)) {
        printf("Error: Enter a valid phone number (at least 6 digits, no letters/commas)!\n");
        return;
    }

    if (!read_required_text("Enter Supply Category: ", s.category, sizeof(s.category))) {
        return;
    }
    if (!read_required_text("Enter Address: ", s.address, sizeof(s.address))) {
        return;
    }

    suppliers[supplier_count++] = s;
    save_suppliers_to_file();
    printf("Supplier '%s' (ID %d) added successfully!\n", s.name, s.id);
}

void view_suppliers() {
    printf("\n==========================================================================================\n");
    printf("%-5s | %-18s | %-15s | %-14s | %-12s | %-15s\n",
           "ID", "Supplier Name", "Contact", "Phone", "Category", "Address");
    printf("==========================================================================================\n");

    if (supplier_count == 0) {
        printf("No suppliers recorded yet.\n");
        printf("==========================================================================================\n");
        return;
    }

    for (int i = 0; i < supplier_count; i++) {
        printf("%-5d | %-18.18s | %-15.15s | %-14.14s | %-12.12s | %-15.15s\n",
               suppliers[i].id,
               suppliers[i].name,
               suppliers[i].contact_person,
               suppliers[i].phone,
               suppliers[i].category,
               suppliers[i].address);
    }
    printf("==========================================================================================\n");
}

void search_supplier_by_id() {
    printf("\n--- Search Supplier by ID ---\n");
    if (supplier_count == 0) {
        printf("No suppliers available to search.\n");
        return;
    }

    char buf[30];
    printf("Enter Supplier ID: ");
    read_string(buf, sizeof(buf));

    int target_id = 0;
    if (!parse_int(buf, &target_id) || target_id <= 0) {
        printf("Error: Supplier ID must be a positive number!\n");
        return;
    }

    int idx = find_supplier_index(target_id);
    if (idx == -1) {
        printf("Supplier with ID %d not found!\n", target_id);
        return;
    }

    printf("\n-----------------------------------\n");
    printf("ID       : %d\n", suppliers[idx].id);
    printf("Name     : %s\n", suppliers[idx].name);
    printf("Contact  : %s\n", suppliers[idx].contact_person);
    printf("Phone    : %s\n", suppliers[idx].phone);
    printf("Category : %s\n", suppliers[idx].category);
    printf("Address  : %s\n", suppliers[idx].address);
    printf("-----------------------------------\n");
}

void edit_supplier() {
    printf("\n--- Edit Supplier Details ---\n");
    if (supplier_count == 0) {
        printf("No suppliers available to edit.\n");
        return;
    }

    char buf[30];
    printf("Enter Supplier ID to Edit: ");
    read_string(buf, sizeof(buf));

    int target_id = 0;
    if (!parse_int(buf, &target_id) || target_id <= 0) {
        printf("Error: Supplier ID must be a positive number!\n");
        return;
    }

    int idx = find_supplier_index(target_id);
    if (idx == -1) {
        printf("Error: Supplier ID %d not found!\n", target_id);
        return;
    }

    printf("\nEditing Supplier ID %d (%s)\n", suppliers[idx].id, suppliers[idx].name);
    edit_text_field("New Company Name", suppliers[idx].name, sizeof(suppliers[idx].name));
    edit_text_field("New Contact Person", suppliers[idx].contact_person, sizeof(suppliers[idx].contact_person));

    printf("New Phone Number (press Enter to keep): ");
    read_string(buf, sizeof(suppliers[idx].phone));
    if (buf[0] != '\0') {
        if (is_valid_phone(buf)) {
            my_strcpy(suppliers[idx].phone, buf);
        } else {
            printf("Warning: Invalid phone number. Keeping old phone.\n");
        }
    }

    edit_text_field("New Category", suppliers[idx].category, sizeof(suppliers[idx].category));
    edit_text_field("New Address", suppliers[idx].address, sizeof(suppliers[idx].address));

    save_suppliers_to_file();
    printf("Supplier details updated and saved successfully!\n");
}

void delete_supplier() {
    printf("\n--- Delete Supplier ---\n");
    if (supplier_count == 0) {
        printf("No suppliers available to delete.\n");
        return;
    }

    char buf[30];
    printf("Enter Supplier ID to Delete: ");
    read_string(buf, sizeof(buf));

    int target_id = 0;
    if (!parse_int(buf, &target_id) || target_id <= 0) {
        printf("Error: Supplier ID must be a positive number!\n");
        return;
    }

    int idx = find_supplier_index(target_id);
    if (idx == -1) {
        printf("Error: Supplier ID %d not found!\n", target_id);
        return;
    }

    printf("Delete supplier '%s' (ID %d)? (y/n): ", suppliers[idx].name, suppliers[idx].id);
    read_string(buf, sizeof(buf));
    if (!((buf[0] == 'y' || buf[0] == 'Y') && buf[1] == '\0')) {
        printf("Delete cancelled.\n");
        return;
    }

    for (int i = idx; i < supplier_count - 1; i++) {
        suppliers[i] = suppliers[i + 1];
    }
    supplier_count--;
    save_suppliers_to_file();
    printf("Supplier ID %d deleted successfully!\n", target_id);
}

void supplier_menu() {
    char input_buffer[10];
    int choice = 0;

    while (1) {
        printf("\n--- Supplier Management (Admin Only) ---\n");
        printf("1. Add Supplier\n");
        printf("2. View All Suppliers\n");
        printf("3. Search Supplier by ID\n");
        printf("4. Edit Supplier\n");
        printf("5. Delete Supplier\n");
        printf("6. Back to Main Menu\n");
        printf("Enter choice (1-6): ");

        read_string(input_buffer, sizeof(input_buffer));
        if (!parse_int(input_buffer, &choice)) {
            choice = -1;
        }

        if (choice == 1) {
            add_supplier();
        } else if (choice == 2) {
            view_suppliers();
        } else if (choice == 3) {
            search_supplier_by_id();
        } else if (choice == 4) {
            edit_supplier();
        } else if (choice == 5) {
            delete_supplier();
        } else if (choice == 6) {
            break;
        } else {
            printf("Invalid choice! Please enter 1-6.\n");
        }
    }
}