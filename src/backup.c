#include <stdio.h>
#include <time.h>
#include <errno.h>
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>
#include "../include/backup.h"
#include "../include/product.h"
#include "../include/supplier.h"
#include "../include/utils.h"

#define BACKUP_ROOT "backup"
#define DATA_ROOT "data"
#define MAX_BACKUPS 50
#define BACKUP_NAME_LEN 64

static const char *BACKUP_FILES[] = {
    "products.txt",
    "users.txt",
    "sales.txt",
    "purchases.txt",
    "suppliers.txt"
};

#define BACKUP_FILE_COUNT ((int)(sizeof(BACKUP_FILES) / sizeof(BACKUP_FILES[0])))

static int ensure_directory(const char *path) {
    if (mkdir(path, 0755) == 0 || errno == EEXIST) {
        struct stat st;
        return (stat(path, &st) == 0 && S_ISDIR(st.st_mode));
    }
    return 0;
}

// Returns: 1 = copied, -1 = source missing, 0 = read/write error
static int copy_file(const char *src_path, const char *dst_path) {
    FILE *src = fopen(src_path, "rb");
    if (src == NULL) {
        return -1;
    }

    FILE *dst = fopen(dst_path, "wb");
    if (dst == NULL) {
        fclose(src);
        return 0;
    }

    char buffer[4096];
    size_t bytes;
    int ok = 1;

    while ((bytes = fread(buffer, 1, sizeof(buffer), src)) > 0) {
        if (fwrite(buffer, 1, bytes, dst) != bytes) {
            ok = 0;
            break;
        }
    }

    if (ferror(src)) {
        ok = 0;
    }

    fclose(src);
    if (fclose(dst) != 0) {
        ok = 0;
    }

    return ok ? 1 : 0;
}

static void inspect_snapshot(const char *snap_name, int *file_count, long *total_bytes) {
    *file_count = 0;
    *total_bytes = 0;

    char file_path[300];
    struct stat st;

    for (int i = 0; i < BACKUP_FILE_COUNT; i++) {
        snprintf(file_path, sizeof(file_path), "%s/%s/%s",
                 BACKUP_ROOT, snap_name, BACKUP_FILES[i]);
        if (stat(file_path, &st) == 0 && S_ISREG(st.st_mode)) {
            (*file_count)++;
            *total_bytes += (long)st.st_size;
        }
    }
}

// Sort backup names descending so newest snapshot appears first
static void sort_names_desc(char names[][BACKUP_NAME_LEN], int count) {
    char key[BACKUP_NAME_LEN];
    for (int i = 1; i < count; i++) {
        my_strcpy(key, names[i]);
        int j = i - 1;
        while (j >= 0 && my_strcmp(names[j], key) < 0) {
            my_strcpy(names[j + 1], names[j]);
            j--;
        }
        my_strcpy(names[j + 1], key);
    }
}

static int list_snapshots(char names[][BACKUP_NAME_LEN], int max_count) {
    DIR *dir = opendir(BACKUP_ROOT);
    if (dir == NULL) {
        return 0;
    }

    int count = 0;
    struct dirent *entry;
    struct stat st;
    char full_path[300];

    while ((entry = readdir(dir)) != NULL && count < max_count) {
        if (entry->d_name[0] == '.') {
            continue;
        }
        if (my_strlen(entry->d_name) >= BACKUP_NAME_LEN) {
            continue;
        }

        snprintf(full_path, sizeof(full_path), "%s/%s", BACKUP_ROOT, entry->d_name);
        if (stat(full_path, &st) != 0 || !S_ISDIR(st.st_mode)) {
            continue;
        }

        int files = 0;
        long bytes = 0;
        inspect_snapshot(entry->d_name, &files, &bytes);
        if (files > 0) {
            my_strcpy(names[count], entry->d_name);
            count++;
        }
    }

    closedir(dir);
    sort_names_desc(names, count);
    return count;
}

