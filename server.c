#include "common.h"

Stock market[MAX_STOCKS] = {
    {"AAPL", 150.0, 150.0, 150.0, 150.0, 0, 0.0},
    {"GOOG", 2800.0, 2800.0, 2800.0, 2800.0, 0, 0.0},
    {"TSLA", 700.0, 700.0, 700.0, 700.0, 0, 0.0},
    {"AMZN", 3400.0, 3400.0, 3400.0, 3400.0, 0, 0.0},
    {"MSFT", 300.0, 300.0, 300.0, 300.0, 0, 0.0}
};

int server_socket;
int client_sockets[10];
int client_count = 0;
pthread_mutex_t market_mutex = PTHREAD_MUTEX_INITIALIZER;

// --- MARKET SIMULATION THREAD ---
void *market_engine(void *arg) {
    while(1) {
        pthread_mutex_lock(&market_mutex);
        for(int i=0; i<MAX_STOCKS; i++) {
            // Random Walk with Volatility
            double volatility = (rand() % 300 - 150) / 100.0; // -1.50 to +1.50
            market[i].price += volatility;
            if(market[i].price < 1.0) market[i].price = 1.0;
            
            // Update Stats
            if(market[i].price > market[i].high) market[i].high = market[i].price;
            if(market[i].price < market[i].low) market[i].low = market[i].price;
            market[i].percent_change = ((market[i].price - market[i].open_price) / market[i].open_price) * 100.0;
        }
        pthread_mutex_unlock(&market_mutex);

        // Broadcast Prices to Clients
        char msg[MAX_MSG];
        for(int i=0; i<MAX_STOCKS; i++) {
            snprintf(msg, sizeof(msg), "MD|%s|%.2f", market[i].symbol, market[i].price);
            for(int j=0; j<client_count; j++) {
                if(client_sockets[j] > 0) send(client_sockets[j], msg, strlen(msg), 0);
            }
        }
        usleep(500000); // Update every 0.5s
    }
    return NULL;
}

// --- CLIENT HANDLER THREAD ---
void *client_handler(void *socket_desc) {
    int sock = *(int*)socket_desc;
    char buffer[MAX_MSG];
    int read_size;

    while((read_size = recv(sock, buffer, sizeof(buffer), 0)) > 0) {
        buffer[read_size] = '\0';
        
        char type[10], sym[10];
        int qty;
        if(sscanf(buffer, "ORD|%[^|]|%[^|]|%d", type, sym, &qty) == 3) {
            pthread_mutex_lock(&market_mutex);
            double fill_price = 0.0;
            int idx = -1;
            
            // Execute Trade
            for(int i=0; i<MAX_STOCKS; i++) {
                if(strcmp(market[i].symbol, sym) == 0) {
                    market[i].volume += qty;
                    fill_price = market[i].price;
                    idx = i;
                    break;
                }
            }
            pthread_mutex_unlock(&market_mutex);

            // Send Confirmation
            if(idx != -1) {
                char reply[MAX_MSG];
                snprintf(reply, sizeof(reply), "FILL|%s|%s|%d|%.2f", type, sym, qty, fill_price);
                send(sock, reply, strlen(reply), 0);
            }
        }
    }
    
    close(sock);
    return NULL;
}

// --- UI DASHBOARD THREAD ---
void *dashboard_display(void *arg) {
    printf(CLEAR_SCREEN); // Clear once at start
    while(1) {
        // Use CURSOR_HOME to overwrite instead of clearing (reduces flicker)
        printf(CURSOR_HOME);
        printf(BOLD COLOR_CYAN "================= WALL STREET EXCHANGE =================\n" COLOR_RESET);
        printf("Active Traders: %d\n\n", client_count);

        printf(BOLD "%-8s %-10s %-10s %-12s %-10s\n" COLOR_RESET, 
               "SYMBOL", "PRICE", "%CHG", "VOLUME", "STATUS");
        printf("----------------------------------------------------------\n");

        pthread_mutex_lock(&market_mutex);
        
        for(int i=0; i<MAX_STOCKS; i++) {
            char *color = (market[i].percent_change >= 0) ? COLOR_GREEN : COLOR_RED;
            char *arrow = (market[i].percent_change >= 0) ? "▲" : "▼";
            
            printf("%-8s $%-9.2f %s%s %-8.2f%%%s %-12d %s\n", 
                market[i].symbol, 
                market[i].price, 
                color, arrow, market[i].percent_change, COLOR_RESET,
                market[i].volume,
                (abs(market[i].percent_change) > 10.0) ? BOLD COLOR_RED "VOLATILE" COLOR_RESET : "NORMAL");
        }
        
        pthread_mutex_unlock(&market_mutex);
        printf("\n" COLOR_YELLOW "[Server Log]" COLOR_RESET ": Market Active. Processing orders...\n");
        
        usleep(REFRESH_RATE_US);
    }
    return NULL;
}

int main() {
    struct sockaddr_in server, client;
    
    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(PORT);
    int opt = 1;
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    if(bind(server_socket, (struct sockaddr *)&server, sizeof(server)) < 0) {
        perror("Bind failed"); return 1;
    }
    listen(server_socket, 3);

    pthread_t t_market, t_ui;
    pthread_create(&t_market, NULL, market_engine, NULL);
    pthread_create(&t_ui, NULL, dashboard_display, NULL);

    while(1) {
        int c = sizeof(struct sockaddr_in);
        int new_sock = accept(server_socket, (struct sockaddr *)&client, (socklen_t*)&c);
        if(new_sock < 0) continue;
        client_sockets[client_count++] = new_sock;
        pthread_t t_client;
        pthread_create(&t_client, NULL, client_handler, (void*)&new_sock);
    }
    return 0;
}
