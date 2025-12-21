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
## Dependencies

- GCC
- Make
- Valgrind

## Build Instructions

1. Clone the repository:
```bash
git clone 
cd project-name
```

2. Build the project:
```bash
make all
```

3. Run tests:
```bash
make test
```

## Usage Examples
	
### To see usage: 
```bash
./wavmod
```

```bash
Wavmod: wavmod - WAV Manipulation Tool
Usage:
  ./wavmod -v <factor> <in> <out>            : Adjust volume
  ./wavmod -t -s <start> -e <end> <in> <out> : Trim segment
  ./wavmod -f <in|out> -d <dur> <in> <out>   : Apply fade
  ./wavmod -m <in1> <in2> ... <out>          : Merge files
```


### Volume Adjustment:
```bash
./wavmod -v 6 absolute.wav 2.wav
```

```bash
Operation Successful
```


### Trim segment:
```bash
./wavmod -t -s 2 -e 4 absolute.wav 3.wav
```

```bash
Operation Successful 
```

### Fade in/out: 
```bash
./wavmod -f in -d 6 absolute.wav 4.wav
```

```bash
Operation Successful 
```

### Merging files: 
```bash
./wavmod -m absolute.wav 2.wav 3.wav 4.wav output.wav
```
```bash
Operation Successful 
```

### Codestyle
I used a K&R codestyle while writing this project, for the reference I used following website:  https://www.cas.mcmaster.ca/~carette/SE3M04/2004/slides/CCodingStyle.html 


