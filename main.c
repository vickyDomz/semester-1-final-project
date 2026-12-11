#include "store.h"

int main(){
    Store s;
    store_init(&s);
    char line[135];
    while(fgets(line, sizeof(line), stdin)){
        line[strcspn(line, "\r\n")]='\0';
        char cmd[20];
        if(sscanf(line, "%19s", cmd)!=1){continue;}
        if(strcmp(cmd, "IMPORT")==0){
            char file[135];
            sscanf(line, "%*s %134s", file);
            cmd_import(&s,file);
        } else if(strcmp(cmd, "PRICE")==0){
            char pid[16];
            int price;
            sscanf(line, "%*s %15s %d", pid, &price);
            cmd_price(&s, pid, price);
        } else if(strcmp(cmd, "QUERY")==0){
            char pid[16];
            sscanf(line, "%*s %15s", pid);
            cmd_query(&s, pid);
        } else if(strcmp(cmd, "REPORT")==0){
            cmd_report(&s);
        } else if(strcmp(cmd, "QUIT")==0){
            printf("BYE\n");
            break;
        } else if(strcmp(cmd, "CART")==0){
            char cid[16];
            sscanf(line, "%*s %15s", cid);
            cmd_cart(&s, cid);
        } else if(strcmp(cmd, "ADD")==0){
            char cid[16], pid[16];
            int qty;
            sscanf(line, "%*s %15s %15s %d", cid, pid, &qty);
            cmd_add(&s, cid, pid, qty);
        } else if(strcmp(cmd, "CHECKOUT")==0){
            char cid[16];
            sscanf(line, "%*s %15s", cid);
            cmd_checkout(&s, cid);
        } else if(strcmp(cmd, "PROMO")==0){
            char a[16], b[16];
            int n, p;
            sscanf(line, "%*s %15s %d %15s %d", a, &n, b, &p);
            cmd_promo(&s, a, n, b, p);
        } else if(strcmp(cmd, "SAVE")==0){
            char filename[135];
            sscanf(line, "%*s %134s", filename);
            cmd_save(&s, filename);
        } else if(strcmp(cmd, "LOAD")==0){
            char filename[135];
            sscanf(line, "%*s %134s", filename);
            cmd_load(&s, filename);
        }
    }
    store_free(&s);
    return 0;
}