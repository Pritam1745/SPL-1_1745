#ifndef SUPPLIER_H
#define SUPPLIER_H

#define MAX_SUPPLIERS 50

struct Supplier {
    int id;
    char name[50];
    char contact_person[40];
    char phone[20];
    char category[30];
    char address[60];
};

extern struct Supplier suppliers[MAX_SUPPLIERS];
extern int supplier_count;

void load_suppliers_from_file();
void save_suppliers_to_file();
int find_supplier_index(int id);
void add_supplier();
void view_suppliers();
void search_supplier_by_id();
void edit_supplier();
void delete_supplier();
void supplier_menu();

#endif