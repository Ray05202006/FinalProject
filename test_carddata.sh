#!/bin/bash

# Simple CardData.json Validation Test Script
echo "========================================"
echo "CardData.json Validation Test Suite"
echo "========================================"

# Check if required files exist
echo "[INFO] Checking requirements..."
required_files=("src/testing/test_carddata_validation.c" "assets/cardData.json" "Makefile")
for file in "${required_files[@]}"; do
    if [[ ! -f "$file" ]]; then
        echo "[ERROR] Required file not found: $file"
        exit 1
    fi
done
echo "[SUCCESS] All required files found"

# Clean and build main project
echo "[INFO] Building main project..."
make clean > /dev/null 2>&1
if ! make > build.log 2>&1; then
    echo "[ERROR] Main project build failed"
    cat build.log
    exit 1
fi
echo "[SUCCESS] Main project built"

# Compile the test
echo "[INFO] Compiling card data validation test..."
gcc -g -Wall -Wextra \
    src/testing/test_carddata_validation.c \
    src/util/card_data.c \
    src/util/card.c \
    src/util/json_parser.c \
    src/core/game_engine.c \
    src/core/energy_system.c \
    src/core/card_effects.c \
    src/core/validation.c \
    src/core/state_machine.c \
    src/testing/test_framework.c \
    src/character/*.c \
    API/vector.c \
    -Isrc -I. \
    -lcjson -lm \
    -o test_carddata_validation 2> compile_test.log

if [[ $? -ne 0 ]]; then
    echo "[ERROR] Test compilation failed"
    cat compile_test.log
    exit 1
fi
echo "[SUCCESS] Test compiled successfully"

# Run the test
echo "[INFO] Running card data validation tests..."
if ./test_carddata_validation; then
    echo "[SUCCESS] All tests passed!"
    exit_code=0
else
    echo "[ERROR] Some tests failed!"
    exit_code=1
fi

# Generate simple report
timestamp=$(date '+%Y-%m-%d %H:%M:%S')
cat > test_report.txt << EOF
CardData.json Validation Test Report
====================================
Test Date: $timestamp
Test Status: $([ $exit_code -eq 0 ] && echo "PASSED" || echo "FAILED")

Test validates that card implementation matches cardData.json specifications:
- Basic card properties (attack, defense, move values)
- Energy costs for all card levels  
- Card type validation
- Skill card properties
- Special card validation (poison, match)
- Energy system integration

Result: $([ $exit_code -eq 0 ] && echo "All tests passed!" || echo "Some tests failed")
EOF

echo "[INFO] Test report generated: test_report.txt"

# Cleanup
rm -f test_carddata_validation build.log compile_test.log

echo "========================================"
if [[ $exit_code -eq 0 ]]; then
    echo "✅ CardData.json validation completed successfully!"
else
    echo "❌ CardData.json validation failed!"
fi
echo "========================================"

exit $exit_code
