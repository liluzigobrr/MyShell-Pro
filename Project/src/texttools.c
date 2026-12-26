
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <regex.h>

static FILE *open_input(const char *path)
{
    if (!path || strcmp(path, "-") == 0)
        return stdin;

    FILE *f = fopen(path, "r");
    if (!f)
        perror(path);
    return f;
}

static int grep_cmd(char **a)
{
    int insensitive = 0, invert = 0, number = 0, count = 0;
    int extended = 0, i = 1;

    while (a[i] && a[i][0] == '-') {
        if (strchr(a[i], 'i')) insensitive = 1;
        if (strchr(a[i], 'v')) invert = 1;
        if (strchr(a[i], 'n')) number = 1;
        if (strchr(a[i], 'c')) count = 1;
        if (strchr(a[i], 'E')) extended = 1;
        i++;
    }

    if (!a[i] || !a[i + 1]) {
        fprintf(stderr, "grep: usage: grep [options] PATTERN FILE\n");
        return 2;
    }

    regex_t re;
    int flags = REG_NEWLINE | (extended ? REG_EXTENDED : 0)
                | (insensitive ? REG_ICASE : 0);

    if (regcomp(&re, a[i], flags) != 0) {
        fprintf(stderr, "grep: invalid regular expression\n");
        return 2;
    }

    int total = 0;
    int multiple = a[i + 2] != NULL;

    for (int j = i + 1; a[j]; j++) {
        FILE *f = open_input(a[j]);
        if (!f) continue;

        char *line = NULL;
        size_t cap = 0;
        ssize_t n;
        int lineno = 0, matches = 0;

        while ((n = getline(&line, &cap, f)) != -1) {
            lineno++;
            int found = regexec(&re, line, 0, NULL, 0) == 0;
            if (invert) found = !found;

            if (found) {
                matches++;
                total++;

                if (!count) {
                    if (multiple) printf("%s:", a[j]);
                    if (number) printf("%d:", lineno);
                    fwrite(line, 1, (size_t)n, stdout);
                    if (n && line[n - 1] != '\n') putchar('\n');
                }
            }
        }

        if (count) {
            if (multiple) printf("%s:", a[j]);
            printf("%d\n", matches);
        }

        free(line);
        if (f != stdin) fclose(f);
    }

    regfree(&re);
    return total ? 0 : 1;
}

static int wc_cmd(char **a)
{
    int l = 0, w = 0, c = 0, i = 1;
    while (a[i] && a[i][0] == '-') {
        if (strchr(a[i], 'l')) l = 1;
        if (strchr(a[i], 'w')) w = 1;
        if (strchr(a[i], 'c')) c = 1;
        i++;
    }

    if (!l && !w && !c) l = w = c = 1;
    if (!a[i]) i = 0;

    for (; a[i]; i++) {
        FILE *f = open_input(a[i]);
        if (!f) continue;

        unsigned long lines = 0, words = 0, bytes = 0;
        int ch, inword = 0;

        while ((ch = fgetc(f)) != EOF) {
            bytes++;
            if (ch == '\n') lines++;

            if (isspace((unsigned char)ch))
                inword = 0;
            else if (!inword) {
                words++;
                inword = 1;
            }
        }

        if (l) printf("%lu ", lines);
        if (w) printf("%lu ", words);
        if (c) printf("%lu ", bytes);
        if (a[i]) printf("%s", a[i]);
        putchar('\n');

        if (f != stdin) fclose(f);
    }

    return 0;
}

static int cut_cmd(char **a)
{
    char delimiter = '\t';
    int field = 0, character = 0, i = 1;

    while (a[i] && a[i][0] == '-') {
        if (!strcmp(a[i], "-d") && a[i + 1])
            delimiter = a[++i][0];
        else if (!strcmp(a[i], "-f") && a[i + 1])
            field = atoi(a[++i]);
        else if (!strcmp(a[i], "-c") && a[i + 1])
            character = atoi(a[++i]);
        i++;
    }

    if (!field && !character) {
        fprintf(stderr, "cut: use -f N or -c N\n");
        return 2;
    }

    FILE *f = open_input(a[i]);
    if (!f) return 1;

    char *line = NULL;
    size_t cap = 0;
    ssize_t n;

    while ((n = getline(&line, &cap, f)) != -1) {
        if (character > 0) {
            if (character <= n)
                putchar(line[character - 1]);
            if (n && line[n - 1] == '\n') putchar('\n');
        } else {
            int current = 1;
            char *p = line;

            while (*p && current < field) {
                if (*p == delimiter) current++;
                p++;
            }

            while (*p && *p != delimiter && *p != '\n')
                putchar(*p++);

            putchar('\n');
        }
    }

    free(line);
    if (f != stdin) fclose(f);
    return 0;
}

