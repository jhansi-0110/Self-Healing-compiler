#!/bin/bash

echo "========================================"
echo "  Testing Ollama Self-Healing"
echo "========================================"
echo ""

# Check if Ollama is running
if ! curl -s http://127.0.0.1:11434/api/tags > /dev/null; then
    echo "Error: Ollama is not running"
    echo "It should have started automatically."
    exit 1
fi

echo "✓ Ollama is running"
echo "✓ Using model: llama3.2:1b"
echo ""

# Test files with errors
ERROR_FILES=(
    "input/test_with_errors.c"
    "input/error_missing_semicolon.c"
    "input/error_undeclared.c"
)

SUCCESS=0
FAILED=0

for file in "${ERROR_FILES[@]}"; do
    if [ ! -f "$file" ]; then
        continue
    fi
    
    echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
    echo "Testing: $file"
    echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
    
    # Use llama3.2:1b model
    python3 healer/healer.py "$file" --output healed_output --model llama3.2:1b
    
    if [ $? -eq 0 ]; then
        SUCCESS=$((SUCCESS + 1))
        echo "✓ SUCCESS"
    else
        FAILED=$((FAILED + 1))
        echo "✗ FAILED"
    fi
    
    echo ""
    sleep 2
done

echo "========================================"
echo "  Healing Test Results"
echo "========================================"
echo "Successful: $SUCCESS"
echo "Failed: $FAILED"
echo ""
echo "Check healed_output/ for results"