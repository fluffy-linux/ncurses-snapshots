/*
 * check_ins_wch.c: wins_nwstr() of wide characters that make no cell
 * together inserts each as a cell of its own, the same cells inserting them
 * one at a time makes, and never a cchar_t setcchar() left unwritten.
 *
 * In the C locale every non-ASCII character has no width of its own, so
 * wins_nwstr() collects "дяк" for one cell, which setcchar() refuses.  The
 * stack below is filled with a pattern first, so that an unwritten cchar_t
 * is that pattern (or whatever the calls between left), not zeroes.  An
 * ASCII string is inserted too, each of its characters a cell setcchar()
 * makes: the cells waddnwstr() makes in a blank line.
 *
 * Run by check-ins-wch.sh, with TERMINFO holding the vt100 entry.
 * Exit status 0: the same cells both ways; 1: not; 99: no screen.
 */
#define _XOPEN_SOURCE_EXTENDED 1
#include <curses.h>
#include <locale.h>
#include <stdio.h>
#include <string.h>

#define PATTERN 0xa5

/* fill: the stack below the caller filled with PATTERN */
static void __attribute__((noinline))
fill(void)
{
    volatile unsigned char pad[16384];
    size_t i;

    for (i = 0; i < sizeof(pad); i++)
	pad[i] = PATTERN;
}

/* line: line 0 of WIN, its first N cells, into CELLS */
static void
line(WINDOW *win, cchar_t *cells, int n)
{
    int x;

    for (x = 0; x < n; x++)
	mvwin_wch(win, 0, x, &cells[x]);
}

/* differ: the first cell where A and B differ, or -1 */
static int
differ(const cchar_t *a, const cchar_t *b, int n)
{
    int x;

    for (x = 0; x < n; x++) {
	if (memcmp(&a[x], &b[x], sizeof(cchar_t)) != 0)
	    return x;
    }
    return -1;
}

/* check: TEXT inserted at once, against each of its characters inserted
   alone, in the same order (winsch(), which inserts a character without a
   width of its own, leaves the cursor where it was, so each goes in front
   of the one before, at once or alone), or, with ADD, against TEXT added */
static int
check(const char *what, const wchar_t *text, int add)
{
    enum {
	N = 16
    };
    cchar_t once[N], alone[N];
    WINDOW *a = newwin(1, N, 0, 0);
    WINDOW *b = newwin(1, N, 0, 0);
    size_t i;
    int x;

    if (a == NULL || b == NULL)
	return 99;
    fill();
    wmove(a, 0, 0);
    wins_nwstr(a, text, (int) wcslen(text));
    if (add) {
	waddnwstr(b, text, (int) wcslen(text));
    } else {
	for (i = 0; text[i] != L'\0'; i++) {
	    fill();
	    wins_nwstr(b, &text[i], 1);
	}
    }
    line(a, once, N);
    line(b, alone, N);
    delwin(a);
    delwin(b);
    if ((x = differ(once, alone, N)) >= 0) {
	const unsigned char *c = (const unsigned char *) &once[x];
	printf("FAIL: %s: cell %d differs inserted at once from %s:", what, x,
	       add ? "added" : "alone");
	for (i = 0; i < sizeof(cchar_t); i++)
	    printf(" %02x", c[i]);
	printf("\n");
	return 1;
    }
    printf("PASS: %s\n", what);
    return 0;
}

int
main(void)
{
    FILE *out = fopen("/dev/null", "w");
    FILE *in = fopen("/dev/null", "r");
    int status = 0;

    setlocale(LC_ALL, "C");
    if (out == NULL || in == NULL || newterm("vt100", out, in) == NULL)
	return 99;
    status |= check("non-ASCII in the C locale (no cell together)",
		    L"\x0434\x044f\x043a", 0);
    status |= check("ASCII (a cell each)", L"abc", 1);
    endwin();
    return status;
}
