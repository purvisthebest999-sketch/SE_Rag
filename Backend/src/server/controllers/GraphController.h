//
// Created by Purv Patel on 1/23/26.
//

#ifndef GRAPHRAGCPP_GRAPHCONTROLLER_H
#define GRAPHRAGCPP_GRAPHCONTROLLER_H

#pragma once
#include <drogon/HttpController.h>
#include "core/Neo4jClient.h"

using namespace drogon;

class GraphController : public drogon::HttpController<GraphController> {
public:
    METHOD_LIST_BEGIN
        // Register GET handler
        ADD_METHOD_TO(GraphController::getGraph, "/api/graph", Get);
    // FIX: Explicitly register OPTIONS handler so the Controller accepts pre-flight requests
    ADD_METHOD_TO(GraphController::handleOptions, "/api/graph", Options);
    METHOD_LIST_END

    void getGraph(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&callback) {
        auto data = neo4j_.getGraphData(1000);

        nlohmann::json respJson;
        respJson["nodes"] = data.nodes;
        respJson["links"] = data.links;

        auto resp = HttpResponse::newHttpResponse();
        resp->setBody(respJson.dump());
        resp->setContentTypeCode(drogon::CT_APPLICATION_JSON);
        callback(resp);
    }

    // FIX: The handler for OPTIONS requests
    void handleOptions(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&callback) {
        auto resp = HttpResponse::newHttpResponse();
        // We don't need to add headers here manually because
        // the 'registerPostHandlingAdvice' in main.cpp will attach them globally.
        callback(resp);
    }

private:
    core::Neo4jClient neo4j_{"http://localhost:7474", "neo4j", "password"};
};

#endif //GRAPHRAGCPP_GRAPHCONTROLLER_H