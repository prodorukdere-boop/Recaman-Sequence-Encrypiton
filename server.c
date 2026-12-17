#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
 
// Harflerin sayisal karsiliklari
static const int codes[26] = {
   14, 16, 19, 15, 20, 13, 29, 25, 17,
   24, 18, 10, 32, 22, 33, 21, 34, 35,
   37, 47, 38, 46, 27, 60, 26, 48
};
 
// Harfin sayisal karsiligini bulur
int get_code_for_letter(char ch) {
   int c = toupper((unsigned char)ch);
 
   if (c >= 'A' && c <= 'Z')
       return codes[c - 'A'];
 
   return -1;
}
 
// Sayinin hangi harfe ait oldugunu bulur
char get_letter_for_code(int code) {
   for (int i = 0; i < 26; i++) {
       if (codes[i] == code)
           return 'A' + i;
   }
 
   return '?';
}
 
// Harflerin sayisal degerlerine anahtari ekler
void encrypt_text(const char *text, int key) {
   printf("\nSifreli metin: ");
 
   for (int i = 0; text[i] != '\0'; i++) {
       int code = get_code_for_letter(text[i]);
 
       if (code != -1) {
           printf("[%d]", code + key);
       } else {
           // Ozel karakterlerin karismasini onler
           if (text[i] == '[' || text[i] == ']' ||
               text[i] == '\\')
               putchar('\\');
 
           putchar(text[i]);
       }
   }
 
   putchar('\n');
}
 
// Anahtar degerini cikararak metni cozer
void decrypt_text(const char *text, int key) {
   printf("\nCozulmus metin: ");
 
   while (*text != '\0') {
       if (*text == '\\' && text[1] != '\0') {
           putchar(text[1]);
           text += 2;
       } else if (*text == '[') {
           char *end;
 
           errno = 0;
           long value = strtol(text + 1, &end, 10);
 
           if (end != text + 1 &&
               *end == ']' && errno == 0) {
 
               if (value >= key + 10 &&
                   value <= key + 60) {
                   putchar(
                       get_letter_for_code((int)value - key)
                   );
               } else {
                   putchar('?');
               }
 
               text = end + 1;
           } else {
               putchar(*text++);
           }
       } else {
           putchar(*text++);
       }
   }
 
   putchar('\n');
}
 
// Kullanicidan alinan metni okur
int read_line(char *buffer, int size) {
   if (fgets(buffer, size, stdin) == NULL)
       return 0;
 
   size_t n = strcspn(buffer, "\n");
 
   if (buffer[n] == '\n') {
       buffer[n] = '\0';
   } else if (!feof(stdin)) {
       int c;
 
       while ((c = getchar()) != '\n' && c != EOF) {
       }
 
       return -1;
   }
 
   return 1;
}
 
// Girilen sayinin gecerli olup olmadigini kontrol eder
int read_number(int *number, int min, int max) {
   char line[64], *end;
 
   int status = read_line(line, sizeof(line));
 
   if (status != 1)
       return status;
 
   errno = 0;
   long value = strtol(line, &end, 10);
 
   if (end == line || errno != 0)
       return -1;
 
   while (isspace((unsigned char)*end))
       end++;
 
   if (*end != '\0' || value < min || value > max)
       return -1;
 
   *number = (int)value;
 
   return 1;
}
 
// Ana program
int main(void) {
   int choice, key, status;
   char buffer[8192];
 
   printf("Recaman Tabanli Sifreleme Programi\n");
 
   while (1) {
       printf("\n1. Metin sifrele\n");
       printf("2. Sifre coz\n");
       printf("0. Cikis\n");
 
       printf("Seciminiz: ");
 
       status = read_number(&choice, 0, 2);
 
       if (status == 0)
           break;
 
       if (status != 1) {
           printf("Gecersiz secim.\n");
           continue;
       }
 
       if (choice == 0)
           break;
 
       printf("Anahtar degeri (0-999): ");
 
       status = read_number(&key, 0, 999);
 
       if (status == 0)
           break;
 
       if (status != 1) {
           printf("Gecersiz anahtar.\n");
           continue;
       }
 
       if (choice == 1)
           printf("Sifrelenecek metin: ");
       else
           printf("Cozulecek metin: ");
 
       status = read_line(
           buffer,
           choice == 1 ? 1024 : sizeof(buffer)
       );
 
       if (status == 0)
           break;
 
       if (status != 1) {
           printf("Metin cok uzun.\n");
           continue;
       }
 
       if (choice == 1)
           encrypt_text(buffer, key);
       else
           decrypt_text(buffer, key);
   }
 
   printf("Program sonlandirildi.\n");
 
   return 0;
}