static void print_snapshot_table(char names[][BACKUP_NAME_LEN], int count) {
    printf("=============================================================\n");
    printf("%-4s | %-28s | %-6s | %-12s\n",
           "No.", "Snapshot Name", "Files", "Size (Bytes)");
    printf("=============================================================\n");

    for (int i = 0; i < count; i++) {
        int files = 0;
        long bytes = 0;
        inspect_snapshot(names[i], &files, &bytes);
        printf("%-4d | %-28s | %-6d | %-12ld\n", i + 1, names[i], files, bytes);
    }

    printf("=============================================================\n");
}

void create_backup() {
    printf("\n--- Create Data Backup ---\n");
    if (!ensure_directory(BACKUP_ROOT)) {
        printf("Error: Could not create '%s/' directory!\n", BACKUP_ROOT);
        return;
    }

    char base[32];
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    if (t == NULL || strftime(base, sizeof(base), "backup_%Y%m%d_%H%M%S", t) == 0) {
        my_strcpy(base, "backup_manual");
    }

    char snap_name[BACKUP_NAME_LEN];
    char snap_dir[160];
    struct stat st;
    snprintf(snap_name, sizeof(snap_name), "%s", base);
    snprintf(snap_dir, sizeof(snap_dir), "%s/%s", BACKUP_ROOT, snap_name);

    int suffix = 1;
    while (stat(snap_dir, &st) == 0 && suffix <= 9) {
        snprintf(snap_name, sizeof(snap_name), "%s_%d", base, suffix);
        snprintf(snap_dir, sizeof(snap_dir), "%s/%s", BACKUP_ROOT, snap_name);
        suffix++;
    }

    if (mkdir(snap_dir, 0755) != 0) {
        printf("Error: Could not create snapshot folder '%s'!\n", snap_dir);
        return;
    }

    int copied = 0;
    int missing = 0;
    int errors = 0;
    char src_path[300];
    char dst_path[300];

    for (int i = 0; i < BACKUP_FILE_COUNT; i++) {
        snprintf(src_path, sizeof(src_path), "%s/%s", DATA_ROOT, BACKUP_FILES[i]);
        snprintf(dst_path, sizeof(dst_path), "%s/%s", snap_dir, BACKUP_FILES[i]);

        int result = copy_file(src_path, dst_path);
        if (result == 1) {
            printf("  [OK]      %s\n", BACKUP_FILES[i]);
            copied++;
        } else if (result == -1) {
            printf("  [Skipped] %s (file does not exist yet)\n", BACKUP_FILES[i]);
            missing++;
        } else {
            printf("  [Error]   Failed to copy %s\n", BACKUP_FILES[i]);
            errors++;
        }
    }

    if (copied == 0) {
        rmdir(snap_dir);
        printf("No data files found to back up.\n");
        return;
    }

    printf("\nBackup created: %s/\n", snap_dir);
    printf("Summary -> Copied: %d | Skipped: %d | Errors: %d\n", copied, missing, errors);
}

void view_backups() {
    printf("\n--- Available Backups ---\n");
    char names[MAX_BACKUPS][BACKUP_NAME_LEN];
    int count = list_snapshots(names, MAX_BACKUPS);

    if (count == 0) {
        printf("No backup snapshots found in '%s/'.\n", BACKUP_ROOT);
        return;
    }

    print_snapshot_table(names, count);
}

