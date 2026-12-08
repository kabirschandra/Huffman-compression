mkdir bin
clear
clear
clear
clang++ -std=c++17 -Wall -Werror \
    -I./external/cereal-1.3.2/include \
    ./tests/test_huffman_file.c++ \
    -o ./bin/test_huffman_file


./bin/test_huffman_file