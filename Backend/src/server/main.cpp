//
// Created by Purv Patel on 1/6/26.
//
#include <drogon/drogon.h>
#include <iostream>

int main() {
    std::cout << "Starting GraphRAG Server on port 8080..." << std::endl;

    // Set HTTP listener address and port
    drogon::app().addListener("0.0.0.0", 8080);

    // Optional: Set thread count (defaults to CPU cores)
    drogon::app().setThreadNum(4);

    // Run the server
    drogon::app().run();

    return 0;
}