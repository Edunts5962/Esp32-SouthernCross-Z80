#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

// Small text terminal: CR/LF, ANSI clear and home, backspace, NUL ignored.
// This is not a full VT100 emulator.
class TerminalBuffer {
public:
    static constexpr int Cols = 51, Rows = 80;
    uint32_t revision = 0, lineSequence = 0;
    void clear() {
        memset(lines, 0, sizeof(lines));
        head = col = 0; count = 1; escape = 0;
        ++revision;
    }
    void clearHistory() {
        char current[Cols+1]; memcpy(current, lines[head], sizeof(current));
        int savedCol=col;
        clear(); memcpy(lines[head], current, sizeof(current)); col=savedCol;
    }
    void add(uint8_t c) {
        if (escape == 1) { escape = c == '[' ? 2 : 0; ansi = 0; return; }
        if (escape == 2) {
            if (c >= '0' && c <= '9') {
                // Unsupported long parameters must not overflow a signed int.
                if (ansi < 1000) ansi = ansi * 10 + c - '0';
                return;
            }
            escape = 0;
            if (c == 'J' && ansi == 2) clear();
            return;
        }
        if (c == 27) { escape = 1; return; }
        if (c == '\r') { col = 0; return; }
        if (c == '\n') { newline(); ++revision; return; }
        if (c == 8) { if (col) lines[head][--col] = 0; ++revision; return; }
        if (c < 32 || c > 126) return;
        if (col >= Cols) newline();
        lines[head][col++] = char(c);
        ++revision;
    }
    int size() const { return count; }
    const char *line(int newestOffset) const {
        if (newestOffset < 0 || newestOffset >= count) return "";
        return lines[(head + Rows - newestOffset) % Rows];
    }
    bool prompt() const { return strcmp(line(0), ">") == 0; }
    size_t text(char *out, size_t max) const {
        size_t used = 0;
        for (int i = count-1; i >= 0; --i) {
            const char *s = line(i);
            while (*s && used + 1 < max) out[used++] = *s++;
            if (i && used + 1 < max) out[used++] = '\n';
        }
        if (max) out[used] = 0;
        return used;
    }
private:
    char lines[Rows][Cols+1]{};
    int head = 0, col = 0, count = 1, escape = 0, ansi = 0;
    void newline() {
        ++lineSequence;
        head = (head + 1) % Rows;
        if (count < Rows) ++count;
        col = 0;
        memset(lines[head], 0, Cols+1);
    }
};
