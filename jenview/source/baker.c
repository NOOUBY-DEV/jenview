#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>




typedef struct baked_entry
{
        const char *file_path;
        char *symbol;
        char *rel_path;
        unsigned char *data;
        size_t size;
} baked_entry;




static bool is_sep(char ch)
{
        return ch == '/' || ch == '\\';
}


static char *make_relative_path(const char *file_path, const char *base_dir)
{
        size_t base_len = strlen(base_dir);
        while (base_len > 0 && is_sep(base_dir[base_len - 1]))
        {
                base_len--;
        }

        const char *rel = file_path;
        if (base_len > 0 && strncmp(file_path, base_dir, base_len) == 0 && is_sep(file_path[base_len]))
        {
                rel = file_path + base_len + 1;
        }

        while (is_sep(*rel))
        {
                rel++;
        }

        size_t len = strlen(rel);
        char *out = malloc(len + 1);
        if (!out)
        {
                return NULL;
        }

        for (size_t i = 0; i < len; i++)
        {
                out[i] = (rel[i] == '\\') ? '/' : rel[i];
        }
        out[len] = '\0';

        return out;
}


static char *make_symbol_name(const char *rel_path)
{
        size_t len = strlen(rel_path);
        bool needs_prefix = (len == 0 || isdigit((unsigned char)rel_path[0]));
        size_t out_len = len + (needs_prefix ? 1 : 0);

        char *sym = malloc(out_len + 1);
        if (!sym)
        {
                return NULL;
        }

        size_t j = 0;
        if (needs_prefix)
        {
                sym[j++] = '_';
        }

        for (size_t i = 0; i < len; i++)
        {
                unsigned char ch = (unsigned char)rel_path[i];
                sym[j++] = isalnum(ch) ? (char)ch : '_';
        }
        sym[j] = '\0';

        return sym;
}


static bool read_file_bytes(const char *path, unsigned char **out_data, size_t *out_size)
{
        FILE *f = fopen(path, "rb");
        if (!f)
        {
                fprintf(stderr, "baker: failed to open '%s'\n", path);
                return false;
        }

        if (fseek(f, 0, SEEK_END) != 0)
        {
                fclose(f);
                return false;
        }

        long length = ftell(f);
        if (length < 0)
        {
                fclose(f);
                return false;
        }

        if (fseek(f, 0, SEEK_SET) != 0)
        {
                fclose(f);
                return false;
        }

        size_t size = (size_t)length;
        unsigned char *buf = malloc(size > 0 ? size : 1);
        if (!buf)
        {
                fclose(f);
                return false;
        }

        if (size > 0 && fread(buf, 1, size, f) != size)
        {
                free(buf);
                fclose(f);
                return false;
        }

        fclose(f);
        *out_data = buf;
        *out_size = size;
        return true;
}


static bool write_if_changed(const char *path, const char *content, size_t len)
{
        FILE *existing = fopen(path, "rb");
        if (existing)
        {
                bool same = false;

                if (fseek(existing, 0, SEEK_END) == 0)
                {
                        long existing_len = ftell(existing);
                        if (existing_len >= 0 && (size_t)existing_len == len && fseek(existing, 0, SEEK_SET) == 0)
                        {
                                char *buf = malloc(len > 0 ? len : 1);
                                if (buf)
                                {
                                        if (len == 0 || fread(buf, 1, len, existing) == len)
                                        {
                                                same = (len == 0 || memcmp(buf, content, len) == 0);
                                        }
                                        free(buf);
                                }
                        }
                }

                fclose(existing);
                if (same)
                {
                        return true;
                }
        }

        size_t tmp_len = strlen(path) + 5;
        char *tmp_path = malloc(tmp_len);
        if (!tmp_path)
        {
                return false;
        }
        snprintf(tmp_path, tmp_len, "%s.tmp", path);

        FILE *out = fopen(tmp_path, "wb");
        if (!out)
        {
                fprintf(stderr, "baker: failed to write '%s'\n", tmp_path);
                free(tmp_path);
                return false;
        }

        if (len > 0 && fwrite(content, 1, len, out) != len)
        {
                fclose(out);
                remove(tmp_path);
                free(tmp_path);
                fprintf(stderr, "baker: write error on '%s'\n", path);
                return false;
        }

        fclose(out);

#ifdef _WIN32
        remove(path);
#endif
        if (rename(tmp_path, path) != 0)
        {
                remove(tmp_path);
                free(tmp_path);
                fprintf(stderr, "baker: failed to replace '%s'\n", path);
                return false;
        }

        free(tmp_path);
        return true;
}


static bool append_str(char **buf, size_t *len, size_t *cap, const char *str)
{
        size_t add = strlen(str);
        if (*len + add + 1 > *cap)
        {
                size_t new_cap = (*cap == 0) ? 1024 : *cap * 2;
                while (new_cap < *len + add + 1)
                {
                        new_cap *= 2;
                }

                char *next = realloc(*buf, new_cap);
                if (!next)
                {
                        return false;
                }
                *buf = next;
                *cap = new_cap;
        }

        memcpy(*buf + *len, str, add);
        *len += add;
        (*buf)[*len] = '\0';
        return true;
}


static const char *path_basename(const char *path)
{
        const char *base = path;
        for (const char *p = path; *p != '\0'; p++)
        {
                if (is_sep(*p))
                {
                        base = p + 1;
                }
        }
        return base;
}


