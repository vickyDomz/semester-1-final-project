#include "store.h"

void add_batch(Product *p, int id, int qty, int unit_cost){
    Batch *b = malloc(sizeof(Batch));
    if(b==NULL)exit(1);

    b->id=id;
    b->qty=qty;
    b->unit_cost=unit_cost;
    b->next=NULL;

    if(p->tail==NULL){
        p->head=b;
    } else {
        p->tail->next=b;
    }
    p->tail=b;
}

static Product *get_or_create_product(Store *s, const char *pid, const char *name){
    Product *prev=NULL;
    Product *curr=s->products;
    while(curr!=NULL && strcmp(curr->id, pid)<0){
        prev=curr; //prev walk right behind curr!
        curr=curr->next; //walks down the products until curr->id is bigger or equal to pid. if equal, it gets, if bigger, creates
    }

    if (curr!=NULL && strcmp(curr->id, pid)==0){return curr;}//to get the product

    Product *p=malloc(sizeof(Product));
    if(p==NULL){exit(1);}
    strcpy(p->id, pid);
    strcpy(p->name, name);
    p->price=-1;
    p->head=NULL;
    p->tail=NULL;
    p->next=curr;
    if(prev==NULL){
        s->products=p;
    } else{
        prev->next=p;
    }
    return p;
}
void store_init(Store *s){
    s->products=NULL;
    s->next_batch_id=1;
    s->revenue=0;
    s->cogs=0;
    s->gift_cost=0;
    s->promo_a=NULL;
    s->promo_b=NULL;
    s->promo_n=0;
    s->promo_p=0;
    for(int i=0;i<MAX_CARTS;i++){
        s->carts[i].active=0;
        s->carts[i].items=NULL;
    }
}
static void clear_cart(Cart *c){
    CartItem *curr=c->items;
    while(curr!=NULL){
        CartItem *next_item=curr->next;
        free(curr);
        curr=next_item;
    }
    c->items=NULL;
    c->active=0;
}
void store_free(Store *s){
    for(int i=0;i<MAX_CARTS;i++){
        clear_cart(&s->carts[i]);
    }
    Product *curr=s->products;
    if(curr==NULL){return;}
    while(curr!=NULL){
        Product *next_prod=curr->next;
        
        Batch *b=curr->head;
        while(b!=NULL){
            Batch *next_batch = b->next;
            free(b);
            b=next_batch;
        }
        free(curr);
        curr=next_prod;
    }
    s->products=NULL; //we dont free(s) because in main.c, store s is a normal local variable created on the stack, not created with malloc. 
    //we set s->products as NULL because after doing free(curr) on the first product, s->products is still holding the old memory address (pointing to the absolute nothing, lol)
    //setting s->products=NULL clears it so nothing accidentally follows it onto freed memory.
}

void cmd_import(Store *s, const char *filename){
    FILE *fp=fopen(filename, "r");
    if(fp==NULL){
        printf("ERR FILE_OPEN\n");
        return;
    }
    char line[135];
    int count=0;

    while(fgets(line, sizeof(line), fp)!=NULL){
        line[strcspn(line, "\r\n")]='\0'; //replaces \n with \0 so the compiler knows where the string ends
        char *hash=strstr(line, "###");
        char *arroba=strstr(line, "@@@");
        char *amper=strstr(line, "&&&");

        *hash='\0';
        *arroba='\0';
        *amper='\0';

        char *pid=line;
        char *name=hash+3;
        int qty=atoi(arroba+3);
        int unit_cost=atoi(amper+3);

        Product *p=get_or_create_product(s, pid, name);
        add_batch(p, s->next_batch_id++, qty, unit_cost);
        count++;
    }
    printf("OK IMPORT %d\n", count); //prints numbers of batches imported.
    fclose(fp);
}

static Product *find_product(const Store *s, const char *pid){
    Product *curr=s->products;
    while(curr!=NULL && strcmp(curr->id, pid)<0){
        curr=curr->next;
    }
    if(curr!=NULL && strcmp(curr->id, pid)==0){
        return curr;
    } else {
        return NULL;
    }
}

