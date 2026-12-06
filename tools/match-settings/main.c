#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include "config/lua_config.h"
#include "config/match_catalog.h"
#include "desktop/match_config_keys.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

enum { SNES_SIZE = 2048, GENESIS_PACKED_SIZE = 32768, GENESIS_SIZE = 65536 };

typedef struct {
    FightU8 *bytes;
    size_t size;
} Buffer;

static int fail(const char *path, const char *message) {
    fprintf(stderr, "%s: %s\n", path, message);
    return 0;
}

static int read_file(const char *path, Buffer *data, int allow_missing) {
    FILE *file = fopen(path, "rb");
    if (!file) {
        return (allow_missing && errno == ENOENT) || fail(path, strerror(errno));
    }
    long size = -1;
    if (fseek(file, 0, SEEK_END) == 0) {
        size = ftell(file);
    }
    if (size >= 0 && fseek(file, 0, SEEK_SET) == 0) {
        data->size = (size_t)size;
        data->bytes = malloc(data->size ? data->size : 1);
        if (data->bytes && fread(data->bytes, 1, data->size, file) == data->size) {
            fclose(file);
            return 1;
        }
    }
    fclose(file);
    return fail(path, "could not read file");
}

static FILE *open_temp(char *path) {
#ifdef _WIN32
    return _mktemp_s(path, strlen(path) + 1) == 0 ? fopen(path, "wbx") : NULL;
#else
    int fd = mkstemp(path);
    if (fd < 0) {
        return NULL;
    }
    FILE *file = fdopen(fd, "wb");
    if (!file) {
        close(fd);
        remove(path);
    }
    return file;
#endif
}

static int replace_file(const char *temp, const char *path) {
#ifdef _WIN32
    return MoveFileExA(temp, path, MOVEFILE_REPLACE_EXISTING) != 0;
#else
    struct stat statbuf;
    if (stat(path, &statbuf) == 0 && chmod(temp, statbuf.st_mode & 0777) != 0) {
        return 0;
    }
    return rename(temp, path) == 0;
#endif
}

static int write_file(const char *path, const Buffer *data) {
    static const char suffix[] = ".hamoopi.XXXXXX";
    size_t length = strlen(path) + sizeof(suffix);
    char *temp = malloc(length);
    if (!temp) {
        return fail(path, "out of memory");
    }
    snprintf(temp, length, "%s%s", path, suffix);
    FILE *file = open_temp(temp);
    if (!file) {
        free(temp);
        return fail(path, "could not create a temporary file");
    }
    int ok = fwrite(data->bytes, 1, data->size, file) == data->size;
    if (fclose(file) != 0) {
        ok = 0;
    }
    ok = ok && replace_file(temp, path);
    if (!ok) {
        remove(temp);
    }
    free(temp);
    return ok || fail(path, "could not write output");
}

static int write_settings(lua_State *lua, const char *path, const MatchSettings *settings) {
    for (int i = 0; i < MATCH_SETTING_COUNT; i++) {
        lua_config_set_int(lua, "CONFIG", match_config_keys[i], settings->values[i]);
    }
    return lua_config_save(lua, path) || fail(path, "could not save Lua preferences");
}

static int read_settings(lua_State *lua, const char *path, MatchSettings *settings) {
    static const char suffix[] = "data/catalog.lua";
    const char *name = path;
    for (const char *p = path; *p; p++) {
        if (*p == '/' || *p == '\\') {
            name = p + 1;
        }
    }
    size_t directory = name - path;
    char *catalog_path = malloc(directory + sizeof(suffix));
    if (!catalog_path) {
        return fail(path, "out of memory");
    }
    memcpy(catalog_path, path, directory);
    memcpy(catalog_path + directory, suffix, sizeof(suffix));

    MatchSettings defaults = match_settings_defaults;
    struct stat info;
    int ok;
    if (stat(catalog_path, &info) == 0) {
        lua_State *catalog = lua_config_open_table(catalog_path);
        ok = catalog && lua_catalog_match_defaults(catalog, &defaults);
        if (catalog) {
            lua_close(catalog);
        }
        if (!ok) {
            fail(catalog_path, "expected valid catalog match defaults");
        }
    } else {
        ok = errno == ENOENT || fail(catalog_path, strerror(errno));
    }
    free(catalog_path);
    if (!ok) {
        return 0;
    }
    for (int i = 0; i < MATCH_SETTING_COUNT; i++) {
        int value = lua_config_get_int(lua, "CONFIG", match_config_keys[i], defaults.values[i]);
        settings->values[i] = match_setting_clamp(i, value);
    }
    return 1;
}

