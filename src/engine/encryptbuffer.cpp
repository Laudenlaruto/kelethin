// The encryption of buffers, block by block; and the variants that only copy.
struct Symmetric_key;

extern "C" {
void *memcpy(void *to, const void *from, __SIZE_TYPE__ size);
void rijndael_ecb_encrypt(const unsigned char *in, unsigned char *out, Symmetric_key *key);
void rijndael_ecb_decrypt(const unsigned char *in, unsigned char *out, Symmetric_key *key);
}

void DecryptBuffer(void *from, void *to, int size)
{
    memcpy(to, from, size);
}

void EncryptBuffer(void *from, void *to, int size)
{
    memcpy(to, from, size);
}

void encryptBuffer(const char *in, int size, char *out, int out_size, Symmetric_key *key)
{
    int blocks = size / 16;
    for (int i = 0; i < blocks; i++)
        rijndael_ecb_encrypt((const unsigned char *)in + i * 16, (unsigned char *)out + i * 16, key);
}

void decryptBuffer(const char *in, int size, char *out, int out_size, Symmetric_key *key)
{
    int blocks = size / 16;
    for (int i = 0; i < blocks; i++)
        rijndael_ecb_decrypt((const unsigned char *)in + i * 16, (unsigned char *)out + i * 16, key);
}