void cmd_price(Store *s, const char*pid, int price){
    Product *p=find_product(s, pid);
    if (p==NULL){
        printf("ERR NO_PRODUCT\n");
        return;
    }
    p->price=price;
    printf("OK PRICE %s %d\n", p->id, p->price);
}

static int product_total_stock(const Product *p){//i actually thought of this function on my own, be proud
    int stock=0;
    for(Batch *b=p->head; b!=NULL; b=b->next){
        stock+=b->qty;
    }
    return stock;
}

void cmd_query(const Store *s, const char *pid){
    Product *p=find_product(s, pid);
    if(p==NULL){
        printf("ERR NO_PRODUCT\n");
        return;
    }

    char str[12];
    snprintf(str, sizeof(str), "%d", p->price);
    int stock=product_total_stock(p);
    printf("QUERY %s %s price=%s stock=%d\n", p->id, p->name, (p->price==-1)?"none":str, stock);
    for(Batch *b=p->head; b!=NULL; b=b->next){
        printf("  #%d qty=%d cost=%d\n", b->id, b->qty, b->unit_cost);
    }
}

void cmd_report(const Store *s){
    printf("REPORT\n");
    Product *curr=s->products;
    while(curr!=NULL){
        int stock=product_total_stock(curr);
        if(stock>0){
            int value=0;
            for(Batch *b=curr->head; b!=NULL; b=b->next){
                value+= (b->qty) * (b->unit_cost);
            }
            printf("  %s stock=%d value=%d\n", curr->id, stock, value);
        }
        curr=curr->next;
    }
    printf("REVENUE %d\n", s->revenue);
    printf("COGS %d\n", s->cogs);
    printf("GIFTCOST %d\n", s->gift_cost);
    printf("PROFIT %d\n", (s->revenue)-(s->cogs)-(s->gift_cost));
}

void cmd_cart(Store *s, const char *cid){
    for(int i=0;i<MAX_CARTS;i++){
        if(s->carts[i].active==0){
            s->carts[i].active=1;
            strcpy(s->carts[i].id, cid);
            s->carts[i].items=NULL; //good habit even tho store_init and clear_cart already set it
            printf("OK CART %s\n", cid);
            return;
        }
    }
}

void cmd_add(Store *s, const char *cid, const char *pid, int qty){
    //check cart existence
    Cart *cart=NULL;
    for(int i=0;i<MAX_CARTS;i++){
        if(s->carts[i].active && strcmp(s->carts[i].id, cid)==0){
            cart=&s->carts[i];
            break;
        }
    }
    if(cart==NULL){
        printf("ERR NO_CART\n");
        return;
    }
    //check product existence
    Product *p=find_product(s, pid);
    if(p==NULL){
        printf("ERR NO_PRODUCT\n");
        return;
    }
    CartItem *curr=cart->items;
    CartItem *prev=NULL;

    while(curr!=NULL && strcmp(curr->pid->id, pid)<0){
        prev=curr;
        curr=curr->next;
    }

    if(curr!=NULL && strcmp(curr->pid->id, pid)==0){
        curr->qty+=qty;
        printf("OK ADD %s %s %d\n", cid, pid, curr->qty);
        return;
    }

    CartItem *item=malloc(sizeof(CartItem));
    if(item==NULL)exit(1);
    item->pid=p;
    item->qty=qty;
    item->next=curr;
    if(prev==NULL){
        cart->items=item;
    } else {
        prev->next=item;
    }
    printf("OK ADD %s %s %d\n", cid, pid, item->qty);
}

static void pop_first_batch(Product *p){
    Batch *b=p->head;
    if(b==NULL)return;
    p->head=b->next;
    if(p->head==NULL)p->tail=NULL; //no more batched available
    free(b);
}

