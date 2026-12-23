/*
 * FAT/newlib-compatible MiniDexed program store for Reface DX voices.
 *
 * The root directory must already exist on the mounted SD card. Each program
 * is stored as B<bank>P<slot>.rdxv (bank 0..3, slot 0..7).
 */
#ifndef MINIREFACEDX_REFACE_DX_FILE_STORE_H
#define MINIREFACEDX_REFACE_DX_FILE_STORE_H

#include "../../midi/reface_dx_midi_adapter.h"
#include "../../voice/reface_dx_voice_file.h"

#include <cstdio>
#include <cstring>

namespace minirefacedx {
namespace platform {
namespace minidexed {

class RefaceDxFileProgramStore : public reface_dx::VoiceProgramStore {
public:
    explicit RefaceDxFileProgramStore(const char* rootDirectory = "/reface/voice") {
        if (rootDirectory == 0) rootDirectory = "";
        std::snprintf(rootDirectory_, sizeof(rootDirectory_), "%s", rootDirectory);
    }

    bool loadProgram(uint8_t bank, uint8_t program,
                     reface_dx::VoiceData& destination) override {
        char path[160], backup[168];
        if (!makePath(bank, program, path, sizeof(path)) ||
            !makeBackupPath(path, backup, sizeof(backup))) return false;
        reface_dx::VoiceData candidate;
        if (!readVoiceFile(path, candidate)) {
            // Recover the last known-good copy if power failed during replace.
            std::remove(path);
            if (std::rename(backup, path) != 0 ||
                !readVoiceFile(path, candidate))
                return false;
        }
        destination = candidate;
        return true;
    }

    bool saveProgram(uint8_t bank, uint8_t program,
                     const reface_dx::VoiceData& source) override {
        char path[160], temporary[168], backup[168];
        if (!makePath(bank, program, path, sizeof(path)) ||
            !makeBackupPath(path, backup, sizeof(backup))) return false;
        const int n = std::snprintf(temporary, sizeof(temporary), "%s.tmp", path);
        if (n < 0 || static_cast<size_t>(n) >= sizeof(temporary)) return false;

        uint8_t bytes[reface_dx::kVoiceFileSize];
        size_t length = 0;
        if (reface_dx::encodeVoiceFile(source, bytes, sizeof(bytes), length) !=
            reface_dx::VoiceFileStatus::Ok)
            return false;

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

    static bool readVoiceFile(const char* path, reface_dx::VoiceData& destination) {
        FILE* file = std::fopen(path, "rb");
        if (file == 0) return false;
        uint8_t bytes[reface_dx::kVoiceFileSize];
        const size_t count = std::fread(bytes, 1, sizeof(bytes), file);
        const int trailing = std::fgetc(file);
        const bool ioError = std::ferror(file) != 0;
        std::fclose(file);
        if (count != sizeof(bytes) || trailing != EOF || ioError) return false;
        return reface_dx::decodeVoiceFile(bytes, sizeof(bytes), destination) ==
               reface_dx::VoiceFileStatus::Ok;
    }

    bool makePath(uint8_t bank, uint8_t program,
                  char* output, size_t capacity) const {
        if (bank > 3 || program > 7 || output == 0 || capacity == 0)
            return false;
        const int n = std::snprintf(output, capacity, "%s/B%uP%u.rdxv",
                                    rootDirectory_, (unsigned)bank,
                                    (unsigned)program);
        return n >= 0 && static_cast<size_t>(n) < capacity;
    }

    char rootDirectory_[96];
};

} // namespace minidexed
} // namespace platform
} // namespace minirefacedx

#endif
