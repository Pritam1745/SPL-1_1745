#include <stdio.h>
#include "../include/utils.h"
#include "../include/auth.h"
#include "../include/product.h"
#include "../include/sales.h"
#include "../include/purchase.h"
#include "../include/reports.h"
#include "../include/backup.h"
#include "../include/supplier.h"

void display_main_menu() {
    printf("\n========================================\n");
    printf("       STOCKMATE INVENTORY SYSTEM       \n");
    printf("========================================\n");
    printf("1. Inventory Management\n");
    printf("2. Purchase Management\n");
    printf("3. Sales & Billing\n");
    printf("4. Business Reports\n");
    printf("5. Account Security (Change Password)\n");
    printf("6. Backup & Restore (Admin Only)\n");
    printf("7. Supplier Management (Admin Only)\n");
    printf("8. Admin Dashboard (Admin Only)\n");
    printf("9. Logout/Exit\n");
    printf("========================================\n");
    printf("Enter choice (1-9): ");
}

void inventory_menu(int current_role) {
    int choice = 0;
    char input_buffer[10];

    while (1) {
        printf("\n--- Inventory Management ---\n");
        printf("1. Add Product (Admin Only)\n");
        printf("2. View All Products\n");
        printf("3. Search Product by ID\n");
        printf("4. Search Product by Name\n");
        printf("5. Edit Product (Admin Only)\n");
        printf("6. Delete Product (Admin Only)\n");
        printf("7. View Low Stock Alerts\n");
        printf("8. Sort Products\n");
        printf("9. Back to Main Menu\n");
        printf("Enter choice (1-9): ");

        read_string(input_buffer, sizeof(input_buffer));
        if (!parse_int(input_buffer, &choice)) {
            choice = -1;
        }

        if (choice == 1) {
            if (current_role == ROLE_ADMIN) {
                add_product();
            } else {
                printf("\n-> Access Denied! Only Admin can add new products.\n");
            }
        } else if (choice == 2) {
            view_products();
        } else if (choice == 3) {
            search_product_by_id();
        } else if (choice == 4) {
            search_product_by_name();
        } else if (choice == 5) {
            if (current_role == ROLE_ADMIN) {
                edit_product();
            } else {
                printf("\n-> Access Denied! Only Admin can edit products.\n");
            }
        } else if (choice == 6) {
            if (current_role == ROLE_ADMIN) {
                delete_product();
            } else {
                printf("\n-> Access Denied! Only Admin can delete products.\n");
            }
        } else if (choice == 7) {
            view_low_stock_products();
        } else if (choice == 8) {
            sort_products();
        } else if (choice == 9) {
            break;
        } else {
            printf("Invalid choice!\n");
        }
    }
}

int main() {
    load_products_from_file();
    load_users_from_file();
    load_suppliers_from_file();

    int current_role = 0;

    while (current_role == 0) {
        current_role = login_system();
        if (current_role == 0) {
            printf("Please try again.\n");
        }
    }

    if (current_role == ROLE_ADMIN) {
        show_admin_dashboard();
    }

    int choice = 0;
    char input_buffer[10];

    while (1) {
        display_main_menu();

        read_string(input_buffer, sizeof(input_buffer));
        if (!parse_int(input_buffer, &choice)) {
            choice = -1;
        }

        switch (choice) {
            case 1:
                inventory_menu(current_role);
                break;
            case 2:
                if (current_role == ROLE_ADMIN) {
                    purchase_menu();
                } else {
                    printf("\n-> Access Denied! Only Admin can access Purchases.\n");
                }
                break;
            case 3:
                sales_menu(current_role);
                break;
            case 4:
                if (current_role == ROLE_ADMIN) {
                    reports_menu();
                } else {
                    printf("\n-> Access Denied! Only Admin can view Reports.\n");
                }
                break;
            case 5:
                change_password(current_role);
                break;
            case 6:
                if (current_role == ROLE_ADMIN) {
                    backup_menu();
                } else {
                    printf("\n-> Access Denied! Only Admin can access Backup & Restore.\n");
                }
                break;
            case 7:
                if (current_role == ROLE_ADMIN) {
                    supplier_menu();
                } else {
                    printf("\n-> Access Denied! Only Admin can access Supplier Management.\n");
                }
                break;
            case 8:
                if (current_role == ROLE_ADMIN) {
                    show_admin_dashboard();
                } else {
                    printf("\n-> Access Denied! Only Admin can view the Dashboard.\n");
                }
                break;
            case 9:
                printf("\nLogging out... Goodbye!\n");
                return 0;
            default:
                printf("\nInvalid choice! Please enter a number between 1 and 9.\n");
        }
    }

    return 0;
}