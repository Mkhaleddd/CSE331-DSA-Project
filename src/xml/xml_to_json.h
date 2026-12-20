#ifndef XML_TO_JSON_H
#define XML_TO_JSON_H

#include <string>

// Converts valid XML into pretty-printed JSON.
// Only uses allowed linear/adapter containers (std::vector, std::stack).
std::string xmlToJson(const std::string& xml);

#endif
