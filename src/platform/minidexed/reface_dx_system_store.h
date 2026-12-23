/*
 * FAT/newlib-compatible persistent Reface DX system settings.
 * The root directory must already exist; the file is system.rdxs.
 */
#ifndef MINIREFACEDX_REFACE_DX_SYSTEM_STORE_H
#define MINIREFACEDX_REFACE_DX_SYSTEM_STORE_H

#include "../../voice/reface_dx_system_file.h"

#include <cstdio>
#include <cstring>

namespace minirefacedx {
namespace platform {
namespace minidexed {

class RefaceDxSystemFileStore {
public:
    explicit RefaceDxSystemFileStore(const char* rootDirectory = "/reface/voice") {
        if (rootDirectory == 0) rootDirectory = "";
        std::snprintf(rootDirectory_, sizeof(rootDirectory_), "%s", rootDirectory);
    }

    bool load(reface_dx::SystemData& destination) const {
        char path[160], backup[168];
        if (!makePath(path, sizeof(path)) ||
            !makeBackupPath(path, backup, sizeof(backup))) return false;
        reface_dx::SystemData candidate;
        if (!readSystemFile(path, candidate)) {
            std::remove(path);
            if (std::rename(backup, path) != 0 ||
                !readSystemFile(path, candidate))
                return false;
        }
        destination = candidate;
        return true;
    }

    bool save(const reface_dx::SystemData& source) const {
        char path[160], temporary[168], backup[168];
        if (!makePath(path, sizeof(path)) ||
            !makeBackupPath(path, backup, sizeof(backup))) return false;
        const int n = std::snprintf(temporary, sizeof(temporary), "%s.tmp", path);
        if (n < 0 || static_cast<size_t>(n) >= sizeof(temporary)) return false;
        uint8_t bytes[reface_dx::kSystemFileSize];
        size_t length = 0;
        if (reface_dx::encodeSystemFile(source, bytes, sizeof(bytes), length) !=
            reface_dx::SystemFileStatus::Ok) return false;
        FILE* file = std::fopen(temporary, "wb");
        if (file == 0) return false;
        const size_t written = std::fwrite(bytes, 1, length, file);
        const bool flushed = std::fflush(file) == 0;
        const bool closed = std::fclose(file) == 0;
        if (written != length || !flushed || !closed) {
            std::remove(temporary);
            return false;
        }
        std::remove(backup);
        bool hadPrevious = false;
        FILE* previous = std::fopen(path, "rb");
        if (previous != 0) {
            std::fclose(previous);
            if (std::rename(path, backup) != 0) {
                std::remove(temporary);
                return false;
            }
            hadPrevious = true;
        }
        if (std::rename(temporary, path) != 0) {
            if (hadPrevious) std::rename(backup, path);
            std::remove(temporary);
            return false;
        }
        if (hadPrevious) std::remove(backup);
        return true;
    }

private:
    static bool makeBackupPath(const char* path, char* output, size_t capacity) {
        const int n = std::snprintf(output, capacity, "%s.bak", path);
        return n >= 0 && static_cast<size_t>(n) < capacity;
    }

    static bool readSystemFile(const char* path, reface_dx::SystemData& destination) {
        FILE* file = std::fopen(path, "rb");
        if (file == 0) return false;
        uint8_t bytes[reface_dx::kSystemFileSize];
        const size_t count = std::fread(bytes, 1, sizeof(bytes), file);
        const int trailing = std::fgetc(file);
        const bool ioError = std::ferror(file) != 0;
        std::fclose(file);
        if (count != sizeof(bytes) || trailing != EOF || ioError) return false;
        return reface_dx::decodeSystemFile(bytes, sizeof(bytes), destination) ==
               reface_dx::SystemFileStatus::Ok;
    }

    bool makePath(char* output, size_t capacity) const {
        if (output == 0 || capacity == 0) return false;
        const int n = std::snprintf(output, capacity, "%s/system.rdxs",
                                    rootDirectory_);
        return n >= 0 && static_cast<size_t>(n) < capacity;
    }

    char rootDirectory_[96];
};

} // namespace minidexed
} // namespace platform
} // namespace minirefacedx

#endif
