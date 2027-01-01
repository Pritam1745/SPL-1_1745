#include <stdio.h>
#include "../include/auth.h"
#include "../include/utils.h"

#define MAX_USERS 2
#define MIN_PASSWORD_LEN 4

struct User users[MAX_USERS] = {
    {"admin", "admin123", ROLE_ADMIN},
    {"staff", "staff123", ROLE_STAFF}
};

static int has_whitespace(const char *str) {
    for (int i = 0; str[i] != '\0'; i++) {
        char c = str[i];
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
            return 1;
        }
    }
    return 0;
}

static int save_users_internal() {
    FILE *fp = fopen("data/users.txt", "w");
    if (fp == NULL) {
        printf("Error: Unable to save user data to data/users.txt!\n");
        return 0;
    }

    int ok = 1;
    for (int i = 0; i < MAX_USERS; i++) {
        if (fprintf(fp, "%s,%s,%d\n",
                    users[i].username,
                    users[i].password,
                    users[i].role) < 0) {
            ok = 0;
            break;
        }
    }

    if (fclose(fp) != 0) {
        ok = 0;
    }

    if (!ok) {
        printf("Error: Failed while writing user data to data/users.txt!\n");
    }
    return ok;
}

// Save updated user passwords to text file
void save_users_to_file() {
    (void)save_users_internal();
}

void load_users_from_file() {
    FILE *fp = fopen("data/users.txt", "r");
    if (fp == NULL) {
        // First run: create default file if not existing
        save_users_to_file();
        return;
    }

    int loaded[MAX_USERS] = {0, 0};
    char line[128];

    while (fgets(line, sizeof(line), fp) != NULL) {
        struct User temp;
        char extra = '\0';

        // trailing " %c" catches unexpected junk after the role integer
        int parsed = sscanf(line, "%19[^,],%19[^,],%d %c",
                            temp.username,
                            temp.password,
                            &temp.role,
                            &extra);
        if (parsed != 3) {
            continue;
        }
        if (temp.username[0] == '\0' || temp.password[0] == '\0') {
            continue;
        }
        if (temp.role != ROLE_ADMIN && temp.role != ROLE_STAFF) {
            continue;
        }

        int slot = (temp.role == ROLE_ADMIN) ? 0 : 1;
        if (!loaded[slot]) {
            users[slot] = temp;
            loaded[slot] = 1;
        }
    }

    fclose(fp);

    if (!loaded[0] && !loaded[1]) {
        printf("Warning: No valid records in data/users.txt. Using default accounts.\n");
    }
}

static int authenticate_user(const char *username, const char *password) {
    if (username[0] == '\0' || password[0] == '\0') {
        return 0;
    }

    for (int i = 0; i < MAX_USERS; i++) {
        if (my_strcmp(username, users[i].username) == 0 &&
            my_strcmp(password, users[i].password) == 0) {
            return users[i].role;
        }
    }
    return 0;
}

int login_system() {
    char input_user[20];
    char input_pass[20];

    printf("\n========================================\n");
    printf("          STOCKMATE LOGIN               \n");
    printf("========================================\n");

    printf("Username: ");
    read_string(input_user, sizeof(input_user));

    printf("Password: ");
    read_string(input_pass, sizeof(input_pass));

    if (input_user[0] == '\0' || input_pass[0] == '\0') {
        printf("\nError: Username and password cannot be empty!\n");
        return 0;
    }

    int role = authenticate_user(input_user, input_pass);
    if (role == ROLE_ADMIN) {
        printf("\nLogin Successful! Welcome, Admin.\n");
        return ROLE_ADMIN;
    }
    if (role == ROLE_STAFF) {
        printf("\nLogin Successful! Welcome, Staff.\n");
        return ROLE_STAFF;
    }

    printf("\nInvalid username or password!\n");
    return 0;
}

void change_password(int role) {
    char old_pass[20];
    char new_pass[20];
    char confirm_pass[20];

    printf("\n--- Account Security: Change Password ---\n");

    int user_index = -1;
    for (int i = 0; i < MAX_USERS; i++) {
        if (users[i].role == role) {
            user_index = i;
            break;
        }
    }

    if (user_index == -1) {
        printf("Error: Active user record not found!\n");
        return;
    }

    printf("Enter Current Password: ");
    read_string(old_pass, sizeof(old_pass));

    if (my_strcmp(old_pass, users[user_index].password) != 0) {
        printf("Error: Incorrect current password!\n");
        return;
    }

    printf("Enter New Password: ");
    read_string(new_pass, sizeof(new_pass));

    if (my_strlen(new_pass) < MIN_PASSWORD_LEN) {
        printf("Error: Password must be at least %d characters long!\n", MIN_PASSWORD_LEN);
        return;
    }

    if (has_comma(new_pass)) {
        printf("Error: Password cannot contain commas!\n");
        return;
    }

    if (has_whitespace(new_pass)) {
        printf("Error: Password cannot contain spaces or tabs!\n");
        return;
    }

    if (my_strcmp(new_pass, old_pass) == 0) {
        printf("Error: New password must be different from current password!\n");
        return;
    }

    printf("Confirm New Password: ");
    read_string(confirm_pass, sizeof(confirm_pass));

    if (my_strcmp(new_pass, confirm_pass) != 0) {
        printf("Error: New password and confirm password do not match!\n");
        return;
    }

    // Update memory array, persist to file, and roll back on write failure
    my_strcpy(users[user_index].password, new_pass);
    if (!save_users_internal()) {
        my_strcpy(users[user_index].password, old_pass);
        printf("Error: Password change aborted because file could not be updated.\n");
        return;
    }

    printf("Success: Password updated and saved to file for %s!\n", users[user_index].username);
}