//
// Created by Purv Patel on 1/6/26.
//
#include <drogon/drogon.h>
#include <iostream>

int main() {
    std::cout << "============================================" << std::endl;
    std::cout << "   STARTING GRAPHRAG SERVER (VERSION 2)     " << std::endl;
    std::cout << "============================================" << std::endl;

    drogon::app().setDocumentRoot("./");

    // 1. Global CORS Policy
    // This intercepts EVERY response (from ChatController and GraphController)
    // and attaches the Allow-Origin headers.
    drogon::app().registerPostHandlingAdvice([](const drogon::HttpRequestPtr &req, const drogon::HttpResponsePtr &resp) {
        resp->addHeader("Access-Control-Allow-Origin", "*");
        resp->addHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
        resp->addHeader("Access-Control-Allow-Headers", "Content-Type, Authorization");
    });

    // 2. Force-Print Registered Routes (Debug Check)
    // We register a listener to print info right before the loop starts
    drogon::app().getLoop()->runInLoop([](){
        std::cout << "\n[DEBUG] Checking Registered Routes..." << std::endl;
        auto info = drogon::app().getHandlersInfo();
        if (info.empty()) {
            std::cout << "[WARN] No routes found! Controllers might not be linked." << std::endl;
        } else {
            for (const auto& i : info) {
                // Format: Path | Constraint | HandlerType
                std::cout << "  -> Route: " << std::get<0>(i) << std::endl;
            }
        }
        std::cout << "[DEBUG] Check complete.\n" << std::endl;
    });

    // NOTE: We removed the manual 'registerHandler' calls because
    // the Controllers (GraphController.h / ChatController.h) now handle OPTIONS themselves.

    drogon::app().addListener("0.0.0.0", 8080);
    drogon::app().setThreadNum(4);
    drogon::app().run();

    return 0;
}