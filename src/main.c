#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "wavmod.h"

/**
 * @brief Prints the usage manual to stderr.
 */
static void print_usage(const char *prog_name)
{
	fprintf(stderr, "Wavmod: wavmod - WAV Manipulation Tool\n");
	fprintf(stderr, "Usage:\n");
	fprintf(stderr, "  %s -v <factor> <in> <out>            : Adjust volume\n", prog_name);
	fprintf(stderr, "  %s -t -s <start> -e <end> <in> <out> : Trim segment\n", prog_name);
	fprintf(stderr, "  %s -f <in|out> -d <dur> <in> <out>   : Apply fade\n", prog_name);
	fprintf(stderr, "  %s -m <in1> <in2> ... <out>          : Merge files\n", prog_name);
}

/**
 * @brief Main entry point for wavmod.
 *
 * Orchestrates CLI argument parsing and invokes audio processing logic.
 * Returns 0 on success, 1 on failure.
 */
int main(int argc, char **argv)
{
	AudioFile *audio = NULL;

	if (argc < 2) {
		print_usage(argv[0]);
		return 1;
	}

	/* Feature 1: Volume Scaling */
	if (strcmp(argv[1], "-v") == 0) {
		float factor;
		if (argc != 5) {
			print_usage(argv[0]);
			return 1;
		}

		factor = (float)atof(argv[2]);
		/* Error Check: Negative/Zero Volume */
		if (factor <= 0) {
			fprintf(stderr, "error: volume factor must be positive\n");
			return 1;
		}

		if ((audio = load_wav(argv[3])) == NULL) {
			return 1;
		}

		op_volume(audio, factor);
		save_wav(argv[4], audio);
		free_audio(audio);
	}
	/* Feature 2: Trimming */
	else if (strcmp(argv[1], "-t") == 0) {
		float start, end;
		if (argc != 8 || strcmp(argv[2], "-s") != 0 || strcmp(argv[4], "-e") != 0) {
			print_usage(argv[0]);
			return 1;
		}

		start = (float)atof(argv[3]);
		end = (float)atof(argv[5]);

		/* FIX #5: Check for negative time values */
		if (start < 0 || end < 0) {
			fprintf(stderr, "error: time values cannot be negative\n");
			return 1;
		}

		/* Error Check: End before Start */
		if (start >= end) {
			fprintf(stderr, "error: start time must be less than end time\n");
			return 1;
		}

		if ((audio = load_wav(argv[6])) == NULL) {
			return 1;
		}

		op_trim(audio, start, end);
		save_wav(argv[7], audio);
		free_audio(audio);
	}
	/* Feature 3: Fading */
	else if (strcmp(argv[1], "-f") == 0) {
		float duration;
		if (argc != 7 || strcmp(argv[3], "-d") != 0) {
			print_usage(argv[0]);
			return 1;
		}

		/* FIX #6: Validate fade type early */
		if (strcmp(argv[2], "in") != 0 && strcmp(argv[2], "out") != 0) {
			fprintf(stderr, "error: fade type must be 'in' or 'out'\n");
			return 1;
		}

		duration = (float)atof(argv[4]);
		if (duration < 0) {
			fprintf(stderr, "error: fade duration cannot be negative\n");
			return 1;
		}

		if ((audio = load_wav(argv[5])) == NULL) {
			return 1;
		}

		op_fade(audio, argv[2], duration);
		save_wav(argv[6], audio);
		free_audio(audio);
	}
	/* Feature 4: Merging */
	else if (strcmp(argv[1], "-m") == 0) {
		int input_count;
		if (argc < 5) {
			fprintf(stderr, "error: need at least two input files to merge\n");
			print_usage(argv[0]);
			return 1;
		}

		input_count = argc - 3;
		audio = op_merge(&argv[2], input_count);

		if (audio != NULL) {
			save_wav(argv[argc - 1], audio);
			free_audio(audio);
		} else {
			fprintf(stderr, "error: merge operation failed\n");
			return 1;
		}
	}
	else {
		fprintf(stderr, "error: unknown option %s\n", argv[1]);
		print_usage(argv[0]);
		return 1;
	}
	printf("Operation Successful \n");
	return 0;
}