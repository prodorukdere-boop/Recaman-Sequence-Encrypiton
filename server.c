#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define BUFFER_SIZE 16384

typedef struct {
    char letter;
    int code;
} CipherMap;

static const CipherMap CIPHER_TABLE[26] = {
    {'A',14},{'B',16},{'C',19},{'D',15},{'E',20},
    {'F',13},{'G',29},{'H',25},{'I',17},{'J',24},
    {'K',18},{'L',10},{'M',32},{'N',22},{'O',33},
    {'P',21},{'Q',34},{'R',35},{'S',37},{'T',47},
    {'U',38},{'V',46},{'W',27},{'X',60},{'Y',26},{'Z',48}
};

int get_code_for_letter(char ch) {
    ch = (char)toupper((unsigned char)ch);
    for (int i = 0; i < 26; i++)
        if (CIPHER_TABLE[i].letter == ch) return CIPHER_TABLE[i].code;
    return -1;
}

char get_letter_for_code(int code) {
    for (int i = 0; i < 26; i++)
        if (CIPHER_TABLE[i].code == code) return CIPHER_TABLE[i].letter;
    return '?';
}

void url_decode(char *dst, const char *src) {
    while (*src) {
        if (*src == '%' && isxdigit((unsigned char)src[1]) &&
            isxdigit((unsigned char)src[2])) {
            char hex[3] = { src[1], src[2], '\0' };
            *dst++ = (char)strtol(hex, NULL, 16);
            src += 3;
        } else if (*src == '+') {
            *dst++ = ' ';
            src++;
        } else {
            *dst++ = *src++;
        }
    }
    *dst = '\0';
}

void get_form_value(const char *body, const char *name, char *out, size_t out_size) {
    char copy[BUFFER_SIZE];
    snprintf(copy, sizeof(copy), "%s", body);
    out[0] = '\0';

    char *saveptr = NULL;
    for (char *part = strtok_r(copy, "&", &saveptr);
         part != NULL; part = strtok_r(NULL, "&", &saveptr)) {
        char *equals = strchr(part, '=');
        if (!equals) continue;
        *equals = '\0';
        if (strcmp(part, name) == 0) {
            char decoded[BUFFER_SIZE];
            url_decode(decoded, equals + 1);
            snprintf(out, out_size, "%s", decoded);
            return;
        }
    }
}

void encrypt_text(const char *input, int key, char *output, size_t size) {
    output[0] = '\0';
    int first = 1;
    for (size_t i = 0; input[i] && strlen(output) + 16 < size; i++) {
        unsigned char ch = (unsigned char)input[i];
        int code = (ch < 128) ? get_code_for_letter((char)ch) : -1;

        if (code >= 0) {
            char part[32];
            snprintf(part, sizeof(part), "%s%d", first ? "" : "-", code + key);
            strncat(output, part, size - strlen(output) - 1);
            first = 0;
        } else {
            char part[2] = {(char)ch, '\0'};
            strncat(output, part, size - strlen(output) - 1);
            first = 1;
        }
    }
}

void decrypt_text(const char *input, int key, char *output, size_t size) {
    output[0] = '\0';
    size_t used = 0;
    int i = 0;
    int len = (int)strlen(input);

    while (i < len && used + 2 < size) {
        if (isdigit((unsigned char)input[i])) {
            int value = 0;
            while (i < len && isdigit((unsigned char)input[i])) {
                if (value < 1000000) value = value * 10 + (input[i] - '0');
                i++;
            }
            char letter = get_letter_for_code(value - key);
            output[used++] = letter;
            output[used] = '\0';

            if (i < len && input[i] == '-' && i + 1 < len &&
                isdigit((unsigned char)input[i + 1])) {
                i++; /* Kodlar arasindaki ayirac */
            }
        } else {
            output[used++] = input[i++];
            output[used] = '\0';
        }
    }
}

void send_response(int client, const char *status, const char *type,
                   const char *body) {
    char header[1024];
    int body_len = (int)strlen(body);
    snprintf(header, sizeof(header),
        "HTTP/1.1 %s\r\n"
        "Content-Type: %s; charset=utf-8\r\n"
        "Content-Length: %d\r\n"
        "Connection: close\r\n"
        "Access-Control-Allow-Origin: *\r\n\r\n",
        status, type, body_len);
    send(client, header, strlen(header), 0);
    send(client, body, body_len, 0);
}

void json_escape(const char *src, char *dst, size_t size) {
    size_t j = 0;
    for (size_t i = 0; src[i] && j + 3 < size; i++) {
        unsigned char c = (unsigned char)src[i];
        if (c == '"' || c == '\\') {
            dst[j++] = '\\';
            dst[j++] = (char)c;
        } else if (c == '\n') {
            dst[j++] = '\\'; dst[j++] = 'n';
        } else if (c == '\r') {
            dst[j++] = '\\'; dst[j++] = 'r';
        } else if (c >= 32) {
            dst[j++] = (char)c;
        }
    }
    dst[j] = '\0';
}

