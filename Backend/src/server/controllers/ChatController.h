//
// Created by Purv Patel on 1/23/26.
//

#ifndef GRAPHRAGCPP_CHATCONTROLLER_H
#define GRAPHRAGCPP_CHATCONTROLLER_H

#pragma once

#include <drogon/HttpController.h>
#include "core/OllamaClient.h"
#include "core/Neo4jClient.h"

using namespace drogon;

class ChatController : public drogon::HttpController<ChatController> {
public:
    METHOD_LIST_BEGIN
        // Map the method "chat" to the path "/api/chat" via POST
        ADD_METHOD_TO(ChatController::chat, "/api/chat", Post);
    METHOD_LIST_END

    // The actual handler function
    void chat(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&callback);

private:
    // Core clients (instantiated once)
    core::OllamaClient ollama_{"nomic-embed-text", "http://localhost:11434"};
    core::Neo4jClient neo4j_{"http://localhost:7474", "neo4j", "password"};
};

#endif //GRAPHRAGCPP_CHATCONTROLLER_H