static int nl_cmd(char **a)
{
    FILE *f = open_input(a[1]);
    if (!f) return 1;

    char *line = NULL;
    size_t cap = 0;
    ssize_t n;
    unsigned long number = 1;

    while ((n = getline(&line, &cap, f)) != -1) {
        if (n == 1 && line[0] == '\n')
            printf("     \n");
        else
            printf("%6lu\t%s", number++, line);
    }

    free(line);
    if (f != stdin) fclose(f);
    return 0;
}

static int tail_cmd(char **a)
{
    long wanted = 10;
    int i = 1;

    if (a[i] && !strcmp(a[i], "-n") && a[i + 1]) {
        wanted = strtol(a[i + 1], NULL, 10);
        i += 2;
    }

    if (wanted < 0 || wanted > 100000) {
        fprintf(stderr, "tail: invalid line count\n");
        return 2;
    }

    FILE *f = open_input(a[i]);
    if (!f) return 1;

    char **ring = calloc((size_t)(wanted ? wanted : 1), sizeof(char *));
    if (!ring) {
        perror("calloc");
        if (f != stdin) fclose(f);
        return 1;
    }

    char *line = NULL;
    size_t cap = 0;
    ssize_t n;
    size_t total = 0;

    while ((n = getline(&line, &cap, f)) != -1) {
        size_t slot = total % (size_t)(wanted ? wanted : 1);
        free(ring[slot]);
        ring[slot] = strdup(line);
        total++;
    }

    size_t start = total > (size_t)wanted
                   ? total - (size_t)wanted : 0;

    for (size_t k = start; k < total; k++) {
        char *s = ring[k % (size_t)(wanted ? wanted : 1)];
        if (s) fputs(s, stdout);
    }

    for (size_t k = 0; k < (size_t)(wanted ? wanted : 1); k++)
        free(ring[k]);

    free(ring);
    free(line);
    if (f != stdin) fclose(f);
    return 0;
}

static int tr_cmd(char **a)
{
    int delete_mode = 0, i = 1;

    if (a[i] && !strcmp(a[i], "-d")) {
        delete_mode = 1;
        i++;
    }

    if (!a[i]) {
        fprintf(stderr, "tr: missing character set\n");
        return 2;
    }

    const char *from = a[i++];
    const char *to = a[i] ? a[i] : "";
    size_t to_len = strlen(to);
    int ch;

    while ((ch = getchar()) != EOF) {
        char *pos = strchr(from, ch);

        if (pos) {
            if (delete_mode) continue;

            size_t index = (size_t)(pos - from);
            if (to_len)
                ch = (unsigned char)to[index < to_len ? index : to_len - 1];
        }

        putchar(ch);
    }

    return 0;
}

static int sed_cmd(char **a)
{
    int i = 1;
    if (a[i] && !strcmp(a[i], "-n")) i++;

    if (!a[i]) {
        fprintf(stderr, "sed: missing substitution expression\n");
        return 2;
    }

    const char *expr = a[i++];
    if (expr[0] != 's' || !expr[1]) {
        fprintf(stderr, "sed: supported form: s/old/new/g\n");
        return 2;
    }

    char separator = expr[1];
    char old[512], replacement[512];
    size_t k = 0;
    const char *p = expr + 2;

    while (*p && *p != separator && k < sizeof old - 1)
        old[k++] = *p++;
    old[k] = '\0';

    if (*p == separator) p++;
    k = 0;

    while (*p && *p != separator && k < sizeof replacement - 1)
        replacement[k++] = *p++;
    replacement[k] = '\0';

    int global = strchr(p, 'g') != NULL;

    regex_t re;
    if (regcomp(&re, old, REG_EXTENDED) != 0) {
        fprintf(stderr, "sed: invalid regular expression\n");
        return 2;
    }

    FILE *f = open_input(a[i]);
    if (!f) {
        regfree(&re);
        return 1;
    }

    char *line = NULL;
    size_t cap = 0;
    ssize_t n;

    while ((n = getline(&line, &cap, f)) != -1) {
        (void)n;
        char *s = line;
        regmatch_t match;

        while (regexec(&re, s, 1, &match, 0) == 0) {
            * (s + match.rm_so) = '\0';
            fputs(s, stdout);
            fputs(replacement, stdout);

            s += match.rm_eo;

            if (!global) break;
            if (match.rm_so == match.rm_eo) {
                if (*s) {
                    putchar(*s);
                    s++;
                } else break;
            }
        }

        fputs(s, stdout);
    }

    free(line);
    regfree(&re);
    if (f != stdin) fclose(f);
    return 0;
}

static int od_cmd(char **a)
{
    FILE *f = open_input(a[1]);
    if (!f) return 1;

    unsigned char bytes[16];
    size_t n;
    unsigned long offset = 0;

    while ((n = fread(bytes, 1, sizeof bytes, f)) > 0) {
        printf("%07lx ", offset);

        for (size_t i = 0; i < n; i++)
            printf("%04x ", bytes[i]);

        putchar('\n');
        offset += n;
    }

    if (f != stdin) fclose(f);
    return 0;
}

