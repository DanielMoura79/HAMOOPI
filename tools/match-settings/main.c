#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include "backend/sdl/minini/minIni.h"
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

static int ini_update(const char *path, const MatchSettings *settings) {
    for (int i = 0; i < MATCH_SETTING_COUNT; i++) {
        if (!ini_putl("CONFIG", match_config_keys[i], settings->values[i], path) ||
            ini_getl("CONFIG", match_config_keys[i], LONG_MIN, path) != settings->values[i]) {
            return 0;
        }
    }
    return 1;
}

static int write_file(const char *path, const Buffer *data, const MatchSettings *ini) {
    static const char suffix[] = ".hamoopi.XXXXXX";
    size_t length = strlen(path) + sizeof(suffix);
    if (ini && length > INI_BUFFERSIZE) {
        return fail(path, "path is too long for INI editing");
    }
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
    ok = ok && (!ini || ini_update(temp, ini)) && replace_file(temp, path);
    if (!ok) {
        remove(temp);
    }
    free(temp);
    return ok || fail(path, "could not write output");
}

static int ini_load(const char *path, Buffer *ini) {
    return read_file(path, ini, 0) &&
           (!memchr(ini->bytes, 0, ini->size) || fail(path, "expected a text INI file"));
}

static void read_settings(const char *path, MatchSettings *settings) {
    for (int i = 0; i < MATCH_SETTING_COUNT; i++) {
        long value = ini_getl("CONFIG", match_config_keys[i], match_settings_defaults.values[i], path);
        int bounded = value > INT_MAX ? INT_MAX : value < INT_MIN ? INT_MIN : (int)value;
        settings->values[i] = match_setting_clamp(i, bounded);
    }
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

static int transfer(const char *ini_path, const char *save_path, int genesis, int exporting) {
    Buffer ini = {0};
    Buffer save = {0};
    FightU8 record[MATCH_SETTINGS_SAVE_SIZE];
    MatchSettings settings;
    int ok = 0;

    if (!ini_load(ini_path, &ini) || !read_file(save_path, &save, exporting)) {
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
        ok = valid ? write_file(ini_path, &ini, &settings)
                   : fail(save_path, "no valid HAMOOPI settings record (check version and checksum)");
    } else if (valid || empty) {
        read_settings(ini_path, &settings);
        match_settings_encode(&settings, record);
        for (int i = 0; i < MATCH_SETTINGS_SAVE_SIZE; i++) {
            save.bytes[lane + i * stride] = record[i];
        }
        ok = write_file(save_path, &save, NULL);
    } else {
        fail(save_path, "settings area is occupied by an invalid or unknown record; use a new output file");
    }

done:
    free(ini.bytes);
    free(save.bytes);
    return ok;
}

int main(int argc, char **argv) {
    const char usage[] =
        "Usage: hamoopi-match-settings export <genesis|snes> <SETUP.ini> <save.srm>\n"
        "       hamoopi-match-settings import <genesis|snes> <save.srm> <SETUP.ini>\n";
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
    const char *ini = argv[exporting ? 3 : 4];
    const char *save = argv[exporting ? 4 : 3];
    return transfer(ini, save, genesis, exporting) ? EXIT_SUCCESS : EXIT_FAILURE;
}
