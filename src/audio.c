#include <stdlib.h>
#include <string.h>
#include "wavmod.h"

#define MAX_16BIT 32767
#define MIN_16BIT -32768

/**
 * Reads a WAV file and allocates memory for samples.
 * Includes validation for RIFF/WAVE format and handles non-standard headers.
 */
AudioFile *load_wav(const char *filename)
{
	FILE *fp;
	AudioFile *audio;
	char chunk_id[4];
	uint32_t chunk_size;
	long data_pos;

	if ((fp = fopen(filename, "rb")) == NULL) {
		fprintf(stderr, "error: cannot open %s\n", filename);
		return NULL;
	}

	audio = (AudioFile *)malloc(sizeof(AudioFile));
	if (!audio) {
		fclose(fp);
		return NULL;
	}

	/* Read RIFF header */
	if (fread(&audio->header.chunk_id, 4, 1, fp) != 1 ||
	    fread(&audio->header.chunk_size, 4, 1, fp) != 1 ||
	    fread(&audio->header.format, 4, 1, fp) != 1) {
		fprintf(stderr, "error: invalid header in %s\n", filename);
		free(audio);
		fclose(fp);
		return NULL;
	}

	/* VALIDATION: Check for RIFF and WAVE magic numbers */
	if (strncmp(audio->header.chunk_id, "RIFF", 4) != 0 ||
	    strncmp(audio->header.format, "WAVE", 4) != 0) {
		fprintf(stderr, "error: %s is not a valid WAVE file\n", filename);
		free(audio);
		fclose(fp);
		return NULL;
	}

	/* Find and read fmt chunk */
	while (1) {
		if (fread(chunk_id, 4, 1, fp) != 1) {
			fprintf(stderr, "error: %s missing fmt subchunk\n", filename);
			free(audio);
			fclose(fp);
			return NULL;
		}

		if (fread(&chunk_size, 4, 1, fp) != 1) {
			fprintf(stderr, "error: invalid chunk in %s\n", filename);
			free(audio);
			fclose(fp);
			return NULL;
		}

		if (strncmp(chunk_id, "fmt ", 4) == 0) {
			/* Found fmt chunk */
			memcpy(audio->header.subchunk1_id, chunk_id, 4);
			audio->header.subchunk1_size = chunk_size;

			/* Read fmt chunk data */
			if (fread(&audio->header.audio_format, 2, 1, fp) != 1 ||
			    fread(&audio->header.num_channels, 2, 1, fp) != 1 ||
			    fread(&audio->header.sample_rate, 4, 1, fp) != 1 ||
			    fread(&audio->header.byte_rate, 4, 1, fp) != 1 ||
			    fread(&audio->header.block_align, 2, 1, fp) != 1 ||
			    fread(&audio->header.bits_per_sample, 2, 1, fp) != 1) {
				fprintf(stderr, "error: invalid fmt chunk in %s\n", filename);
				free(audio);
				fclose(fp);
				return NULL;
			}

			/* Skip any extra bytes in fmt chunk */
			if (chunk_size > 16) {
				fseek(fp, chunk_size - 16, SEEK_CUR);
			}
			break;
		} else {
			/* Skip this chunk */
			fseek(fp, chunk_size, SEEK_CUR);
		}
	}

	/* Find and read data chunk */
	while (1) {
		data_pos = ftell(fp);

		if (fread(chunk_id, 4, 1, fp) != 1) {
			fprintf(stderr, "error: %s missing data subchunk\n", filename);
			free(audio);
			fclose(fp);
			return NULL;
		}

		if (fread(&chunk_size, 4, 1, fp) != 1) {
			fprintf(stderr, "error: invalid chunk in %s\n", filename);
			free(audio);
			fclose(fp);
			return NULL;
		}

		if (strncmp(chunk_id, "data", 4) == 0) {
			/* Found data chunk */
			memcpy(audio->header.subchunk2_id, chunk_id, 4);
			audio->header.subchunk2_size = chunk_size;
			break;
		} else {
			/* Skip this chunk */
			fseek(fp, chunk_size, SEEK_CUR);
		}
	}

	audio->sample_count = audio->header.subchunk2_size / sizeof(int16_t);

	/* Safety check to prevent massive allocations on corrupt headers */
	if (audio->header.subchunk2_size > 1000000000) { /* 1GB limit */
		fprintf(stderr, "error: data chunk in %s is too large or corrupt\n", filename);
		free(audio);
		fclose(fp);
		return NULL;
	}

	audio->samples = (int16_t *)malloc(audio->header.subchunk2_size);
	if (!audio->samples) {
		fprintf(stderr, "error: failed to allocate memory for samples\n");
		free(audio);
		fclose(fp);
		return NULL;
	}

	if (fread(audio->samples, sizeof(int16_t), audio->sample_count, fp) != audio->sample_count) {
		fprintf(stderr, "warning: read fewer samples than expected from %s\n", filename);
	}

	fclose(fp);
	return audio;
}

/**
 * Writes the AudioFile to disk.
 */
