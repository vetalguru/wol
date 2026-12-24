#include <iostream>

#include "wolapplication.h"

int main(int argc, char** argv) {
    return WolApplication(std::cout, std::cerr).run(argc, argv);
}