static void make_header_guard(const char *header_path, char *out, size_t out_size)
{
        const char *base = path_basename(header_path);
        const char *prefix = "JENVIEW_GENERATED_";
        size_t j = 0;

        for (size_t i = 0; prefix[i] != '\0' && j + 1 < out_size; i++)
        {
                out[j++] = prefix[i];
        }

        for (size_t i = 0; base[i] != '\0' && j + 1 < out_size; i++)
        {
                unsigned char ch = (unsigned char)base[i];
                out[j++] = isalnum(ch) ? (char)toupper(ch) : '_';
        }

        out[j] = '\0';
}


static bool generate_header(const char *header_path, const baked_entry *entries, size_t count)
{
        char *buf = NULL;
        size_t len = 0;
        size_t cap = 0;
        char guard[256];
        char preamble[640];

        make_header_guard(header_path, guard, sizeof(guard));
        snprintf(
                preamble,
                sizeof(preamble),
                "/* Auto-generated by jenview baker. Do not edit manually. */\n"
                "#ifndef %s\n"
                "#define %s\n\n"
                "#include <stddef.h>\n\n",
                guard,
                guard
        );

        bool ok = append_str(&buf, &len, &cap, preamble);

        char line[512];
        for (size_t i = 0; ok && i < count; i++)
        {
                snprintf(line, sizeof(line), "/* %s */\n", entries[i].rel_path);
                ok = ok && append_str(&buf, &len, &cap, line);

                snprintf(line, sizeof(line), "extern const unsigned char jenview_asset_%s_data[];\n", entries[i].symbol);
                ok = ok && append_str(&buf, &len, &cap, line);

                snprintf(line, sizeof(line), "extern const size_t jenview_asset_%s_size;\n\n", entries[i].symbol);
                ok = ok && append_str(&buf, &len, &cap, line);
        }

        ok = ok && append_str(&buf, &len, &cap, "#endif\n");

        if (ok)
        {
                ok = write_if_changed(header_path, buf, len);
        }

        free(buf);
        return ok;
}


static bool generate_source(
        const char *header_path,
        const char *source_path,
        const baked_entry *entries,
        size_t count
)
{
        FILE *out = fopen(source_path, "wb");
        if (!out)
        {
                fprintf(stderr, "baker: failed to write '%s'\n", source_path);
                return false;
        }

        fprintf(out, "/* Auto-generated by jenview baker. Do not edit manually. */\n");
        fprintf(out, "#include \"%s\"\n\n", path_basename(header_path));

        if (count == 0)
        {
                fprintf(out, "typedef int jenview_baked_assets_empty_tu;\n");
                fclose(out);
                return true;
        }

        for (size_t i = 0; i < count; i++)
        {
                const baked_entry *e = &entries[i];

                fprintf(out, "/* %s (%zu bytes) */\n", e->rel_path, e->size);
                fprintf(out, "const unsigned char jenview_asset_%s_data[] =\n{\n", e->symbol);

                for (size_t b = 0; b < e->size; b++)
                {
                        if (b % 16 == 0)
                        {
                                fprintf(out, "        ");
                        }

                        fprintf(out, "%u,", (unsigned int)e->data[b]);

                        if (b % 16 == 15)
                        {
                                fprintf(out, "\n");
                        }
                }

                if (e->size % 16 == 0)
                {
                        fprintf(out, "        0\n};\n");
                }
                else
                {
                        fprintf(out, "0\n};\n");
                }

                fprintf(out, "const size_t jenview_asset_%s_size = %zu;\n\n", e->symbol, e->size);
        }

        if (ferror(out))
        {
                fclose(out);
                fprintf(stderr, "baker: write error on '%s'\n", source_path);
                return false;
        }

        fclose(out);
        return true;
}


static void free_entries(baked_entry *entries, size_t count)
{
        for (size_t i = 0; i < count; i++)
        {
                free(entries[i].symbol);
                free(entries[i].rel_path);
                free(entries[i].data);
        }
        free(entries);
}




int main(int argc, char **argv)
{
        if (argc < 4)
        {
                fprintf(stderr, "usage: baker <out_header> <out_source> <base_dir> [files...]\n");
                return 1;
        }

        const char *header_path = argv[1];
        const char *source_path = argv[2];
        const char *base_dir = argv[3];
        size_t count = (size_t)(argc - 4);

        baked_entry *entries = NULL;
        if (count > 0)
        {
                entries = calloc(count, sizeof(baked_entry));
                if (!entries)
                {
                        fprintf(stderr, "baker: out of memory\n");
                        return 1;
                }
        }

        for (size_t i = 0; i < count; i++)
        {
                const char *path = argv[4 + i];
                entries[i].file_path = path;
                entries[i].rel_path = make_relative_path(path, base_dir);
                if (!entries[i].rel_path)
                {
                        free_entries(entries, count);
                        return 1;
                }

                entries[i].symbol = make_symbol_name(entries[i].rel_path);
                if (!entries[i].symbol)
                {
                        free_entries(entries, count);
                        return 1;
                }

                for (size_t j = 0; j < i; j++)
                {
                        if (strcmp(entries[j].symbol, entries[i].symbol) == 0)
                        {
                                fprintf(
                                        stderr,
                                        "baker: symbol collision '%s' between '%s' and '%s'\n",
                                        entries[i].symbol,
                                        entries[j].rel_path,
                                        entries[i].rel_path
                                );
                                free_entries(entries, count);
                                return 1;
                        }
                }

                if (!read_file_bytes(path, &entries[i].data, &entries[i].size))
                {
                        free_entries(entries, count);
                        return 1;
                }
        }

        bool ok = generate_header(header_path, entries, count) &&
                generate_source(header_path, source_path, entries, count);

        free_entries(entries, count);
        return ok ? 0 : 1;
}
