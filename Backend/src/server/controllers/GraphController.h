//
// Created by Purv Patel on 1/23/26.
//
// Replace src/server/controllers/GraphController.h

#ifndef GRAPHRAGCPP_GRAPHCONTROLLER_H
#define GRAPHRAGCPP_GRAPHCONTROLLER_H

#pragma once
#include <drogon/HttpController.h>
#include "core/Neo4jClient.h"

using namespace drogon;

class GraphController : public drogon::HttpController<GraphController> {
public:
    METHOD_LIST_BEGIN
        ADD_METHOD_TO(GraphController::getGraph, "/api/graph", Get);
    ADD_METHOD_TO(GraphController::getNodeDetails, "/api/node", Post); // New Endpoint
    ADD_METHOD_TO(GraphController::handleOptions, "/api/graph", Options);
    ADD_METHOD_TO(GraphController::handleOptions, "/api/node", Options);
    METHOD_LIST_END

    void getGraph(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&callback) {
        auto data = neo4j_.getGraphData(1000);
        nlohmann::json respJson;
        respJson["nodes"] = data.nodes;
        respJson["links"] = data.links;
        auto resp = HttpResponse::newHttpResponse();
        resp->setBody(respJson.dump());
        callback(resp);
    }

    // NEW: Handle Node Click
    void getNodeDetails(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&callback) {
        auto body = nlohmann::json::parse(req->bodyData());
        std::string nodeId = body.value("id", "");

        auto details = neo4j_.getNodeDetails(nodeId);

        auto resp = HttpResponse::newHttpResponse();
        resp->setBody(details.dump());
        callback(resp);
    }

    void handleOptions(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&callback) {
        auto resp = HttpResponse::newHttpResponse();
        callback(resp);
    }

private:
    core::Neo4jClient neo4j_{"http://localhost:7474", "neo4j", "password"};
};

#endif //GRAPHRAGCPP_GRAPHCONTROLLER_H