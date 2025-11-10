#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_LINE 256
#define MAX_MEMORY 65536

/* === Таблица инструкций === */
typedef struct {
    const char *name;
    unsigned char code;
} Instruction;

Instruction INSTRUCTIONS[] = {
    {"NOP", 0x0},
    {"ADD", 0x1},
    {"SUB", 0x2},
    {"MUL", 0x3},
    {"DIV", 0x4},
    {"LMR", 0x5},
    {"LRM", 0x6},
    {"LRR", 0x7},
    {"CMP", 0x8},
    {"EQL", 0x9},
    {"GRT", 0xA},
    {"AND", 0xB},
    {"OR",  0xC},
    {"NOT", 0xD},
    {"XOR", 0xE},
    {"JMP", 0xF}
};

#define NUM_INSTRUCTIONS (sizeof(INSTRUCTIONS)/sizeof(INSTRUCTIONS[0]))

/* === Удаление комментариев и пробелов === */
void strip_comment(char *line) {
    char *p = line;
    while (*p) {
        if (*p == '#' || *p == ';') {
            *p = '\0';
            break;
        }
        p++;
    }
    /* убрать пробелы в конце */
    for (p = line + strlen(line) - 1; p >= line && isspace((unsigned char)*p); p--) {
        *p = '\0';
    }
}

/* === Поиск инструкции в таблице === */
int find_opcode(const char *name) {
    unsigned int i;
    for (i = 0; i < NUM_INSTRUCTIONS; i++) {
        if (strcmp(INSTRUCTIONS[i].name, name) == 0)
            return INSTRUCTIONS[i].code;
    }
    return -1;
}

/* === Разбор строки === */
int assemble_line(const char *line, unsigned char *out_byte) {
    char buf[MAX_LINE];
    char instr[8];
    int a = 0, b = 0;
    int opcode;

    strcpy(buf, line);
    strip_comment(buf);

    if (strlen(buf) == 0)
        return 0; /* пустая строка */

    /* Считывание слов */
    if (sscanf(buf, "%7s %d %d", instr, &a, &b) < 1)
        return 0;

    /* Преобразовать в верхний регистр */
    {
        char *p;
        for (p = instr; *p; p++) *p = (char)toupper((unsigned char)*p);
    }

    opcode = find_opcode(instr);
    if (opcode < 0) {
        fprintf(stderr, "Ошибка: неизвестная инструкция '%s'\n", instr);
        exit(1);
    }

    if (a < 0 || a > 3 || b < 0 || b > 3) {
        fprintf(stderr, "Ошибка: недопустимые аргументы %d, %d (0–3)\n", a, b);
        exit(1);
    }

    *out_byte = (unsigned char)((opcode << 4) | (a << 2) | b);
    return 1;
}

/* === Главная функция === */
int main(int argc, char *argv[]) {
    char filename[256] = "code.lim";
    FILE *fin;
    unsigned char memory[MAX_MEMORY];
    int mem_size = 0;
    char line[MAX_LINE];
    char limit_input[32];
    unsigned int limit_addr = 0;
    int has_limit = 0;
    unsigned int addr, i;
    char base_name[256];

    if (argc > 1)
        strcpy(filename, argv[1]);

    fin = fopen(filename, "r");
    if (!fin) {
        fprintf(stderr, "Файл '%s' не найден.\n", filename);
        return 1;
    }

    printf("До какой ячейки (hex, например F, FF, FFF; Enter — без заполнения): ");
    if (fgets(limit_input, sizeof(limit_input), stdin)) {
        char *p = strchr(limit_input, '\n');
        if (p) *p = '\0';
        if (strlen(limit_input) > 0) {
            has_limit = 1;
            if (limit_input[strlen(limit_input)-1] != '0') {
                strcat(limit_input, "0");
            }
            if (sscanf(limit_input, "%x", &limit_addr) != 1) {
                fprintf(stderr, "Ошибка: нужно ввести адрес в шестнадцатеричном виде (например FF или FFF).\n");
                return 1;
            }
        }
    }

    /* === Чтение файла === */
    while (fgets(line, sizeof(line), fin)) {
        unsigned char byte;
        if (assemble_line(line, &byte)) {
            memory[mem_size++] = byte;
        }
    }
    fclose(fin);

    /* === Вычисление адресов === */
    {
        unsigned int next_addr = ((mem_size + 15) / 16) * 0x10;
        unsigned int last_addr = (next_addr >= 0x10) ? next_addr - 0x10 : 0;
        unsigned int final_addr = last_addr;
        if (has_limit && limit_addr > final_addr)
            final_addr = limit_addr;

        /* === Форматированный вывод === */
        {
            FILE *fout;
            char formatted_out[300];
            sprintf(formatted_out, "%.*s.bin", (int)(strrchr(filename, '.') ? strrchr(filename, '.') - filename : strlen(filename)), filename);
            fout = fopen(formatted_out, "w");
            if (!fout) {
                fprintf(stderr, "Ошибка: не удалось создать '%s'\n", formatted_out);
                return 1;
            }

            fprintf(fout, "v3.0 hex words addressed\n");
            addr = 0;
            i = 0;
            while (addr <= final_addr) {
                int j;
                fprintf(fout, "%03x: ", addr);
                for (j = 0; j < 16; j++) {
                    unsigned char b = (i < (unsigned int)mem_size) ? memory[i] : 0;
                    fprintf(fout, "%02x ", b);
                    i++;
                }
                fprintf(fout, "\n");
                addr += 0x10;
            }
            fclose(fout);
            printf("• Форматированный дамп: %s\n", formatted_out);
        }

        /* === Бинарный файл === */
        {
            FILE *bf = fopen("code_bin.bin", "wb");
            if (bf && mem_size > 0)
                fwrite(memory, 1, mem_size, bf);
            if (bf) fclose(bf);
            printf("• Бинарный файл:        code_bin.bin\n");
        }

        /* === Текстовый файл с двоичным кодом === */
        {
            FILE *tf = fopen("code_bin.txt", "w");
            if (tf) {
                for (i = 0; i < (unsigned int)mem_size; i++) {
                    int bit;
                    for (bit = 7; bit >= 0; bit--)
                        fputc(((memory[i] >> bit) & 1) ? '1' : '0', tf);
                    fputc('\n', tf);
                }
                fclose(tf);
            }
            printf("• Двоичный текст:       code_bin.txt\n");
        }

        printf("Адреса до %Xh. Размер программы: %d байт.\n", final_addr, mem_size);
    }

    printf("✅ Компиляция завершена.\n");
    return 0;
}