#include "../src/platform/minidexed/reface_dx_system_store.h"

#include <cassert>
#include <cstdio>
#include <cstring>
#include <sys/stat.h>
#include <unistd.h>

using namespace minirefacedx::reface_dx;
using minirefacedx::platform::minidexed::RefaceDxSystemFileStore;

int main() {
    const char* root = "/tmp/minirefacedx-system-store-test";
    mkdir(root, 0777);
    const char* path = "/tmp/minirefacedx-system-store-test/system.rdxs";
    const char* temp = "/tmp/minirefacedx-system-store-test/system.rdxs.tmp";
    std::remove(path); std::remove(temp);

    SystemData source;
    makeDefaultSystemData(source);
    source.bytes[0x01] = 16;
    source.bytes[0x0E] = 1;
    RefaceDxSystemFileStore store(root);
    assert(store.save(source));
    SystemData loaded{};
    assert(store.load(loaded));
    assert(std::memcmp(&source, &loaded, sizeof(source)) == 0);

    FILE* file = std::fopen(path, "r+b");
    assert(file != 0);
    assert(std::fseek(file, 12, SEEK_SET) == 0);
    int byte = std::fgetc(file);
    assert(byte != EOF);
    assert(std::fseek(file, 12, SEEK_SET) == 0);
    assert(std::fputc(byte ^ 1, file) != EOF);
    assert(std::fclose(file) == 0);
    assert(!store.load(loaded));

    assert(store.save(source));
    assert(store.load(loaded));
    std::remove(path); std::remove(temp); rmdir(root);
    return 0;
}
