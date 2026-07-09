#include "lexer.h"
#include "parser.h"
#include "codegen.h"
#include <fstream>
#include <iostream>
#include <sstream>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <file.calc>\n";
        return 1;
    }

    std::ifstream file(argv[1]);
    if (!file) {
        std::cerr << "Error: cannot open " << argv[1] << "\n";
        return 1;
    }
    std::stringstream buf;
    buf << file.rdbuf();
    std::string source = buf.str();

    try {
        Lexer lexer(source);
        lexer.tokenize();

        Parser parser(lexer.tokens_);
        Program prog = parser.parse();

        Codegen codegen;
        std::string assembly = codegen.generate(prog);

        std::ofstream ofs("out.s");
        if (!ofs) {
            std::cerr << "Error: cannot write out.s\n";
            return 1;
        }
        ofs << assembly;
        ofs.close();

        int ret = system("clang out.s -o out");
        if (ret != 0) {
            std::cerr << "Error: assembly/linking failed\n";
            return 1;
        }

        std::cout << "Compiled: " << argv[1] << " -> out\n";
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << "\n";
        return 1;
    }

    return 0;
}