void handle_client(int client) {
    char request[BUFFER_SIZE];
    int received = 0;
    while (received < (int)sizeof(request) - 1) {
        int n = (int)recv(client, request + received,
                          sizeof(request) - 1 - received, 0);
        if (n <= 0) break;
        received += n;
        request[received] = '\0';
        char *header_end = strstr(request, "\r\n\r\n");
        if (header_end) {
            int content_length = 0;
            char *cl = strstr(request, "Content-Length:");
            if (cl) content_length = atoi(cl + 15);
            int header_size = (int)(header_end + 4 - request);
            if (received >= header_size + content_length) break;
            if (content_length == 0) break;
        }
    }
    request[received] = '\0';

    char method[8] = {0}, path[256] = {0};
    sscanf(request, "%7s %255s", method, path);

    if (strcmp(method, "GET") == 0 && (strcmp(path, "/") == 0 || strcmp(path, "/index.html") == 0)) {
        FILE *f = fopen("index.html", "rb");
        if (!f) {
            send_response(client, "500 Internal Server Error", "text/plain",
                          "index.html dosyasi bulunamadi.");
        } else {
            char page[BUFFER_SIZE * 4];
            size_t n = fread(page, 1, sizeof(page) - 1, f);
            page[n] = '\0';
            fclose(f);
            send_response(client, "200 OK", "text/html", page);
        }
    } else if (strcmp(method, "GET") == 0 && strcmp(path, "/style.css") == 0) {
        FILE *f = fopen("style.css", "rb");
        if (!f) {
            send_response(client, "404 Not Found", "text/plain", "Dosya bulunamadi.");
        } else {
            char css[BUFFER_SIZE * 2];
            size_t n = fread(css, 1, sizeof(css) - 1, f);
            css[n] = '\0';
            fclose(f);
            send_response(client, "200 OK", "text/css", css);
        }
    } else if (strcmp(method, "GET") == 0 && strcmp(path, "/app.js") == 0) {
        FILE *f = fopen("app.js", "rb");
        if (!f) {
            send_response(client, "404 Not Found", "text/plain", "app.js dosyasi bulunamadi.");
        } else {
            char js[BUFFER_SIZE * 2];
            size_t n = fread(js, 1, sizeof(js) - 1, f);
            js[n] = '\0';
            fclose(f);
            send_response(client, "200 OK", "application/javascript", js);
        }
    } else if (strcmp(method, "POST") == 0 &&
              (strcmp(path, "/api/encrypt") == 0 || strcmp(path, "/api/decrypt") == 0)) {
        char *body = strstr(request, "\r\n\r\n");
        if (!body) {
            send_response(client, "400 Bad Request", "application/json",
                          "{\"error\":\"Gecersiz istek.\"}");
            return;
        }
        body += 4;

        char text[BUFFER_SIZE], key_text[64], result[BUFFER_SIZE];
        char escaped[BUFFER_SIZE * 2], json[BUFFER_SIZE * 2 + 64];
        get_form_value(body, "text", text, sizeof(text));
        get_form_value(body, "key", key_text, sizeof(key_text));

        char *endptr;
        long key = strtol(key_text, &endptr, 10);
        if (key_text[0] == '\0' || *endptr != '\0' || key > 1000000 || key < -1000000) {
            send_response(client, "400 Bad Request", "application/json",
                          "{\"error\":\"Anahtar -1000000 ile 1000000 arasinda bir tam sayi olmalidir.\"}");
            return;
        }

        if (strcmp(path, "/api/encrypt") == 0)
            encrypt_text(text, (int)key, result, sizeof(result));
        else
            decrypt_text(text, (int)key, result, sizeof(result));

        json_escape(result, escaped, sizeof(escaped));
        snprintf(json, sizeof(json), "{\"result\":\"%s\"}", escaped);
        send_response(client, "200 OK", "application/json", json);
    } else {
        send_response(client, "404 Not Found", "text/plain", "Sayfa bulunamadi.");
    }
}

int main(void) {
    int server = socket(AF_INET, SOCK_STREAM, 0);
    if (server < 0) {
        perror("Sunucu soketi olusturulamadi");
        return 1;
    }

    int opt = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in address;
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    const char *port_env = getenv("PORT");
    int port = (port_env && *port_env) ? atoi(port_env) : 8080;
    if (port < 1 || port > 65535) port = 8080;
    address.sin_port = htons((unsigned short)port);

    if (bind(server, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("8080 portuna baglanilamadi");
        close(server);
        return 1;
    }

    if (listen(server, 10) < 0) {
        perror("Sunucu baslatilamadi");
        close(server);
        return 1;
    }

    printf("\nRecaman Cipher sunucusu baslatildi.\n");
    printf("Sunucu %d portunda dinlemede.\n", port);
    printf("Durdurmak icin Ctrl+C tuslarina basin.\n\n");

    while (1) {
        int client = accept(server, NULL, NULL);
        if (client >= 0) {
            handle_client(client);
            close(client);
        }
    }

    close(server);
    return 0;
}
