#!/usr/bin/env python3
import sys
import os

# === Таблица инструкций ===
INSTRUCTIONS = {
    "NOP": 0b0000,
    "ADD": 0b0001,
    "SUB": 0b0010,
    "MUL": 0b0011,
    "DIV": 0b0100,
    "LMR": 0b0101,
    "LRM": 0b0110,
    "LRR": 0b0111,
    "CMP": 0b1000,
    "EQL": 0b1001,
    "GRT": 0b1010,
    "AND": 0b1011,
    "OR":  0b1100,
    "NOT": 0b1101,
    "XOR": 0b1110,
    "JMP": 0b1111,

}


def assemble_line(line):
    """Разбор строки исходного кода в машинный байт."""
    # Убираем комментарии, если есть (в одной строке с кодом)
    line = line.split("#")[0].split(";")[0].strip()
    if not line:
        return None  # пустая строка

    parts = line.split()
    instr = parts[0].upper()
    a = int(parts[1]) if len(parts) > 1 else 0
    b = int(parts[2]) if len(parts) > 2 else 0

    if a < 0 or a > 3 or b < 0 or b > 3:
        raise ValueError(f"Недопустимые аргументы: {a}, {b} (должны быть 0–3)")

    if instr not in INSTRUCTIONS:
        raise ValueError(f"Неизвестная инструкция: {instr}")

    opcode = INSTRUCTIONS[instr]
    machine = (opcode << 4) | (a << 2) | b
    return machine


def main():
    filename = sys.argv[1] if len(sys.argv) > 1 else "code.lim"

    if not os.path.exists(filename):
        print(f"Файл '{filename}' не найден.")
        sys.exit(1)

    # === Пользователь вводит до какой ячейки заполнять ===
    limit_input = input("До какой ячейки (hex, например F, FF, FFF; Enter — без заполнения): ").strip().upper()
    limit_addr = None
    if limit_input:
        if not limit_input.endswith("0"):
            limit_input += "0"
        try:
            limit_addr = int(limit_input, 16)
        except ValueError:
            print("Ошибка: нужно ввести адрес в шестнадцатеричном виде (например FF или FFF).")
            sys.exit(1)

    # === Чтение и сборка кода ===
    memory = []
    with open(filename, "r", encoding="utf-8") as fin:
        for lineno, line in enumerate(fin, 1):
            try:
                code = assemble_line(line)
            except Exception as e:
                print(f"Ошибка в строке {lineno}: {e}")
                sys.exit(1)
            if code is not None:
                memory.append(code)

    # === Определение последнего адреса ===
    if len(memory) == 0:
        last_addr = 0
    else:
        next_addr = ((len(memory) + 15) // 16) * 0x10
        last_addr = max(0, next_addr - 0x10)

    final_addr = last_addr
    if limit_addr is not None and limit_addr > final_addr:
        final_addr = limit_addr

    # === Вычисляем количество цифр в адресе ===
    addr_width = len(f"{final_addr:X}") if final_addr > 0 else 1

    # === 1. Форматированный файл (как Logisim) ===
    formatted_out = os.path.splitext(filename)[0] + ".bin"
    with open(formatted_out, "w", encoding="utf-8") as fout:
        fout.write("v3.0 hex words addressed\n")
        addr = 0
        idx = 0
        while addr <= final_addr:
            chunk = []
            for _ in range(16):
                if idx < len(memory):
                    chunk.append(memory[idx])
                else:
                    chunk.append(0)
                idx += 1
            fout.write(f"{addr:0{addr_width}x}: " + " ".join(f"{b:02x}" for b in chunk) + "\n")
            addr += 0x10

    # === 2. Чистый бинарный файл ===
    bin_out = "code_bin.bin"
    with open(bin_out, "wb") as bf:
        if memory:
            bf.write(bytes(memory))

    # === 3. Текстовый файл с двоичным кодом ===
    txt_out = "code_bin.txt"
    with open(txt_out, "w", encoding="utf-8") as tf:
        if memory:
            for i, byte in enumerate(memory):
                tf.write(f"{byte:08b}\n")
                if (i + 1) % 16 == 0:
                    tf.write("")

    # === Результаты ===
    print("\n✅ Компиляция завершена:")
    print(f"• Форматированный дамп: {formatted_out}")
    print(f"• Бинарный файл:        {bin_out}")
    print(f"• Двоичный текст:       {txt_out}")
    print(f"Адреса выровнены по {addr_width} символам (до {final_addr:0{addr_width}X}).")
    print(f"Размер программы: {len(memory)} байт.")


if __name__ == "__main__":
    main()