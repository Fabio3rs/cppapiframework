#pragma once

/**
 *@brief Macros para autodocumentação OpenAPI. Somente acessíveis em debug.
 *
 */
#ifdef NDEBUG
#define DOCAPI_REGISTER_ROUTE_IN(param)
#define DOCAPI_REGISTER_ROUTE_BODY(param)
#define DOCAPI_RESPONSE_JSON(code, json)
#define DOCAPI_REGISTER_ROUTE_SECURITY(param)
#define DOCAPI_REGISTER_ROUTE_DESCRIPTION(tags, desc)
#define DOCAPI_REGISTER_QUERY_DESCRIPTION(query, desc, required)
#else
#define DOCAPI_REGISTER_ROUTE_IN(param)                                        \
    DocAPI::singleton().register_route_in(param)

#define DOCAPI_REGISTER_ROUTE_BODY(param)                                      \
    DocAPI::singleton().register_route_body(param)

#define DOCAPI_RESPONSE_JSON(code, json)                                       \
    DocAPI::singleton().register_route_resp_json(code, json)

#define DOCAPI_REGISTER_ROUTE_SECURITY(param)                                  \
    DocAPI::singleton().register_route_security(param)

#define DOCAPI_REGISTER_ROUTE_DESCRIPTION(tags, desc)                          \
    DocAPI::singleton().register_route_description(tags, desc)

#define DOCAPI_ENABLED 1
#endif
