//
// Created by Purv Patel on 1/23/26.
//

#ifndef GRAPHRAGCPP_TYPES_H
#define GRAPHRAGCPP_TYPES_H

#include <string>
#include <vector>

namespace core {

    struct Chunk {
        std::string id;           // Unique ID (e.g., hash of content)
        std::string text;         // The actual chunk content
        std::string filename;     // Source file
        int page_number;          // Source page
        std::vector<double> embedding; // Vector from Ollama (initially empty)
    };

}

#endif //GRAPHRAGCPP_TYPES_H