static int split_cmd(char **a)
{
    if (!a[1] || !a[2] || !a[3]) {
        fprintf(stderr, "split: usage: split -b SIZE FILE [PREFIX]\n");
        return 2;
    }

    if (strcmp(a[1], "-b")) {
        fprintf(stderr, "split: expected -b\n");
        return 2;
    }

    char *end;
    long size = strtol(a[2], &end, 10);

    if (*end || size <= 0 || size > 100000000) {
        fprintf(stderr, "split: invalid size\n");
        return 2;
    }

    FILE *in = fopen(a[3], "rb");
    if (!in) {
        perror(a[3]);
        return 1;
    }

    const char *prefix = a[4] ? a[4] : "x";
    unsigned char *buffer = malloc((size_t)size);

    if (!buffer) {
        perror("malloc");
        fclose(in);
        return 1;
    }

    int part = 0;
    size_t n;

    while ((n = fread(buffer, 1, (size_t)size, in)) > 0) {
        char filename[256];
        snprintf(filename, sizeof filename, "%s%02d", prefix, part++);

        FILE *out = fopen(filename, "wb");
        if (!out) {
            perror(filename);
            free(buffer);
            fclose(in);
            return 1;
        }

        fwrite(buffer, 1, n, out);
        fclose(out);
    }

    free(buffer);
    fclose(in);
    return 0;
}

static int uniq_cmd(char **a)
{
    int count = 0, duplicates = 0, i = 1;

    while (a[i] && a[i][0] == '-') {
        if (strchr(a[i], 'c')) count = 1;
        if (strchr(a[i], 'd')) duplicates = 1;
        i++;
    }

    FILE *f = open_input(a[i]);
    if (!f) return 1;

    char *line = NULL, *previous = NULL;
    size_t cap = 0;
    ssize_t n;
    unsigned long repetitions = 0;

    while ((n = getline(&line, &cap, f)) != -1) {
        (void)n;

        if (previous && !strcmp(previous, line)) {
            repetitions++;
            continue;
        }

        if (previous && (!duplicates || repetitions > 1)) {
            if (count) printf("%7lu ", repetitions);
            fputs(previous, stdout);
        }

        free(previous);
        previous = strdup(line);
        repetitions = 1;
    }

    if (previous && (!duplicates || repetitions > 1)) {
        if (count) printf("%7lu ", repetitions);
        fputs(previous, stdout);
    }

    free(previous);
    free(line);
    if (f != stdin) fclose(f);
    return 0;
}

static int sort_cmd(char **a)
{
    int reverse = 0, numeric = 0, i = 1;

    while (a[i] && a[i][0] == '-') {
        if (strchr(a[i], 'r')) reverse = 1;
        if (strchr(a[i], 'n')) numeric = 1;
        i++;
    }

    FILE *f = open_input(a[i]);
    if (!f) return 1;

    char **lines = NULL;
    size_t used = 0, capacity = 0;
    char *line = NULL;
    size_t cap = 0;

    while (getline(&line, &cap, f) != -1) {
        if (used == capacity) {
            capacity = capacity ? capacity * 2 : 64;
            char **tmp = realloc(lines, capacity * sizeof *lines);

            if (!tmp) {
                perror("realloc");
                break;
            }

            lines = tmp;
        }

        lines[used] = strdup(line);
        if (!lines[used]) break;
        used++;
    }

    for (size_t x = 0; x < used; x++) {
        for (size_t y = x + 1; y < used; y++) {
            int comparison = numeric
                ? ((atof(lines[x]) > atof(lines[y])) -
                   (atof(lines[x]) < atof(lines[y])))
                : strcmp(lines[x], lines[y]);

            if (comparison > 0) {
                char *tmp = lines[x];
                lines[x] = lines[y];
                lines[y] = tmp;
            }
        }
    }

    for (size_t x = 0; x < used; x++) {
        size_t index = reverse ? used - 1 - x : x;
        fputs(lines[index], stdout);
        free(lines[index]);
    }

    free(lines);
    free(line);
    if (f != stdin) fclose(f);
    return 0;
}

int texttools_command(char **a)
{
    if (!strcmp(a[0], "grep")) return grep_cmd(a);
    if (!strcmp(a[0], "wc")) return wc_cmd(a);
    if (!strcmp(a[0], "cut")) return cut_cmd(a);
    if (!strcmp(a[0], "nl")) return nl_cmd(a);
    if (!strcmp(a[0], "tail")) return tail_cmd(a);
    if (!strcmp(a[0], "tr")) return tr_cmd(a);
    if (!strcmp(a[0], "sed")) return sed_cmd(a);
    if (!strcmp(a[0], "od")) return od_cmd(a);
    if (!strcmp(a[0], "split")) return split_cmd(a);
    if (!strcmp(a[0], "uniq")) return uniq_cmd(a);
    if (!strcmp(a[0], "sort")) return sort_cmd(a);

    return 127;
}
