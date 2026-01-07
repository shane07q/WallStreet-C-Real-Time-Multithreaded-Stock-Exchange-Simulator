#include "common.h"

typedef struct {
    char symbol[10];
    int quantity;
    double avg_cost;
} Position;

typedef struct {
    double cash;
    Position holdings[MAX_STOCKS];
    double total_value;
} Portfolio;

// Use designated initializers
Portfolio my_portfolio = { .cash = 10000.0, .total_value = 10000.0 }; 

int sock;
Stock market_view[MAX_STOCKS];
pthread_mutex_t data_mutex = PTHREAD_MUTEX_INITIALIZER;
int is_manual_mode = 0;

// --- NETWORK THREAD ---
void *server_listener(void *arg) {
    char buffer[MAX_MSG];
    int read_size;

    while((read_size = recv(sock, buffer, sizeof(buffer), 0)) > 0) {
        buffer[read_size] = '\0';
        char *msg = strtok(buffer, "|");
        
        if(msg && strcmp(msg, "MD") == 0) {
            char *sym = strtok(NULL, "|");
            char *price_str = strtok(NULL, "|");
            if(sym && price_str) {
                double price = atof(price_str);
                pthread_mutex_lock(&data_mutex);
                for(int i=0; i<MAX_STOCKS; i++) {
                    if(strcmp(market_view[i].symbol, sym) == 0 || strlen(market_view[i].symbol) == 0) {
                         strcpy(market_view[i].symbol, sym);
                         market_view[i].price = price;
                         break;
                    }
                }
                pthread_mutex_unlock(&data_mutex);
            }
        } 
        else if (msg && strcmp(msg, "FILL") == 0) {
            char *type = strtok(NULL, "|");
            char *sym = strtok(NULL, "|");
            int qty = atoi(strtok(NULL, "|"));
            double price = atof(strtok(NULL, "|"));

            pthread_mutex_lock(&data_mutex);
            if(strcmp(type, "BUY") == 0) {
                my_portfolio.cash -= (qty * price);
                for(int i=0; i<MAX_STOCKS; i++) {
                    if(strlen(my_portfolio.holdings[i].symbol) == 0 || strcmp(my_portfolio.holdings[i].symbol, sym) == 0) {
                        strcpy(my_portfolio.holdings[i].symbol, sym);
                        // Update Average Cost
                        double total_cost = (my_portfolio.holdings[i].quantity * my_portfolio.holdings[i].avg_cost) + (qty * price);
                        my_portfolio.holdings[i].quantity += qty;
                        my_portfolio.holdings[i].avg_cost = total_cost / my_portfolio.holdings[i].quantity;
                        break;
                    }
                }
            } else {
                my_portfolio.cash += (qty * price);
                for(int i=0; i<MAX_STOCKS; i++) {
                    if(strcmp(my_portfolio.holdings[i].symbol, sym) == 0) {
                        my_portfolio.holdings[i].quantity -= qty;
                        if(my_portfolio.holdings[i].quantity == 0) my_portfolio.holdings[i].avg_cost = 0;
                        break;
                    }
                }
            }
            pthread_mutex_unlock(&data_mutex);
        }
    }
    return NULL;
}

// --- COMPUTER TRADER (BOT) ---
void *auto_trader(void *arg) {
    while(1) {
        sleep(1); // High frequency trading
        pthread_mutex_lock(&data_mutex);
        int idx = rand() % MAX_STOCKS;
        if(strlen(market_view[idx].symbol) > 0) {
            char msg[MAX_MSG];
            // Simple Strategy: Randomly buy/sell
            if(rand() % 2 == 0 && my_portfolio.cash > market_view[idx].price * 5) {
                snprintf(msg, sizeof(msg), "ORD|BUY|%s|5", market_view[idx].symbol);
                send(sock, msg, strlen(msg), 0);
            } else if (my_portfolio.holdings[idx].quantity > 0) {
                snprintf(msg, sizeof(msg), "ORD|SELL|%s|5", market_view[idx].symbol);
                send(sock, msg, strlen(msg), 0);
            }
        }
        pthread_mutex_unlock(&data_mutex);
    }
    return NULL;
}

