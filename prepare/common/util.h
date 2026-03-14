#pragma once

// 类名 要用大驼峰 
// 函数 要用小驼峰 
// 变量 用下划线分隔



#include <jsoncpp/json/json.h>
#include <iostream>
#include <memory>
#include <string>
#include <sstream>
#include <optional>
#include "log.h"

namespace ssy_util {

class JsonUtil {  
    public:
        static std::optional<std::string> serialize(const Json::Value& val, bool styled = false);
        static std::optional<Json::Value> unserialize(const std::string& input);
};

} // namespace ssy_util
