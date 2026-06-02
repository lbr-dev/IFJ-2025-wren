#!/usr/bin/env bash
set -u

# Paths
COMPILER="../ifj-compiler"
EXAMPLES_DIR="../examples/wren"
OUTPUT_FILE="example_output.ifjcode25"
DOCKER_IMAGE="docker.io/leondryaso/ic25int:latest"

# Colors
GREEN='\033[0;32m'
RED='\033[0;31m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Function to run a test
run_example() {
    local filename=$1
    local input_data=$2
    local description=$3

    echo -e "${BLUE}================================================================================${NC}"
    echo -e "Running Example: ${BLUE}$filename${NC}"
    echo -e "Description: $description"
    if [ -n "$input_data" ]; then
        echo -e "Input: '$input_data'"
    else
        echo -e "Input: <none>"
    fi
    echo -e "${BLUE}--------------------------------------------------------------------------------${NC}"

    # 1. Compile
    if ! "$COMPILER" < "$EXAMPLES_DIR/$filename" > "$OUTPUT_FILE"; then
        echo -e "${RED}❌ Compilation FAILED${NC}"
        return 1
    fi
    echo -e "${GREEN}✅ Compilation SUCCESS${NC}"

    # 2. Run in Docker
    # We need absolute path for volume mount
    # Using pwd to get absolute path of current directory (tests/) and appending filename
    ABS_OUTPUT_PATH="$(pwd)/$OUTPUT_FILE"
    
    echo -e "${BLUE}--- Program Output ---${NC}"
    
    local exit_code=0
    
    if [ -n "$input_data" ]; then
        echo "$input_data" | podman run -i --rm --platform linux/amd64 \
            -v "$ABS_OUTPUT_PATH:/app/prog:ro" \
            "$DOCKER_IMAGE" prog || exit_code=$?
    else
        podman run --rm --platform linux/amd64 \
            -v "$ABS_OUTPUT_PATH:/app/prog:ro" \
            "$DOCKER_IMAGE" prog || exit_code=$?
    fi
    
    echo -e "${BLUE}----------------------${NC}"
    
    if [ $exit_code -eq 0 ]; then
        echo -e "${GREEN}✅ Execution SUCCESS (Exit Code: 0)${NC}"
    else
        echo -e "${RED}❌ Execution FAILED (Exit Code: $exit_code)${NC}"
    fi
    echo ""
}

# Check if compiler exists
if [ ! -f "$COMPILER" ]; then
    echo -e "${RED}Compiler not found at $COMPILER. Please build it first (run 'make' in root).${NC}"
    exit 1
fi

# Run all .wren examples in the directory
echo -e "${BLUE}Found examples in $EXAMPLES_DIR:${NC}"

for file_path in "$EXAMPLES_DIR"/*.wren; do
    # Check if file exists (in case glob matches nothing)
    [ -e "$file_path" ] || continue
    
    filename=$(basename "$file_path")
    input_data=""
    description="Automatic run of $filename"

    # Define inputs for specific files
    case "$filename" in
        "ex1-faktorial-iterativne.wren"|"ex2-faktorial-rekurzivne.wren"|"ex0-vsechny-konstrukce.wren")
            input_data="5"
            description="$filename (Input: 5)"
            ;;
        "ex3-prace-s-retezci.wren")
            input_data="abcdefgh"
            description="$filename (Input: abcdefgh)"
            ;;
    esac

    run_example "$filename" "$input_data" "$description"
done

# Cleanup
rm -f "$OUTPUT_FILE"