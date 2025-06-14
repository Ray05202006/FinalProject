#!/bin/bash

# CardData.json Validation Test Automation Script
# This script compiles and runs the comprehensive card data validation tests

# Color codes for output formatting
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Function to print colored output
print_status() {
    local status=$1
    local message=$2
    case $status in
        "INFO")
            echo -e "${BLUE}[INFO]${NC} $message"
            ;;
        "SUCCESS") 
            echo -e "${GREEN}[SUCCESS]${NC} $message"
            ;;
        "WARNING")
            echo -e "${YELLOW}[WARNING]${NC} $message"
            ;;
        "ERROR")
            echo -e "${RED}[ERROR]${NC} $message"
            ;;
    esac
}

# Function to check if required files exist
check_requirements() {
    print_status "INFO" "Checking test requirements..."
    
    local required_files=(
        "src/testing/test_carddata_validation.c"
        "assets/cardData.json" 
        "src/util/card_data.c"
        "src/core/game_engine.c"
        "src/core/energy_system.c"
        "Makefile"
    )
    
    for file in "${required_files[@]}"; do
        if [[ ! -f "$file" ]]; then
            print_status "ERROR" "Required file not found: $file"
            return 1
        fi
    done
    
    print_status "SUCCESS" "All required files found"
    return 0
}

# Function to clean previous builds
clean_build() {
    print_status "INFO" "Cleaning previous builds..."
    if make clean > /dev/null 2>&1; then
        print_status "SUCCESS" "Clean completed"
    else
        print_status "WARNING" "Clean failed or not needed"
    fi
}

# Function to compile the main project
build_project() {
    print_status "INFO" "Building main project..."
    
    if make > build.log 2>&1; then
        print_status "SUCCESS" "Main project build completed"
        return 0
    else
        print_status "ERROR" "Main project build failed"
        echo "Build errors:"
        cat build.log
        return 1
    fi
}

# Function to compile the test file
compile_test() {
    print_status "INFO" "Compiling card data validation test..."
    
    # Compile the test with all necessary dependencies
    gcc -g -Wall -Wextra \
        src/testing/test_carddata_validation.c \
        src/util/card_data.c \
        src/core/game_engine.c \
        src/core/energy_system.c \
        src/core/validation.c \
        src/testing/test_framework.c \
        src/character/*.c \
        -Isrc -I. \
        -lcjson -lm \
        -o test_carddata_validation 2> compile_test.log
    
    if [[ $? -eq 0 ]]; then
        print_status "SUCCESS" "Test compilation completed"
        return 0
    else
        print_status "ERROR" "Test compilation failed"
        echo "Compilation errors:"
        cat compile_test.log
        return 1
    fi
}

# Function to run the validation tests
run_tests() {
    print_status "INFO" "Running card data validation tests..."
    
    if [[ ! -x "./test_carddata_validation" ]]; then
        print_status "ERROR" "Test executable not found or not executable"
        return 1
    fi
    
    # Run the test and capture output
    ./test_carddata_validation > test_output.log 2>&1
    local exit_code=$?
    
    # Display the test output
    cat test_output.log
    
    if [[ $exit_code -eq 0 ]]; then
        print_status "SUCCESS" "All card data validation tests passed!"
        return 0
    else
        print_status "ERROR" "Some card data validation tests failed (exit code: $exit_code)"
        return 1
    fi
}

# Function to generate test report
generate_report() {
    local test_result=$1
    local timestamp=$(date '+%Y-%m-%d %H:%M:%S')
    
    print_status "INFO" "Generating test report..."
    
    cat > test_report.txt << EOF
========================================
CardData.json Validation Test Report
========================================
Test Date: $timestamp
Test Status: $([ $test_result -eq 0 ] && echo "PASSED" || echo "FAILED")

Test Environment:
- Project Directory: $(pwd)
- Compiler: $(gcc --version | head -n1)
- JSON Library: libcjson-dev

Files Validated:
- assets/cardData.json - Card specifications
- src/util/card_data.c/h - Card data loading system
- src/core/game_engine.c/h - Game engine integration
- src/core/energy_system.c/h - Energy system integration

Test Coverage:
✓ Basic card properties (attack, defense, move values)
✓ Energy cost validation for all card levels
✓ Card type enumeration verification
✓ Skill card properties and energy costs
✓ Special card validation (poison, match)
✓ Energy system integration testing
✓ O value calculation verification

$([ $test_result -eq 0 ] && echo "RESULT: All tests passed successfully!" || echo "RESULT: Some tests failed - check output above")

========================================
EOF

    print_status "SUCCESS" "Test report generated: test_report.txt"
}

# Function to cleanup test files
cleanup() {
    print_status "INFO" "Cleaning up test files..."
    
    local cleanup_files=(
        "test_carddata_validation"
        "build.log"
        "compile_test.log"
        "test_output.log"
    )
    
    for file in "${cleanup_files[@]}"; do
        if [[ -f "$file" ]]; then
            rm -f "$file"
        fi
    done
    
    print_status "SUCCESS" "Cleanup completed"
}

# Main execution function
main() {
    echo "========================================"
    echo "CardData.json Validation Test Suite"
    echo "========================================"
    echo
    
    # Check for command line arguments
    local clean_after=true
    local verbose=false
    
    while [[ $# -gt 0 ]]; do
        case $1 in
            --no-cleanup)
                clean_after=false
                shift
                ;;
            --verbose)
                verbose=true
                shift
                ;;
            --help)
                echo "Usage: $0 [options]"
                echo "Options:"
                echo "  --no-cleanup    Don't remove temporary files after test"
                echo "  --verbose       Show detailed build output"
                echo "  --help          Show this help message"
                exit 0
                ;;
            *)
                print_status "WARNING" "Unknown option: $1"
                shift
                ;;
        esac
    done
    
    # Execute test sequence
    local overall_result=0
    
    if ! check_requirements; then
        exit 1
    fi
    
    clean_build
    
    if ! build_project; then
        exit 1
    fi
    
    if ! compile_test; then
        exit 1
    fi
    
    if ! run_tests; then
        overall_result=1
    fi
    
    generate_report $overall_result
    
    if [[ $clean_after == true ]]; then
        cleanup
    else
        print_status "INFO" "Temporary files preserved (use --no-cleanup to change)"
    fi
    
    echo
    if [[ $overall_result -eq 0 ]]; then
        print_status "SUCCESS" "CardData.json validation completed successfully!"
        echo -e "${GREEN}✅ All card implementations conform to cardData.json specifications${NC}"
    else
        print_status "ERROR" "CardData.json validation failed!"
        echo -e "${RED}❌ Some card implementations do not match cardData.json specifications${NC}"
        echo "Please check the test output and fix the implementation issues."
    fi
    
    exit $overall_result
}

# Check if script is being run directly
if [[ "${BASH_SOURCE[0]}" == "${0}" ]]; then
    main "$@"
fi