void save_wav(const char *filename, AudioFile *audio)
{
	FILE *fp;

	if ((fp = fopen(filename, "wb")) == NULL) {
		fprintf(stderr, "error: cannot write to %s\n", filename);
		return;
	}

	if (fwrite(&audio->header, sizeof(WavHeader), 1, fp) != 1) {
		fprintf(stderr, "error: failed to write header to %s\n", filename);
		fclose(fp);
		return;
	}

	if (fwrite(audio->samples, sizeof(int16_t), audio->sample_count, fp) != audio->sample_count) {
		fprintf(stderr, "error: failed to write samples to %s\n", filename);
		fclose(fp);
		return;
	}

	fclose(fp);
}

/**
 * Frees audio samples and the container.
 */
void free_audio(AudioFile *audio)
{
	if (audio) {
		if (audio->samples)
			free(audio->samples);
		free(audio);
	}
}

/**
 * Scales volume with clipping protection.
 */
void op_volume(AudioFile *audio, float factor)
{
	uint32_t i;
	int32_t val;

	for (i = 0; i < audio->sample_count; i++) {
		val = (int32_t)(audio->samples[i] * factor);
		if (val > MAX_16BIT)
			val = MAX_16BIT;
		else if (val < MIN_16BIT)
			val = MIN_16BIT;
		audio->samples[i] = (int16_t)val;
	}
}

/**
 * Extracts a segment of audio.
 */
void op_trim(AudioFile *audio, float start, float end)
{
	uint32_t start_s, end_s, new_count, i;
	int16_t *new_data;

	start_s = (uint32_t)(start * audio->header.sample_rate * audio->header.num_channels);
	end_s = (uint32_t)(end * audio->header.sample_rate * audio->header.num_channels);

	if (end_s > audio->sample_count)
		end_s = audio->sample_count;

	if (start_s >= end_s) return;

	new_count = end_s - start_s;
	new_data = (int16_t *)malloc(new_count * sizeof(int16_t));
	if (!new_data) {
		fprintf(stderr, "error: memory allocation failed during trim\n");
		return;
	}

	for (i = 0; i < new_count; i++)
		new_data[i] = audio->samples[start_s + i];

	free(audio->samples);
	audio->samples = new_data;
	audio->sample_count = new_count;
	audio->header.subchunk2_size = new_count * sizeof(int16_t);
	audio->header.chunk_size = 36 + audio->header.subchunk2_size;
}

/**
 * Applies linear fade in or out.
 */
void op_fade(AudioFile *audio, const char *type, float duration)
{
	uint32_t f_samples, i, idx;
	float factor;
	int is_out;

	/* Validate fade type */
	if (strcmp(type, "in") != 0 && strcmp(type, "out") != 0) {
		fprintf(stderr, "error: fade type must be 'in' or 'out'\n");
		return;
	}

	is_out = (strcmp(type, "out") == 0);

	f_samples = (uint32_t)(duration * audio->header.sample_rate * audio->header.num_channels);
	if (f_samples > audio->sample_count)
		f_samples = audio->sample_count;

	for (i = 0; i < f_samples; i++) {
		factor = (float)i / (float)f_samples;
		if (is_out) {
			idx = audio->sample_count - f_samples + i;
			audio->samples[idx] = (int16_t)(audio->samples[idx] * (1.0f - factor));
		} else {
			audio->samples[i] = (int16_t)(audio->samples[i] * factor);
		}
	}
}

/**
 * Concatenates multiple WAV files with strict validation.
 */
AudioFile *op_merge(char **filenames, int count)
{
	int i;
	AudioFile *master, *temp;
	uint32_t total_s;
	int16_t *merged, *ptr;

	if ((master = load_wav(filenames[0])) == NULL)
		return NULL;

	total_s = master->sample_count;

	for (i = 1; i < count; i++) {
		if ((temp = load_wav(filenames[i])) == NULL) {
			fprintf(stderr, "error: failed to load %s\n", filenames[i]);
			free_audio(master);
			return NULL;
		}

		if (temp->header.sample_rate != master->header.sample_rate ||
			temp->header.num_channels != master->header.num_channels ||
			temp->header.bits_per_sample != master->header.bits_per_sample) {

			fprintf(stderr, "error: format mismatch in %s\n", filenames[i]);
			free_audio(temp);
			free_audio(master);
			return NULL;
		}

		total_s += temp->sample_count;
		free_audio(temp);
	}

	merged = (int16_t *)malloc(total_s * sizeof(int16_t));
	if (!merged) {
		fprintf(stderr, "error: memory allocation failed during merge\n");
		free_audio(master);
		return NULL;
	}
	ptr = merged;

	for (i = 0; i < count; i++) {
		temp = load_wav(filenames[i]);
		if (temp) {
			memcpy(ptr, temp->samples, temp->sample_count * sizeof(int16_t));
			ptr += temp->sample_count;
			free_audio(temp);
		}
	}

	free(master->samples);
	master->samples = merged;
	master->sample_count = total_s;
	master->header.subchunk2_size = total_s * sizeof(int16_t);
	master->header.chunk_size = 36 + master->header.subchunk2_size;

	return master;
}