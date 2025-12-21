#!/bin/bash

# Configuration
PROG=./wavmod
SAMPLE=tests/sample.wav
OUT_DIR=tests_output
mkdir -p $OUT_DIR

# Color codes for better output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Check if valgrind is installed
VALGRIND_AVAILABLE=0
if command -v valgrind &> /dev/null; then
    VALGRIND_AVAILABLE=1
    echo "Valgrind detected: Memory leak testing enabled"
else
    echo -e "${YELLOW}Warning: Valgrind not found. Install with 'sudo apt-get install valgrind'${NC}"
    echo "Continuing without memory leak checks..."
fi

# 1. Setup: Generate a valid 16-bit PCM wav for testing
echo "Setting up test environment..."
python3 -c "import wave, struct, math;
w = wave.open('$SAMPLE', 'w'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(44100); data = [int(10000*math.sin(x/10.0)) for x in range(44100*2)]; w.writeframes(struct.pack('<' + ('h'*len(data)), *data)); w.close()" 2>/dev/null

if [ ! -f "$SAMPLE" ]; then
    echo -e "${RED}Error: Could not create test sample.${NC}"
    exit 1
fi

# Generate a second sample for merging tests
python3 -c "import wave, struct, math;
w = wave.open('tests/sample2.wav', 'w'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(44100); data = [int(5000*math.sin(x/5.0)) for x in range(44100)]; w.writeframes(struct.pack('<' + ('h'*len(data)), *data)); w.close()" 2>/dev/null

echo "========================================"
echo "RUNNING FUNCTIONALITY TESTS"
echo "========================================"

# Test Volume
$PROG -v 0.5 $SAMPLE $OUT_DIR/vol.wav > /dev/null 2>&1
if [ $? -eq 0 ]; then
    echo -e "${GREEN}[PASS]${NC} Volume scaling"
else
    echo -e "${RED}[FAIL]${NC} Volume scaling"
fi

# Test Trim
$PROG -t -s 0.5 -e 1.5 $SAMPLE $OUT_DIR/trim.wav > /dev/null 2>&1
if [ $? -eq 0 ]; then
    echo -e "${GREEN}[PASS]${NC} Trimming"
else
    echo -e "${RED}[FAIL]${NC} Trimming"
fi

# Test Fade In
$PROG -f in -d 1.0 $SAMPLE $OUT_DIR/fade_in.wav > /dev/null 2>&1
if [ $? -eq 0 ]; then
    echo -e "${GREEN}[PASS]${NC} Fade In"
else
    echo -e "${RED}[FAIL]${NC} Fade In"
fi

# Test Fade Out
$PROG -f out -d 1.0 $SAMPLE $OUT_DIR/fade_out.wav > /dev/null 2>&1
if [ $? -eq 0 ]; then
    echo -e "${GREEN}[PASS]${NC} Fade Out"
else
    echo -e "${RED}[FAIL]${NC} Fade Out"
fi

# Test Merge
$PROG -m $SAMPLE tests/sample2.wav $OUT_DIR/merged.wav > /dev/null 2>&1
if [ $? -eq 0 ]; then
    echo -e "${GREEN}[PASS]${NC} Merging two files"
else
    echo -e "${RED}[FAIL]${NC} Merging two files"
fi

echo ""
echo "========================================"
echo "RUNNING ERROR HANDLING TESTS"
echo "========================================"

# 1. Invalid Volume (Negative)
echo -n "[TEST] Negative volume factor: "
$PROG -v -1.0 $SAMPLE $OUT_DIR/fail.wav > /dev/null 2>&1
if [ $? -ne 0 ]; then
    echo -e "${GREEN}PASS${NC} (Rejected correctly)"
else
    echo -e "${RED}FAIL${NC} (Program did not report error)"
fi

# 2. Zero Volume Factor
echo -n "[TEST] Zero volume factor: "
$PROG -v 0 $SAMPLE $OUT_DIR/fail.wav > /dev/null 2>&1
if [ $? -ne 0 ]; then
    echo -e "${GREEN}PASS${NC} (Rejected correctly)"
else
    echo -e "${RED}FAIL${NC} (Should reject zero)"
fi

# 3. Invalid Trim (End before Start)
echo -n "[TEST] Inverted trim timestamps: "
$PROG -t -s 5.0 -e 2.0 $SAMPLE $OUT_DIR/fail.wav > /dev/null 2>&1
if [ $? -ne 0 ]; then
    echo -e "${GREEN}PASS${NC} (Rejected correctly)"
else
    echo -e "${RED}FAIL${NC} (Program did not report error)"
fi

# 4. Negative Trim Start Time
echo -n "[TEST] Negative trim start time: "
$PROG -t -s -1.0 -e 2.0 $SAMPLE $OUT_DIR/fail.wav > /dev/null 2>&1
if [ $? -ne 0 ]; then
    echo -e "${GREEN}PASS${NC} (Rejected correctly)"
else
    echo -e "${RED}FAIL${NC} (Should reject negative time)"
fi

# 5. Negative Trim End Time
echo -n "[TEST] Negative trim end time: "
$PROG -t -s 0.0 -e -2.0 $SAMPLE $OUT_DIR/fail.wav > /dev/null 2>&1
if [ $? -ne 0 ]; then
    echo -e "${GREEN}PASS${NC} (Rejected correctly)"
else
    echo -e "${RED}FAIL${NC} (Should reject negative time)"
fi

# 6. Trim Beyond File Duration (should handle gracefully)
echo -n "[TEST] Trim beyond duration: "
$PROG -t -s 0.0 -e 999.0 $SAMPLE $OUT_DIR/long_trim.wav > /dev/null 2>&1
if [ $? -eq 0 ]; then
    echo -e "${GREEN}PASS${NC} (Handled gracefully)"
else
    echo -e "${RED}FAIL${NC} (Should handle gracefully)"
fi

# 7. Invalid Fade Type
echo -n "[TEST] Invalid fade type: "
$PROG -f middle -d 1.0 $SAMPLE $OUT_DIR/fail.wav > /dev/null 2>&1
if [ $? -ne 0 ]; then
    echo -e "${GREEN}PASS${NC} (Rejected correctly)"
else
    echo -e "${RED}FAIL${NC} (Should reject invalid type)"
fi

# 8. Negative Fade Duration
echo -n "[TEST] Negative fade duration: "
$PROG -f in -d -1.0 $SAMPLE $OUT_DIR/fail.wav > /dev/null 2>&1
if [ $? -ne 0 ]; then
    echo -e "${GREEN}PASS${NC} (Rejected correctly)"
else
    echo -e "${RED}FAIL${NC} (Should reject negative duration)"
fi

# 9. Missing Input File
echo -n "[TEST] Non-existent input file: "
$PROG -v 0.5 non_existent.wav $OUT_DIR/fail.wav > /dev/null 2>&1
if [ $? -ne 0 ]; then
    echo -e "${GREEN}PASS${NC} (Rejected correctly)"
else
    echo -e "${RED}FAIL${NC} (Program did not report error)"
fi

# 10. Corrupted WAV File (no RIFF header)
echo -n "[TEST] Corrupted WAV file: "
echo "NOT A WAV FILE" > $OUT_DIR/corrupt.wav
$PROG -v 1.0 $OUT_DIR/corrupt.wav $OUT_DIR/fail.wav > /dev/null 2>&1
if [ $? -ne 0 ]; then
    echo -e "${GREEN}PASS${NC} (Rejected correctly)"
else
    echo -e "${RED}FAIL${NC} (Should reject corrupt file)"
fi

# 11. Merging Incompatible Files
echo -n "[TEST] Merging incompatible files: "
touch $OUT_DIR/not_a_wav.txt
$PROG -m $SAMPLE $OUT_DIR/not_a_wav.txt $OUT_DIR/merged.wav > /dev/null 2>&1
if [ $? -ne 0 ]; then
    echo -e "${GREEN}PASS${NC} (Rejected correctly)"
else
    echo -e "${RED}FAIL${NC} (Program did not report error)"
fi

# 12. Merging with Different Sample Rates
echo -n "[TEST] Merging files with different rates: "
python3 -c "import wave, struct, math;
w = wave.open('$OUT_DIR/diff_rate.wav', 'w'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(48000); data = [int(10000*math.sin(x/10.0)) for x in range(48000)]; w.writeframes(struct.pack('<' + ('h'*len(data)), *data)); w.close()" 2>/dev/null
$PROG -m $SAMPLE $OUT_DIR/diff_rate.wav $OUT_DIR/merged.wav > /dev/null 2>&1
if [ $? -ne 0 ]; then
    echo -e "${GREEN}PASS${NC} (Rejected correctly)"
else
    echo -e "${RED}FAIL${NC} (Should detect format mismatch)"
fi

# 13. Insufficient Arguments for Merge
echo -n "[TEST] Merge with insufficient files: "
$PROG -m $SAMPLE $OUT_DIR/merged.wav > /dev/null 2>&1
if [ $? -ne 0 ]; then
    echo -e "${GREEN}PASS${NC} (Rejected correctly)"
else
    echo -e "${YELLOW}WARN${NC} (Should require at least 2 input files)"
fi

echo ""
echo "========================================"
echo "MEMORY LEAK TESTS (if Valgrind available)"
echo "========================================"

if [ $VALGRIND_AVAILABLE -eq 1 ]; then
    # Helper function to check valgrind output
    check_valgrind() {
        local test_name="$1"
        local valgrind_output="$2"

        # Check for memory leaks in the output
        if echo "$valgrind_output" | grep -q "All heap blocks were freed -- no leaks are possible"; then
            echo -e "${GREEN}PASS${NC} (No leaks)"
            return 0
        elif echo "$valgrind_output" | grep -q "ERROR SUMMARY: 0 errors"; then
            # Also check if definitely lost is 0
            if echo "$valgrind_output" | grep -q "definitely lost: 0 bytes"; then
                echo -e "${GREEN}PASS${NC} (No leaks)"
                return 0
            else
                echo -e "${RED}FAIL${NC} (Memory leaks detected)"
                return 1
            fi
        else
            echo -e "${RED}FAIL${NC} (Memory issues detected)"
            return 1
        fi
    }

    echo -n "[VALGRIND] Volume operation: "
    VG_OUT=$(valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes \
             $PROG -v 1.5 $SAMPLE $OUT_DIR/val_vol.wav 2>&1)
    check_valgrind "Volume" "$VG_OUT"

    echo -n "[VALGRIND] Trim operation: "
    VG_OUT=$(valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes \
             $PROG -t -s 0.5 -e 1.5 $SAMPLE $OUT_DIR/val_trim.wav 2>&1)
    check_valgrind "Trim" "$VG_OUT"

    echo -n "[VALGRIND] Fade operation: "
    VG_OUT=$(valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes \
             $PROG -f in -d 1.0 $SAMPLE $OUT_DIR/val_fade.wav 2>&1)
    check_valgrind "Fade" "$VG_OUT"

    echo -n "[VALGRIND] Merge operation: "
    VG_OUT=$(valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes \
             $PROG -m $SAMPLE tests/sample2.wav $OUT_DIR/val_merge.wav 2>&1)
    check_valgrind "Merge" "$VG_OUT"

    echo -n "[VALGRIND] Error handling (no leak on failure): "
    VG_OUT=$(valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes \
             $PROG -v -1.0 $SAMPLE $OUT_DIR/fail.wav 2>&1)
    check_valgrind "Error" "$VG_OUT"

    echo ""
    echo "To see detailed valgrind output for any test, run:"
    echo "  valgrind --leak-check=full --show-leak-kinds=all $PROG <args>"
else
    echo -e "${YELLOW}Skipping Valgrind tests (not installed)${NC}"
fi

echo "========================================"
echo "Cleaning up test artifacts..."
rm -rf $OUT_DIR/not_a_wav.txt

echo -e "${GREEN}All tests completed!${NC}"