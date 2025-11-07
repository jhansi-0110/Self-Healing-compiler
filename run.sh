#!/bin/bash

# Self-Healing Compiler Runner Script

set -e

echo "=================================="
echo "Mini C Compiler - Build & Run"
echo "=================================="
echo ""

# Check if make is available
if ! command -v make &> /dev/null; then
    echo "Error: make is not installed"
    exit 1
fi

# Check if flex and bison are available
if ! command -v flex &> /dev/null; then
    echo "Error: flex is not installed. Install with: sudo apt-get install flex"
    exit 1
fi

if ! command -v bison &> /dev/null; then
    echo "Error: bison is not installed. Install with: sudo apt-get install bison"
    exit 1
fi

# Build the compiler
echo "Building compiler..."
make clean
make

if [ ! -f "./minic" ]; then
    echo "Error: Compilation failed"
    exit 1
fi

echo "✓ Compiler built successfully"
echo ""

# Create output directory
mkdir -p output
mkdir -p input

# Check if test file is provided
if [ -z "$1" ]; then
    echo "Usage: $0 <test_file> [--heal]"
    echo ""
    echo "Options:"
    echo "  --heal    Enable self-healing mode (requires OpenAI API key)"
    echo ""
    echo "Examples:"
    echo "  $0 test.c"
    echo "  $0 test_with_errors.c --heal"
    exit 1
fi

INPUT_FILE="$1"
HEAL_MODE=0

if [ "$2" == "--heal" ]; then
    HEAL_MODE=1
fi

# Check if input file exists
if [ ! -f "$INPUT_FILE" ]; then
    echo "Error: Input file '$INPUT_FILE' not found"
    exit 1
fi

echo "Input file: $INPUT_FILE"
echo ""

if [ $HEAL_MODE -eq 1 ]; then
    # Self-healing mode
    echo "Running in SELF-HEALING mode..."
    echo ""
    
    # Check if Python is available
    if ! command -v python3 &> /dev/null; then
        echo "Error: python3 is not installed"
        exit 1
    fi
    
    # Install Python dependencies if needed
    if ! python3 -c "import openai" &> /dev/null; then
        echo "Installing Python dependencies..."
        pip3 install -r healer/requirements.txt
    fi
    
    # Run healer
    python3 healer/healer.py "$INPUT_FILE" --output output
else
    # Normal compilation mode
    echo "Running in NORMAL compilation mode..."
    echo ""
    
    ./minic "$INPUT_FILE" --output output --print-ast --print-tac
fi

echo ""
echo "=================================="
echo "Done!"
echo "=================================="