// --- MANUAL TRADER (USER INPUT) ---
void *manual_input_handler(void *arg) {
    char input[100];
    char action[10], sym[10];
    int qty;
    
    while(1) {
        // Position cursor at bottom
        printf("\033[20;0H"); 
        printf(BOLD COLOR_YELLOW "COMMAND (BUY/SELL SYMBOL QTY) > " COLOR_RESET);
        fflush(stdout);
        
        if(fgets(input, 100, stdin)) {
            if(sscanf(input, "%s %s %d", action, sym, &qty) == 3) {
                char msg[MAX_MSG];
                // Convert action to uppercase
                if(strcasecmp(action, "buy") == 0) strcpy(action, "BUY");
                if(strcasecmp(action, "sell") == 0) strcpy(action, "SELL");

                snprintf(msg, sizeof(msg), "ORD|%s|%s|%d", action, sym, qty);
                send(sock, msg, strlen(msg), 0);
                
                // Clear input line visual feedback
                printf("\033[21;0H" COLOR_GREEN "Order Sent: %s %d %s" COLOR_RESET, action, qty, sym);
            } else {
                printf("\033[21;0H" COLOR_RED "Invalid Format. Use: BUY AAPL 10" COLOR_RESET);
            }
        }
    }
    return NULL;
}

// --- UI DASHBOARD ---
void *client_dashboard(void *arg) {
    printf(CLEAR_SCREEN);
    while(1) {
        printf(CURSOR_HOME);
        printf(BOLD COLOR_BLUE "=============== %s PORTFOLIO ===============" COLOR_RESET "\n", 
               is_manual_mode ? "USER" : "BOT");
        
        pthread_mutex_lock(&data_mutex);
        
        double stock_val = 0;
        double total_pnl = 0;

        printf(BOLD "%-8s %-8s %-10s %-10s %-10s\n" COLOR_RESET, 
               "SYMBOL", "SHARES", "PRICE", "VALUE", "P&L");
        printf("----------------------------------------------------\n");

        for(int i=0; i<MAX_STOCKS; i++) {
            if(my_portfolio.holdings[i].quantity > 0) {
                 double current_p = 0;
                 for(int j=0; j<MAX_STOCKS; j++) {
                     if(strcmp(market_view[j].symbol, my_portfolio.holdings[i].symbol)==0)
                         current_p = market_view[j].price;
                 }
                 double val = my_portfolio.holdings[i].quantity * current_p;
                 double cost = my_portfolio.holdings[i].quantity * my_portfolio.holdings[i].avg_cost;
                 double pnl = val - cost;
                 stock_val += val;
                 total_pnl += pnl;

                 char *pnl_color = (pnl >= 0) ? COLOR_GREEN : COLOR_RED;

                printf("%-8s %-8d $%-9.2f $%-9.2f %s$%.2f%s\n", 
                    my_portfolio.holdings[i].symbol, 
                    my_portfolio.holdings[i].quantity,
                    current_p,
                    val,
                    pnl_color, pnl, COLOR_RESET);
            }
        }
        
        double total = my_portfolio.cash + stock_val;
        double total_pnl_all = total - 10000.0;
        char *tot_color = (total_pnl_all >= 0) ? COLOR_GREEN : COLOR_RED;

        printf("----------------------------------------------------\n");
        printf("CASH : $%10.2f\n", my_portfolio.cash);
        printf("TOTAL: " BOLD "$%10.2f" COLOR_RESET "  (Total P&L: %s$%.2f%s)\n", 
               total, tot_color, total_pnl_all, COLOR_RESET);

        pthread_mutex_unlock(&data_mutex);
        
        if(!is_manual_mode) {
            printf("\n" COLOR_CYAN "[Bot Trading Active...]" COLOR_RESET "\n");
        } else {
            // Ensure we don't overwrite the input line area too aggressively
            printf("\n\n\n"); 
        }
        usleep(REFRESH_RATE_US);
    }
    return NULL;
}

int main() {
    struct sockaddr_in server;
    srand(time(NULL) ^ getpid());

    printf(CLEAR_SCREEN);
    printf(BOLD "Select Trader Mode:\n" COLOR_RESET);
    printf("1. Manual Trader (User Input)\n");
    printf("2. Computer Trader (Auto Bot)\n");
    printf("Choice > ");
    int choice;
    scanf("%d", &choice);
    // Consume newline
    getchar(); 

    is_manual_mode = (choice == 1);

    sock = socket(AF_INET, SOCK_STREAM, 0);
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = inet_addr(SERVER_IP);
    server.sin_port = htons(PORT);

    if(connect(sock, (struct sockaddr *)&server, sizeof(server)) < 0) {
        perror("Connection failed"); return 1;
    }

    pthread_t t_list, t_logic, t_ui;
    pthread_create(&t_list, NULL, server_listener, NULL);
    
    if(is_manual_mode) {
        pthread_create(&t_logic, NULL, manual_input_handler, NULL);
    } else {
        pthread_create(&t_logic, NULL, auto_trader, NULL);
    }
    
    pthread_create(&t_ui, NULL, client_dashboard, NULL);

    pthread_join(t_ui, NULL);
    return 0;
}
