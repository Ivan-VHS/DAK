#include "processor_evidence.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <string.h>

int main(void) {
    char hash[PL_TR_SHA256_HEX_SIZE];
    static const char multi_block[] =
        "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";

    assert(pl_tr_sha256_hex("abc", 3u, hash) == 0);
    assert(strcmp(hash,
        "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad") == 0);

    /* Empty input is valid; NULL is allowed only with size 0. */
    assert(pl_tr_sha256_hex(NULL, 0u, hash) == 0);
    assert(strcmp(hash,
        "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855") == 0);

    /* This NIST vector crosses the 55-byte padding boundary and uses two blocks. */
    assert(pl_tr_sha256_hex(multi_block, sizeof multi_block - 1u, hash) == 0);
    assert(strcmp(hash,
        "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1") == 0);

    assert(pl_tr_sha256_hex(NULL, 1u, hash) != 0);
    assert(pl_tr_sha256_hex("abc", 3u, NULL) != 0);
    return 0;
}
