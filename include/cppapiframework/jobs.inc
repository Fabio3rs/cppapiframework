#pragma once
#include "map.inc"

#ifndef JSON_OBJ_SET
#define JSON_OBJ_SET(x) job::QueueableJob::json_obj_set(json, #x, x);
#define JSON_OBJ_GET(x) job::QueueableJob::json_obj_get(json, #x, x);
#define SERIALIZE_JSON_OBJ(...) MAP(JSON_OBJ_SET, __VA_ARGS__)
#define UNSERIALIZE_JSON_OBJ(...) MAP(JSON_OBJ_GET, __VA_ARGS__)

/**
 * @brief Defines the serialization functions for the job
 *
 */
#define QUEUEABLE_SERIALIZE(...)                                               \
    auto dump_json() const->Poco::JSON::Object::Ptr override {                 \
        Poco::JSON::Object::Ptr json(QueueableJob::dump_json());               \
        SERIALIZE_JSON_OBJ(__VA_ARGS__)                                        \
        return json;                                                           \
    }                                                                          \
    auto from_json(const Poco::JSON::Object::Ptr &json)->bool override {       \
        QueueableJob::from_json(json);                                         \
        UNSERIALIZE_JSON_OBJ(__VA_ARGS__)                                      \
        return true;                                                           \
    }
#endif