static void read_record(const Buffer *save, int stride, int lane, FightU8 *record) {
    for (int i = 0; i < MATCH_SETTINGS_SAVE_SIZE; i++) {
        record[i] = save->bytes[lane + i * stride];
    }
}

static int empty_record(const FightU8 *record) {
    for (int i = 0; i < MATCH_SETTINGS_SAVE_SIZE; i++) {
        if (record[i] != 0 && record[i] != 0xff) {
            return 0;
        }
    }
    return 1;
}

static int transfer(const char *config_path, const char *save_path, int genesis, int exporting) {
    lua_State *lua = lua_config_open(config_path, 0);
    Buffer save = {0};
    FightU8 record[MATCH_SETTINGS_SAVE_SIZE];
    MatchSettings settings;
    int ok = 0;

    if (!lua) {
        return fail(config_path, "expected a Lua preferences table");
    }
    if (!read_file(save_path, &save, exporting)) {
        goto done;
    }
    if (!save.bytes) {
        save.size = genesis ? GENESIS_SIZE : SNES_SIZE;
        save.bytes = malloc(save.size);
        if (!save.bytes) {
            fail(save_path, "out of memory");
            goto done;
        }
        memset(save.bytes, 0xff, save.size);
    }
    if (genesis ? save.size != GENESIS_SIZE && save.size != GENESIS_PACKED_SIZE : save.size != SNES_SIZE) {
        fail(save_path, genesis ? "expected 64 KiB interleaved or 32 KiB packed Genesis SRAM"
                                : "expected 2 KiB SNES SRAM");
        goto done;
    }

    int stride = save.size == GENESIS_SIZE ? 2 : 1;
    int lane = stride - 1;
    read_record(&save, stride, lane, record);
    int valid = match_settings_decode(&settings, record);
    int empty = empty_record(record);
    if (!valid && stride == 2) {
        read_record(&save, stride, 0, record);
        if (match_settings_decode(&settings, record)) {
            lane = 0;
            valid = 1;
        }
    }

    if (!exporting) {
        ok = valid ? write_settings(lua, config_path, &settings)
                   : fail(save_path, "no valid HAMOOPI settings record (check version and checksum)");
    } else if (valid || empty) {
        if (!read_settings(lua, config_path, &settings)) {
            goto done;
        }
        match_settings_encode(&settings, record);
        for (int i = 0; i < MATCH_SETTINGS_SAVE_SIZE; i++) {
            save.bytes[lane + i * stride] = record[i];
        }
        ok = write_file(save_path, &save);
    } else {
        fail(save_path, "settings area is occupied by an invalid or unknown record; use a new output file");
    }

done:
    lua_close(lua);
    free(save.bytes);
    return ok;
}

int main(int argc, char **argv) {
    const char usage[] =
        "Usage: hamoopi-match-settings export <genesis|snes> <SETUP.lua> <save.srm>\n"
        "       hamoopi-match-settings import <genesis|snes> <save.srm> <SETUP.lua>\n";
    if (argc == 2 && strcmp(argv[1], "--help") == 0) {
        fputs(usage, stdout);
        return EXIT_SUCCESS;
    }
    if (argc != 5 ||
        (strcmp(argv[1], "export") != 0 && strcmp(argv[1], "import") != 0) ||
        (strcmp(argv[2], "genesis") != 0 && strcmp(argv[2], "snes") != 0)) {
        fputs(usage, stderr);
        return EXIT_FAILURE;
    }
    int exporting = strcmp(argv[1], "export") == 0;
    int genesis = strcmp(argv[2], "genesis") == 0;
    const char *config = argv[exporting ? 3 : 4];
    const char *save = argv[exporting ? 4 : 3];
    return transfer(config, save, genesis, exporting) ? EXIT_SUCCESS : EXIT_FAILURE;
}