void restore_backup() {
    printf("\n--- Restore Data from Backup ---\n");
    char names[MAX_BACKUPS][BACKUP_NAME_LEN];
    int count = list_snapshots(names, MAX_BACKUPS);

    if (count == 0) {
        printf("No backup snapshots available to restore.\n");
        return;
    }

    print_snapshot_table(names, count);

    char input_buffer[20];
    printf("Enter backup number to restore (0 to cancel): ");
    read_string(input_buffer, sizeof(input_buffer));

    int choice = 0;
    if (!parse_int(input_buffer, &choice)) {
        printf("Error: Please enter a valid number!\n");
        return;
    }

    if (choice == 0) {
        printf("Restore cancelled.\n");
        return;
    }

    if (choice < 1 || choice > count) {
        printf("Error: Invalid backup number!\n");
        return;
    }

    const char *selected = names[choice - 1];
    char file_path[300];
    struct stat st;

    printf("\nFiles in '%s':\n", selected);
    for (int i = 0; i < BACKUP_FILE_COUNT; i++) {
        snprintf(file_path, sizeof(file_path), "%s/%s/%s",
                 BACKUP_ROOT, selected, BACKUP_FILES[i]);
        if (stat(file_path, &st) == 0 && S_ISREG(st.st_mode)) {
            printf("  - %s (%ld bytes)\n", BACKUP_FILES[i], (long)st.st_size);
        } else {
            printf("  - %s (not in backup, current file kept)\n", BACKUP_FILES[i]);
        }
    }

    printf("\nOverwrite current '%s/' files with '%s'? (y/n): ", DATA_ROOT, selected);
    read_string(input_buffer, sizeof(input_buffer));
    if (!((input_buffer[0] == 'y' || input_buffer[0] == 'Y') && input_buffer[1] == '\0')) {
        printf("Restore cancelled. No data was modified.\n");
        return;
    }

    if (!ensure_directory(DATA_ROOT)) {
        printf("Error: Could not access '%s/' directory!\n", DATA_ROOT);
        return;
    }

    int restored = 0;
    int errors = 0;
    int products_restored = 0;
    int users_restored = 0;
    int suppliers_restored = 0; 
    char src_path[300];
    char dst_path[300];

    for (int i = 0; i < BACKUP_FILE_COUNT; i++) {
        snprintf(src_path, sizeof(src_path), "%s/%s/%s",
                 BACKUP_ROOT, selected, BACKUP_FILES[i]);
        snprintf(dst_path, sizeof(dst_path), "%s/%s", DATA_ROOT, BACKUP_FILES[i]);

        int result = copy_file(src_path, dst_path);
        if (result == 1) {
            printf("  [Restored] %s\n", BACKUP_FILES[i]);
            restored++;
            if (my_strcmp(BACKUP_FILES[i], "products.txt") == 0) {
                products_restored = 1;
            }
            if (my_strcmp(BACKUP_FILES[i], "users.txt") == 0) {
                users_restored = 1;
            }
            if (my_strcmp(BACKUP_FILES[i], "suppliers.txt") == 0) {
                suppliers_restored = 1;
            }
        } else if (result == 0) {
            printf("  [Error]    Failed to restore %s\n", BACKUP_FILES[i]);
            errors++;
        }
    }

    if (products_restored) {
        load_products_from_file();
        printf("Inventory reloaded into memory (%d product(s)).\n", product_count);
    }
    if (suppliers_restored) {
        load_suppliers_from_file();
        printf("Suppliers reloaded into memory (%d supplier(s)).\n", supplier_count);
    }

    printf("\nRestore complete -> Restored: %d | Errors: %d\n", restored, errors);
    if (users_restored) {
        printf("Note: Log out and log in again if user accounts changed.\n");
    }
}

void backup_menu() {
    char input_buffer[10];
    int choice = 0;

    while (1) {
        printf("\n--- Backup & Restore (Admin Only) ---\n");
        printf("1. Create New Backup Snapshot\n");
        printf("2. List Available Backups\n");
        printf("3. Restore from Backup\n");
        printf("4. Back to Main Menu\n");
        printf("Enter choice (1-4): ");

        read_string(input_buffer, sizeof(input_buffer));
        if (!parse_int(input_buffer, &choice)) {
            choice = -1;
        }

        if (choice == 1) {
            create_backup();
        } else if (choice == 2) {
            view_backups();
        } else if (choice == 3) {
            restore_backup();
        } else if (choice == 4) {
            break;
        } else {
            printf("Invalid choice! Please enter 1-4.\n");
        }
    }
}