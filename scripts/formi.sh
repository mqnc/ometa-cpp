set -e
echo "building formi..."
./build.py -o build/formi examples/formi.ometa
echo "running formi..."
build/formi include/context.h build/context_formatted.h
