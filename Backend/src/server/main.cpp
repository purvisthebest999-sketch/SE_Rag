//
// Created by Purv Patel on 1/6/26.
//
#include <drogon/drogon.h>
#include <iostream>

int main() {
    std::cout << "Starting GraphRAG Server on port 8080..." << std::endl;

    // --- ENABLE CORS ---
    // This allows localhost:3000 (Next.js) to talk to localhost:8080 (C++)
    drogon::app().registerPostHandlingAdvice([](const drogon::HttpRequestPtr &req, const drogon::HttpResponsePtr &resp) {
        resp->addHeader("Access-Control-Allow-Origin", "*");
        resp->addHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
        resp->addHeader("Access-Control-Allow-Headers", "Content-Type");
    });

    // --- HANDLE OPTIONS REQUESTS (Pre-flight) ---
    // Browsers send an OPTIONS request before the actual POST. We must catch it.
    drogon::app().registerHandler("/api/chat", [](const drogon::HttpRequestPtr &req, std::function<void (const drogon::HttpResponsePtr &)> &&callback) {
        auto resp = drogon::HttpResponse::newHttpResponse();
        // The headers above will be attached automatically
        callback(resp);
    }, {drogon::Options});

    // Also handle OPTIONS for the graph endpoint
    drogon::app().registerHandler("/api/graph", [](const drogon::HttpRequestPtr &req, std::function<void (const drogon::HttpResponsePtr &)> &&callback) {
        auto resp = drogon::HttpResponse::newHttpResponse();
        callback(resp);
    }, {drogon::Options});

    // Set HTTP listener address and port
    drogon::app().addListener("0.0.0.0", 8080);

    // Optional: Set thread count (defaults to CPU cores)
    drogon::app().setThreadNum(4);

    // Run the server
    drogon::app().run();

    return 0;
}