void cmd_checkout(Store *s, const char *cid){
    //look for cart
    Cart *cart=NULL;
    for(int i=0;i<MAX_CARTS;i++){
        if(s->carts[i].active && strcmp(s->carts[i].id, cid)==0){
            cart=&s->carts[i];
            break;
        }
    }
    if(cart==NULL){
        printf("ERR NO_CART\n");
        return;
    }
    //check theres stock available and theeres a porice set
    CartItem *ci= cart->items;
    while(ci!=NULL){
        if(ci->pid->price==-1){
            printf("ERR NO_PRICE\n");
            clear_cart(cart);
            return;
        }
        if(product_total_stock(ci->pid)<(ci->qty)){
            printf("ERR INSUFFICIENT %s\n", ci->pid->id);
            clear_cart(cart);
            return;
        }
        ci=ci->next;
    }
    //receipt and revenue, reduct FIFO batches, sum total and cost
    int total=0;
    int cost=0;
    int promo_triggered=0;
    if(s->promo_a!=NULL){
        CartItem *carti=cart->items;
        while(carti!=NULL){
            if(strcmp(carti->pid->id, s->promo_a->id)==0 && (carti->qty>=s->promo_n)){
                promo_triggered=1;
            }
            carti=carti->next;
        }
    }
    printf("RECEIPT %s\n", cid);

    for (CartItem *ci = cart->items; ci != NULL; ci = ci->next) {
        int sub=0;
        if(promo_triggered==1 && ci->pid==s->promo_b){
            sub=(ci->pid->price * ci->qty * s->promo_p + 50) / 100;
            total += sub;
            printf("  %s x%d @%d *%d%% = %d\n", ci->pid->id, ci->qty, ci->pid->price, s->promo_p, sub);
        } else{
            sub = ci->pid->price * ci->qty;
            total += sub;
            printf("  %s x%d @%d = %d\n", ci->pid->id, ci->qty, ci->pid->price, sub);
        }
        
        int need = ci->qty;
        while (need > 0) {
            Batch *b = ci->pid->head;
            if (b->qty <= need) {
                cost += b->qty * b->unit_cost;
                need -= b->qty;
                pop_first_batch(ci->pid); // removes & frees empty batch!
            } else {
                cost += need * b->unit_cost;
                b->qty -= need;
                need = 0;
            }
        }
    }

    // 4. Print summary, update store totals, and close cart
    printf("TOTAL %d\n", total);
    printf("COST %d\n", cost);
    int gifts=total/1000;
    int gifts_given=0;
    int gift_cost=0;
    for(int g=0;g<gifts;g++){
        Product *best=NULL;
        int best_margin=0;
        for(Product *p=s->products;p!=NULL;p=p->next){
            if(p->price==-1 || p->head==NULL){
                continue;
            }
            int margin=p->price-p->head->unit_cost;
            if(margin<best_margin||best==NULL){
                best=p;
                best_margin=margin;
            }
        }
        if(best==NULL){
            break;
        }
        printf("GIFT %s @%d\n", best->id, best->head->unit_cost);
        gift_cost+=best->head->unit_cost;
        gifts_given++;
        best->head->qty--;
        if(best->head->qty==0){
            pop_first_batch(best);
        }
    }
    if(gifts_given==0){
        printf("GIFT none\n");
    } else if(gifts_given<gifts){
        printf("GIFT_SHORT %d\n", gifts - gifts_given);
    }
    
    int profit = total - cost - gift_cost;
    printf("PROFIT %d\n", profit);
    s->revenue += total;
    s->cogs += cost;
    s->gift_cost+=gift_cost;
    clear_cart(cart);
}
void cmd_promo(Store *s, const char *promo_a, int promo_n, const char *promo_b, int promo_p){
    s->promo_a=find_product(s, promo_a);
    s->promo_b=find_product(s, promo_b);
    s->promo_n=promo_n;
    s->promo_p=promo_p;
    printf("OK PROMO\n");
}
static int products_count(Store *s){
    int count=0;
    Product *p=s->products;
    while(p!=NULL){
        count++;
        p=p->next;
    }
    return count;
}
static int batches_count(Product *p){
    int count=0;
    Batch *b=p->head;
    while(b!=NULL){
        count++;
        b=b->next;
    }
    return count;
}
void cmd_save(Store *s, const char *filename){
    FILE *fp=fopen(filename, "w");
    if(fp==NULL){
        printf("ERR FILE_OPEN\n");
        return;
    }
    fprintf(fp, "NEXT_BATCH %d\n", s->next_batch_id);
    int product_count=products_count(s);
    fprintf(fp, "PRODUCTS %d\n", product_count);
    Product *p=s->products;
    for(int k=0;k<product_count;k++){
        fprintf(fp, "%s %d\n", p->id, p->price);
        fprintf(fp, "%s\n", p->name);
        p=p->next;
    }
    if(s->promo_a!=NULL){
        fprintf(fp, "PROMO 1\n");
        fprintf(fp, "%s %d %s %d\n", s->promo_a->id, s->promo_n, s->promo_b->id, s->promo_p);
    } else {
        fprintf(fp, "PROMO 0\n");
    }
    fprintf(fp, "TOTALS %d %d %d\n", s->revenue, s->cogs, s->gift_cost);
    int total_batches=0;

    for(Product *p=s->products; p!=NULL; p=p->next){
        total_batches+=batches_count(p);
    }
    fprintf(fp, "BATCHES %d\n", total_batches);
    for(Product *p=s->products;p!=NULL;p=p->next){
        for(Batch *b=p->head;b!=NULL;b=b->next){
            fprintf(fp, "%s %d %d %d\n", p->id, b->id, b->qty, b->unit_cost);
        }
    }
    fclose(fp);
    printf("OK SAVE\n");
}
static void read_line(FILE *fp, char *buf, int size){
    if(fgets(buf, size, fp)!=NULL){
        buf[strcspn(buf, "\r\n")]='\0';
    }
}
void cmd_load(Store *s, const char *filename){
    FILE *fp=fopen(filename, "r");
    if(fp==NULL){
        printf("ERR FILE_OPEN\n");
        return;
    }
    store_free(s);
    store_init(s);
    //next batch
    char line[135];
    read_line(fp, line, sizeof(line));
    sscanf(line, "NEXT_BATCH %d", &s->next_batch_id);
    //products
    int pcount=0;
    read_line(fp, line, sizeof(line));
    sscanf(line, "PRODUCTS %d", &pcount);
    for(int i=0;i<pcount;i++){
        char pid[16];
        int price;
        read_line(fp, line, sizeof(line));
        sscanf(line, "%15s %d", pid, &price);
        read_line(fp, line, sizeof(line));
        Product *p=get_or_create_product(s, pid, line);
        p->price=price;
    }
    //promo
    int promo_count=0;
    read_line(fp, line, sizeof(line));
    sscanf(line, "PROMO %d", &promo_count);

    if(promo_count==1){
        char a[16], b[16];
        int n, p;
        read_line(fp, line, sizeof(line));
        sscanf(line, "%15s %d %15s %d", a, &n, b, &p);
        s->promo_a=find_product(s, a);
        s->promo_b=find_product(s, b);
        s->promo_n=n;
        s->promo_p=p;
    }

    //totals
    read_line(fp, line, sizeof(line));
    sscanf(line, "TOTALS %d %d %d", &s->revenue, &s->cogs, &s->gift_cost);

    //batches
    int bcount=0;
    read_line(fp, line, sizeof(line));
    sscanf(line, "BATCHES %d", &bcount);

    for(int i=0;i<bcount;i++){
        read_line(fp, line, sizeof(line));
        char pid[16];
        int bid, qty, unit_cost;
        sscanf(line, "%15s %d %d %d", pid, &bid, &qty, &unit_cost);
        Product *p=find_product(s, pid);
        add_batch(p, bid, qty, unit_cost);
    }
    fclose(fp);
    printf("OK LOAD\n");
}