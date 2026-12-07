/*
 * Tests of the 49-bit entry points and of running an encoder and a decoder at the same time:
 *   bits_test in.raw          16-bit 8 kHz PCM, at least a few seconds
 *
 *  1. ambe_enc_bits() + ambe_encode_frame() gives the bytes of ambe_enc_frame()
 *  2. ambe_decode_frame() + ambe_dec_bits() gives the samples of ambe_dec_frame()
 *  3. encoder and decoder in two threads give the same results as one after the other. This needs
 *     -DAMBE_DEC_OWN_SCRATCH; without it the two share a work area and the check fails.
 *
 *   gcc -O2 -pthread -DAMBE_DEC_OWN_SCRATCH -Ic/ambe c/test/bits_test.c c/ambe/<all>.c -o bits_test
 */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ambe.h"

#define ROUNDS 20 /* concurrent runs */

static int16_t *pcm_in;
static size_t frames;
static uint8_t *ref_bits;  /* 9 bytes a frame */
static int16_t *ref_pcm;   /* AMBE_N a frame */

static size_t encode(uint8_t *bits)
{
    static ambe_encoder enc;
    size_t n = 0;
    ambe_enc_init(&enc);
    for (size_t i = 0; i < frames; i++) {
        n += (size_t)ambe_enc_frame(&enc, pcm_in + i * AMBE_N, bits + 9 * n);
    }
    return n;
}

static void decode(const uint8_t *bits, size_t n, int16_t *pcm)
{
    static ambe_decoder dec;
    ambe_dec_init(&dec);
    for (size_t i = 0; i < n; i++) {
        ambe_dec_frame(&dec, bits + 9 * i, pcm + i * AMBE_N);
    }
}

typedef struct {
    size_t n;
    int bad;
} job_t;

static void *encode_thread(void *arg)
{
    job_t *j = arg;
    uint8_t *bits = malloc(9 * frames);
    for (int r = 0; r < ROUNDS; r++) {
        j->bad += encode(bits) != j->n || memcmp(bits, ref_bits, 9 * j->n) != 0;
    }
    free(bits);
    return NULL;
}

static void *decode_thread(void *arg)
{
    job_t *j = arg;
    int16_t *pcm = malloc(sizeof(int16_t) * AMBE_N * j->n);
    for (int r = 0; r < 4 * ROUNDS; r++) { /* decoding is faster: keep it busy while the encoder runs */
        decode(ref_bits, j->n, pcm);
        j->bad += memcmp(pcm, ref_pcm, sizeof(int16_t) * AMBE_N * j->n) != 0;
    }
    free(pcm);
    return NULL;
}

int main(int argc, char **argv)
{
    FILE *f = argc == 2 ? fopen(argv[1], "rb") : NULL;
    if (!f) {
        fprintf(stderr, "usage: bits_test in.raw\n");
        return 2;
    }
    fseek(f, 0, SEEK_END);
    frames = (size_t)ftell(f) / (2 * AMBE_N);
    rewind(f);
    pcm_in = malloc(sizeof(int16_t) * AMBE_N * frames);
    ref_bits = malloc(9 * frames);
    ref_pcm = malloc(sizeof(int16_t) * AMBE_N * frames);
    if (fread(pcm_in, 2 * AMBE_N, frames, f) != frames) {
        return 2;
    }
    fclose(f);
    size_t n = encode(ref_bits);
    decode(ref_bits, n, ref_pcm);

    /* 1 and 2 */
    static ambe_encoder enc;
    static ambe_decoder dec;
    ambe_enc_init(&enc);
    ambe_dec_init(&dec);
    size_t k = 0, bad_enc = 0, bad_dec = 0;
    for (size_t i = 0; i < frames; i++) {
        uint8_t d49[49], out9[9];
        if (!ambe_enc_bits(&enc, pcm_in + i * AMBE_N, d49)) {
            continue;
        }
        ambe_encode_frame(d49, out9);
        bad_enc += memcmp(out9, ref_bits + 9 * k, 9) != 0;
        uint8_t back[49];
        int errs = ambe_decode_frame(ref_bits + 9 * k, back);
        int16_t pcm[AMBE_N];
        ambe_dec_bits(&dec, back, errs, pcm);
        bad_dec += memcmp(pcm, ref_pcm + k * AMBE_N, sizeof(pcm)) != 0;
        k++;
    }
    printf("%zu frames: enc_bits differs in %zu, dec_bits differs in %zu\n", k, bad_enc, bad_dec);
    fflush(stdout);

    /* 3 */
    job_t je = {n, 0}, jd = {n, 0};
    pthread_t te, td;
    pthread_create(&te, NULL, encode_thread, &je);
    pthread_create(&td, NULL, decode_thread, &jd);
    pthread_join(te, NULL);
    pthread_join(td, NULL);
    printf("concurrent: encoder wrong in %d of %d runs, decoder wrong in %d of %d runs\n", je.bad, ROUNDS, jd.bad,
           4 * ROUNDS);
    return (k != n || bad_enc || bad_dec || je.bad || jd.bad) ? 1 : 0;
}
