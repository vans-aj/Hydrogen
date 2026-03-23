#include<iostream>
#include<string>
#include <sstream>
#include <fstream>
#include<optional>
#include<vector>

#include<tokenization.hpp>

using namespace std;


string tokens_to_asm(vector<Token>& tokens){
    stringstream output;
    output<<"global _start\n_start:\n";
    for (int i =0; i<tokens.size() ;i++){
        const Token& token = tokens.at(i);

        if (token.type == TokenType::exit){
            if (i+1<tokens.size() && tokens.at(i+1).type==TokenType::int_lit){
                if (i+2<tokens.size() && tokens.at(i+2).type==TokenType::semi){
                    output<<"  mov rax, 60\n";
                    output<<"  mov rdi, "<<tokens.at(i+1).value.value()<<"\n";
                    output<<"  syscall";
                }
            }
        }
    }
    return output.str();
}

int main(int argc , char* argv[]){

    if (argc !=2){
        cerr<<"Incorrect usage correct usage is "<<endl<<"hydro <input.hy>"<<endl;
        return EXIT_FAILURE;
    }

    string contents;
    {
        stringstream contents_stream;
        fstream input(argv[1],std::ios::in);
        contents_stream<<input.rdbuf();
        contents = contents_stream.str();

    }
    Tokenizer tokenizer(move(contents));

    
    vector<Token> tokens = tokenizer.tokenize();

    {
        fstream file("out.asm",std::ios::out);
        file<<tokens_to_asm(tokens);
    }

   system("nasm -f elf64 out.asm -o out.o");
    system("ld -o out out.o");
    return EXIT_SUCCESS;
}