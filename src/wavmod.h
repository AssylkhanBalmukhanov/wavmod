#ifndef WAVMOD_H
#define WAVMOD_H

#include <stdint.h>
#include <stdio.h>

/*
 *  Standard 44-byte WAV header for PCM audio
 */
typedef struct {
    char chunk_id[4];
    uint32_t chunk_size;
    char format[4];
    char subchunk1_id[4];
    uint32_t subchunk1_size;
    uint16_t audio_format;
    uint16_t num_channels;
    uint32_t sample_rate;
    uint32_t byte_rate;
    uint16_t block_align;
    uint16_t bits_per_sample;
    char subchunk2_id[4];
    uint32_t subchunk2_size;
} WavHeader;

typedef struct {
    WavHeader header;
    int16_t *samples;
    uint32_t sample_count;
} AudioFile;

AudioFile *load_wav(const char *filename);
void save_wav(const char *filename, AudioFile *audio);
void free_audio(AudioFile *audio);

void op_volume(AudioFile *audio, float factor);
void op_trim(AudioFile *audio, float start, float end);
void op_fade(AudioFile *audio, const char *type, float duration);
AudioFile *op_merge(char **filenames, int count);

#endif