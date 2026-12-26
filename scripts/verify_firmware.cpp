// Checks signed firmware files with lib/FirmwareSignature, the code the devices run. Used by the release workflows,
// which show how to build it. sign_firmware.py verify is a separate implementation of the same check.

#include <FirmwareSignature.h>

#include <cstdio>

int main(int argc, char ** argv) {
    int failed = argc < 2; // no files is a failure too
    for (int i = 1; i < argc; i++) {
        FirmwareSignature signature;
        signature.begin();

        FILE * file = fopen(argv[i], "rb");
        if (file) {
            uint8_t buf[1024];
            size_t  n;
            while ((n = fread(buf, 1, sizeof(buf), file)) > 0) {
                signature.write(buf, n, [](const uint8_t *, size_t) { return true; });
            }
            fclose(file);
        }

        const bool ok = file && signature.verify();
        printf("%s: %s\n", argv[i], ok ? "signed" : "NOT signed");
        failed |= !ok;
    }
    return failed;
}
