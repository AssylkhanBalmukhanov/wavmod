[![Review Assignment Due Date](https://classroom.github.com/assets/deadline-readme-button-22041afd0340ce965d47ae6ef1cefeee28c7c493a6346c4f15d667ab976d596c.svg)](https://classroom.github.com/a/c-Tbil6P)
# Magnum Opus

This project is a lightweight, command-line tool written in C designed to manipulate uncompressed .wav audio files. Users interact with the program via a terminal interface, passing arguments to perform non-destructive editing tasks such as trimming, volume scaling, fading, and file concatenation.

### 1. Audio Trimming (Cut)

* **Description:**
    The user can extract a specific segment of audio by specifying a **start time** and an **end time** in seconds. The program reads the required number of samples from the input file's data chunk and writes them to a new output file.
* **CLI Acceptance Criteria (AC):**
    * **Command Structure:** The program must execute successfully using the required flags:
        ```bash
        ./wavmod -t -s <START_SEC> -e <END_SEC> <INPUT.wav> <OUTPUT.wav>
        ```
        *Example: `./wavmod -t -s 5 -e 10 input.wav output.wav`*
    * **WAV Header Update:** The final output file **must** have a correctly calculated **`ChunkSize`** and **`Subchunk2Size`** in its header to reflect the new, shorter file length.
    * **Error Handling:** The program must return a non-zero exit code and an error message if `<START_SEC>` is greater than or equal to `<END_SEC>`.

### 2. Volume Adjustment (Amplitude Scaling)

* **Description:**
    Users can increase or decrease the audio amplitude by applying a **scaling factor** (e.g., 0.5 for half volume, 1.5 for louder). This is achieved by iterating through the data chunk and multiplying every sample value by the factor.
* **CLI Acceptance Criteria (AC):**
    * **Command Structure:** The program must execute successfully using a scale factor argument:
        ```bash
        ./wavmod -v <FACTOR> <INPUT.wav> <OUTPUT.wav>
        ```
        *Example: `./wavmod -v 1.2 input.wav louder.wav`*
    * **Clipping Protection:** When a scaled sample value exceeds the maximum value for the bit depth (e.g., $32,767$ for 16-bit signed audio), the program **must clamp** the value to the maximum possible value instead of allowing integer overflow (which causes severe distortion).
    * **Factor Validation:** The program must reject and report an error if the user attempts to use a non-positive scale factor (i.e., less than or equal to 0).

### 3. Linear Fades (Fade-In / Fade-Out) (OPTIONAL)

* **Description:**
    The user can apply a smooth linear transition effect. **Fade-In** starts the audio silently and increases to full volume; **Fade-Out** decreases the audio from full volume to silence. Both require a specified duration.
* **CLI Acceptance Criteria (AC):**
    * **Command Structure:** The program must accept a fade type and duration:
        ```bash
        ./wavmod -f <TYPE> -d <DURATION_SEC> <INPUT.wav> <OUTPUT.wav>
        ```
        *Example (Fade Out): `./wavmod -f out -d 4.5 input.wav faded.wav`*
    * **Sample Calculation:** The program must correctly calculate the number of samples corresponding to `<DURATION_SEC>` using the file's **Sample Rate**.
    * **Linear Interpolation:** The amplitude multiplier must change linearly over the fade duration (e.g., for fade-in, the multiplier goes from $0$ to $1$).

### 4. File Merging (Concatenation)

* **Description:**
    The program concatenates two or more input `.wav` files into a single, continuous output file. This involves reading the raw data chunks sequentially and assembling a new WAV file around the combined data.
* **CLI Acceptance Criteria (AC):**
    * **Command Structure:** The program must accept a list of input files:
        ```bash
        ./wavmod -m <INPUT1.wav> <INPUT2.wav> <INPUT3.wav> <OUTPUT.wav>
        ```
    * **Compatibility Check:** Before processing, the program **must check** and **abort** with a clear error if the input files have mismatched crucial properties, such as:
        * **Sample Rate** (e.g., $44100 \text{ Hz}$ vs $48000 \text{ Hz}$).
        * **Number of Channels** (Mono vs Stereo).
        * **Bit Depth** (e.g., 16-bit vs 24-bit).
    * **Final Header Integrity:** The **`Subchunk2Size`** (data size) in the final output file must be the **sum of the data sizes** of all input files.
Dependencies

GCC (GNU Compiler Collection)
Make (Build automation)
Python3 (For test sample generation)


Build Instructions
1. Clone the Repository
bashgit clone <repository-url>
cd examproject1-AssylkhanBalmukhanov
2. Build the Project
bashmake
This compiles all source files and creates the wavmod executable.
3. Clean Build Artifacts
bashmake clean
Removes all object files and the executable.

Testing
The project includes a comprehensive test suite with 23 automated tests:

5 functionality tests
13 error handling tests
5 memory leak tests (if valgrind is available)

Run All Tests
bashmake test
Expected Output
========================================
RUNNING FUNCTIONALITY TESTS
========================================
[PASS] Volume scaling
[PASS] Trimming
[PASS] Fade In
[PASS] Fade Out
[PASS] Merging two files

========================================
RUNNING ERROR HANDLING TESTS
========================================
[TEST] Negative volume factor: PASS (Rejected correctly)
[TEST] Zero volume factor: PASS (Rejected correctly)
[TEST] Inverted trim timestamps: PASS (Rejected correctly)
[TEST] Negative trim start time: PASS (Rejected correctly)
[TEST] Negative trim end time: PASS (Rejected correctly)
[TEST] Trim beyond duration: PASS (Handled gracefully)
[TEST] Invalid fade type: PASS (Rejected correctly)
[TEST] Negative fade duration: PASS (Rejected correctly)
[TEST] Non-existent input file: PASS (Rejected correctly)
[TEST] Corrupted WAV file: PASS (Rejected correctly)
[TEST] Merging incompatible files: PASS (Rejected correctly)
[TEST] Merging files with different rates: PASS (Rejected correctly)
[TEST] Merge with insufficient files: PASS (Rejected correctly)

========================================
MEMORY LEAK TESTS (if Valgrind available)
========================================
[VALGRIND] Volume operation: PASS (No leaks)
[VALGRIND] Trim operation: PASS (No leaks)
[VALGRIND] Fade operation: PASS (No leaks)
[VALGRIND] Merge operation: PASS (No leaks)
[VALGRIND] Error handling (no leak on failure): PASS (No leaks)

Usage Examples
Basic Volume Adjustment
bash# Make audio quieter
./wavmod -v 0.5 song.wav quiet_song.wav

# Make audio louder
./wavmod -v 2.0 podcast.wav loud_podcast.wav
Extract Audio Segment
bash# Extract seconds 30-60 from a song
./wavmod -t -s 30 -e 60 full_song.wav chorus.wav

# Extract first 10 seconds
./wavmod -t -s 0 -e 10 interview.wav intro.wav
Apply Fade Effects
bash# Add fade-in to beginning
./wavmod -f in -d 3.0 music.wav music_fade_in.wav

# Add fade-out to ending
./wavmod -f out -d 5.0 music.wav music_fade_out.wav
Merge Multiple Files
bash# Combine podcast segments
./wavmod -m part1.wav part2.wav part3.wav full_episode.wav

# Create medley from songs
./wavmod -m song1.wav song2.wav song3.wav medley.wav
Complex Workflow Example
bash# 1. Extract a segment
./wavmod -t -s 10 -e 30 original.wav segment.wav

# 2. Adjust volume
./wavmod -v 1.5 segment.wav segment_loud.wav

# 3. Add fade out
./wavmod -f out -d 2.0 segment_loud.wav final.wav

Error Handling
The program includes comprehensive error handling for:
Input Validation

✅ Non-positive volume factors
✅ Negative time values
✅ Inverted time ranges (start ≥ end)
✅ Invalid fade types
✅ Negative fade durations

File Operations

✅ Non-existent input files
✅ Corrupted or invalid WAV files
✅ Missing RIFF/WAVE/fmt/data chunks
✅ Write failures (disk full)

Merge Operations

✅ Format mismatches (sample rate, channels, bit depth)
✅ Insufficient input files (< 2)
✅ Incompatible audio formats

All errors return non-zero exit codes and print descriptive error messages to stderr.

Project Structure
examproject1-AssylkhanBalmukhanov/
├── src/
│   ├── audio.c              # Audio processing implementations
│   ├── main.c               # CLI argument parsing and main logic
│   └── wavmod.h             # Header file with structs and function declarations
├── obj/                     # Object files (auto-generated)
├── tests/
│   ├── run_test.sh          # Comprehensive test suite
│   ├── sample.wav           # Generated test file
│   └── sample2.wav          # Generated test file
├── tests_output/            # Test output files (auto-generated)
├── Makefile                 # Build configuration
└── README.md                # This file

Implementation Details
WAV File Format
The program handles standard WAV file headers:

RIFF chunk identifier
WAVE format identifier
fmt subchunk (format information)
data subchunk (audio samples)

Memory Management

All dynamic memory is properly allocated and freed
Comprehensive error path cleanup
Defensive programming against corrupted files

Audio Processing

Volume: Direct sample multiplication with clipping protection
Trim: Sample extraction with header recalculation
Fade: Linear amplitude interpolation over duration
Merge: Sequential file concatenation with format validation


Code Quality
Standards Compliance

C Standard: C90 (ANSI C)
Code Style: K&R (Kernighan & Ritchie)
Compiler Flags: -Wall -Wextra (all warnings enabled)

Documentation

Doxygen-style comments throughout
Clear function documentation
Inline comments for complex logic

Testing

23 automated tests
100% pass rate
Edge case coverage

